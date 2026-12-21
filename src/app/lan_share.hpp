/* app/lan_share.hpp — sharing a database over the local network, joining one,
 * and seeing who else is in it.
 *
 * okf/concepts/platform/lan-sharing.md is the design; this is the application
 * side of it. `sync/peer.*` finds addresses, proves keys and moves sealed bytes;
 * `app/lan_wire.*` says what the bytes are; THIS file knows what a database is:
 * which files the Antfarm says to send, which runes are private, where the room
 * key and the members registry live, and how an arrival becomes an opened
 * database through the dispatcher.
 *
 * ONE RUNTIME PER APPLICATION, created on first use. It owns one beacon (offers,
 * presence and discovery share it), at most one host thread and one join
 * thread. Threads never touch the core: anything that needs the database is
 * prepared on the GUI thread before a thread starts, or handed back to be done
 * on the next frame (`run_busy`) -- the same rule `pending_state` keeps for sync.
 *
 * `LanRuntime` is a friend of `HormigaApp` so this can live outside app.cpp and
 * app.hpp; its operations are static and take the app, so the CLI calls the same
 * code the windows do.
 */
#pragma once

#include "app/lan_wire.hpp"
#include "domain/collab.hpp"
#include "platform/profile.hpp"
#include "sync/peer.hpp"   // the sealed LAN session that carries frames
#include "sync/replica.hpp"
#ifdef HORMIGA_HAVE_NET
#include "voidmaiz/net.hpp"  // stage C: the sync seam is Void Maiz's
#endif

#include <array>
#include <atomic>
#include <filesystem>
#include <map>
#include <memory>
#include <mutex>
#include <set>
#include <string>
#include <string_view>
#include <thread>
#include <vector>

struct HormigaApp;
namespace hormiga::sync {
class Beacon;
}

namespace hormiga::lan {

/* One line of the share plan (lan-sharing.md §3). */
struct PlanItem {
    std::string kind;  // database | asset | store | key | vault | members | room-key
    std::string rel;   // where it lands, relative to the joining device's folder
    std::string why;   // said to the host before anything is sent
    std::filesystem::path src;
    long long bytes = 0;
    bool send = true;
};

struct Plan {
    std::vector<PlanItem> items;
    int private_withheld = 0;  // runes carrying a private tag
    int hosted_skipped = 0;    // pictures the joiner downloads instead
    long long bytes = 0;
    std::map<std::string, std::string> vault;  // name -> secret, only while unlocked
    std::vector<std::string> skip;             // bundle keys left out (hosted online)
    std::vector<std::string> notes;
};

/* Someone asking to join, as the host sees them. */
struct Request {
    std::string user, color, fingerprint, public_key, avatar_png, app, sas, address;
    std::string kem;  // 32 hex: the X-Wing key it PROVED in the handshake (2026-12-08)
};

}  // namespace hormiga::lan

namespace maiz {
class RadioPlatform;
}

struct LanRuntime {
    // ── who is at this computer ─────────────────────────────────────────────
    hormiga::profile::Profile me;
    std::string profile_error;

    // ── the one beacon ──────────────────────────────────────────────────────
    std::unique_ptr<hormiga::sync::Beacon> beacon;
    bool discovering = false;
    double last_announce = -100.0;
    bool lan_listening = false;  // what `on_lan_listening` was last told

    /* ── WHEN NOBODY CAN BE HEARD (2026-10-14) ───────────────────────────────
     * The author, at a library: phone and laptop would not find each other.
     * Public Wi-Fi usually keeps its devices apart ("client isolation"), and no
     * application gets past that, so the honest thing is to say so after a
     * while, and to show which networks this device is on. */
    double alone_since = -1.0;          // presence on, other members exist, nobody present
    double alone_seconds = 0.0;         // how long, as of the last tick
    std::vector<std::string> my_networks;  // "Wi-Fi 192.168.1.23", re-read every few seconds
    double networks_read_at = -100.0;
    /* Addresses a person typed ("the laptop is 192.168.137.1"): the last
     * discovery path, for a network that passes unicast and nothing else. The
     * beacon goes to each directly. This device's preference, so it is kept
     * beside the profile (lan-addresses.txt), not in any database. */
    std::vector<std::string> typed_addresses;
    bool typed_loaded = false;
    static void load_typed_addresses(LanRuntime& rt);
    static void save_typed_addresses(const LanRuntime& rt);

    // ── hosting ─────────────────────────────────────────────────────────────
    std::atomic<bool> sharing{false};
    std::thread host_thread;
    hormiga::lan::Plan plan;           // what the host will send; built before sharing
    std::filesystem::path plan_miga;   // the prepared bundle (a temp file)
    std::filesystem::path members_file;
    std::string room_key;              // 32 bytes, database_room() of the key file; "" when none
    enum class Answer { Waiting, Allow, Deny };
    struct Pending {
        hormiga::lan::Request req;
        std::atomic<int> answer{0};  // Answer
    };

    // ── joining ─────────────────────────────────────────────────────────────
    std::atomic<bool> joining{false};
    std::thread join_thread;
    char dest[512] = {};

    // ── shared with the threads, under `mu` ─────────────────────────────────
    std::mutex mu;
    std::shared_ptr<Pending> pending;  // a request waiting for Allow / Deny
    std::string host_status, join_status, join_sas, join_error;
    std::filesystem::path joined_miga;  // set by the join thread when files are written
    std::map<std::string, std::string> joined_vault;
    std::string joined_right;  // the welcome's "right" (2026-12-09); "" from a host older than Plaza
    std::vector<std::pair<std::string, std::string>> thread_log;  // level, message
    std::string link_room;  // `room_key` as the link threads see it: what a member link proves

    // ── presence ────────────────────────────────────────────────────────────
    std::map<std::string, hormiga::lan::Activity> present;  // fingerprint -> latest
    std::map<std::string, std::string> shown_color;         // fingerprint -> colour on screen
    std::map<std::string, std::string> member_avatar;       // fingerprint -> cached PNG path
    std::vector<std::map<std::string, std::string>> member_rows;  // the registry, re-read every few seconds
    double members_read_at = -100.0, checked_at = -100.0;

    /* ── STATIONS (2026-12-05, okf/concepts/platform/station.md) ──────────────
     * A station is a member that never sleeps and has an address. Members
     * reach it by a LINE this device keeps for this database (the
     * `stations.txt` in its keyring: `host[:port] fingerprint [label]`), not
     * by a beacon: across states there is no network in common to hear one.
     * Whoever has no address dials whoever has one, whatever the fingerprints
     * say, because a station cannot dial a member behind a home router. */
    struct StationLine {
        std::string host;
        int port = 0;
        std::string fingerprint;   // the link id, as every member link has
        /* The station's whole public key (32 bytes), when the line carries
         * it. A fingerprint is 64 bits: enough to read aloud across a room,
         * thin for an address that crosses DNS and the internet, where whoever
         * answers could have searched for a key that matches it. With the key
         * pinned, nothing short of the key itself is accepted. */
        std::string public_key;
        /* The station's post-quantum (X-Wing) key fingerprint, 32 hex, from a
         * `pq=` word on the line (2026-12-08). The X25519 key above can be
         * claimed by whoever can break X25519; this one only by its holder. */
        std::string kem;
        std::string label;
    };
    std::vector<StationLine> stations;            // GUI thread, re-read with the registry
    std::filesystem::path stations_file;
    std::atomic<bool> station_mode{false};        // this process IS a station: it never dials
    /* Admit any device that proves the room and is not marked left (Q158),
     * instead of only the registry's fingerprints: the registry is per device
     * and does not travel, so a station would refuse everyone who joined
     * through another member. The room key is what admits a device today. */
    std::atomic<bool> admit_by_room{false};
    std::uint64_t spliced = 0;                    // GUI thread: merges that changed the document
    std::string room_for;  // which database `room_key` was read for
    bool finishing = false;  // finish_join is queued
    std::filesystem::path arrived;  // the bundle a join is opening: the same database, never a copy

    // ── keeping members in sync (lan-sharing.md §3b; Palabra's replica) ──────
    struct Progress {
        std::string user;
        long long done = 0, total = 0;
        bool sending = false;
    };
#ifdef HORMIGA_HAVE_NET
    /* STAGE C: the sync seam is Void Maiz's. `net` owns the replica, the
     * sessions, the splice and the files; `link_io` is the only thing the link
     * threads touch, under `mu`. */
    struct LinkIO {
        std::vector<std::string> out, in;
        bool connected = false;   // the frame thread has called Network::connect
        bool carrying = false;    // a link thread is on it
    };
    std::unique_ptr<maiz::Network> net;
    std::string net_for;                       // the database id it belongs to
    std::map<std::string, LinkIO> link_io;     // link id (a peer fingerprint) -> queues
#endif
    std::unique_ptr<hormiga::sync::SharedReplica> replica;
    std::string replica_for;        // the database id it belongs to
    std::string shown_version;      // what it shows
    std::size_t observed_hash = 0;  // of the state last observed, so an idle tick is free
    double prepared_at = -100.0;
    std::atomic<bool> listening{false};
    std::vector<hormiga::sync::ReplicaConflict> conflicts;
    std::map<std::string, double> exchange_started;  // fingerprint -> when (GUI thread)
    std::string synced_note;                         // "synced with X at 14:02"
    bool headless = false;                           // the CLI: no working-copy save
    std::string cli_state;                           // the CLI: what to write back
    // under `mu`:
    std::string outgoing_doc;                        // the latest document to hand a member
    std::set<std::string> member_fps;                // who may connect to sync
    std::set<std::string> left_fps;                  // rows marked left: never admitted, even by room
    std::map<std::string, std::string> member_kems;  // fingerprint -> pinned X-Wing fingerprint, rows that have one
    std::map<std::string, std::pair<int, double>> reach_backoff;  // station fp -> (failures, next try)
    std::vector<std::pair<std::string, std::string>> incoming;  // (user, document)
    std::map<std::string, Progress> progress;        // fingerprint -> transfer
    /* ONE FRAME IN FLIGHT PER LINK, when it is big enough to watch (2026-09-25:
     * the author wanted pictures to arrive "gradually" with a bar, not look
     * instant or not at all). `total` is 0 while receiving, because the sealed
     * stream does not say how long a message is until it has ended. */
    struct Transfer {
        std::string what;     // "a picture", "the database", ...
        long long done = 0, total = 0;
        bool sending = false;
        double started = 0.0, finished = -1.0; // finished: kept a moment to show it landed
    };
    std::map<std::string, Transfer> transfers;       // link (a fingerprint) -> the latest
    std::map<std::string, double> link_ms;           // link -> the sealed handshake's round trip
    // GUI thread: each member's beacon count a while ago, for connection strength
    std::map<std::string, std::pair<double, std::uint32_t>> heard_mark;
    std::map<std::string, float> strength;           // fingerprint -> 0..1, beacons arriving

    /* ── THE RADIOS (2026-10-05, app/lan_radio.cpp) ───────────────────────
     * Members of this database kept in sync with no network in common:
     * Bluetooth LE and Wi-Fi Direct (Void Maiz's radio holiday), carrying
     * Reticulum (Void Palabra), carrying the same `Network` frames a LAN link
     * carries. Only members: discovery advertises a tag derived from the room
     * key, and a link proves membership (a keyed hash over the link) before a
     * frame moves. Radio links are `link_io` entries named "rns:<fingerprint>".
     * Declared everywhere; a build without Reticulum answers "unavailable". */
    enum RadioKindId { kRadioBle = 0, kRadioWifiDirect = 1 };
    struct RadioNear {
        std::string peer, name, user, fingerprint; // the radio's handle; the member, once proven
        int kind = 0, rssi = 0;
        bool member = false, linked = false;
        double seen = 0;
    };
    struct RadioState;                   // lan_radio.cpp
    std::shared_ptr<RadioState> radio;   // made when a radio is first switched on
    static bool radio_available();       // this build carries Reticulum and a radio is installed
    /* The radio itself (installing the desktop stand-in from HORMIGA_SIM_RADIO
     * or HORMIGA_SIM_BEACON when asked), for the open plaza's beacon
     * (app/plaza_live.cpp). Null where there is none. */
    static maiz::RadioPlatform* radio_platform(HormigaApp& app);
    static int radio_access(HormigaApp& app, int kind);   // maiz::RadioAccess
    static bool radio_switch(HormigaApp& app, int kind, bool on, std::string* why);
    static bool radio_on(HormigaApp& app, int kind);
    static void radio_tick(HormigaApp& app, double now);  // every frame (Reticulum needs pumping)
    static std::vector<RadioNear> radio_near(HormigaApp& app);
    static std::string radio_status(HormigaApp& app);
    static bool net_active(HormigaApp& app);  // Reticulum over TCP is up: pump it often (lan_radio.cpp)

    ~LanRuntime();

    /* ── operations: GUI thread (or the CLI's only thread) ─────────────────── */
    static LanRuntime& of(HormigaApp& app);
    static std::string fingerprint(const LanRuntime& rt);

    /* What sharing would send, read from the Antfarm. `state_out` receives the
     * outgoing document: private runes removed, absolute key paths made plain
     * file names. */
    static hormiga::lan::Plan build_plan(HormigaApp& app, std::string* state_out);
    static bool start_sharing(HormigaApp& app, std::string& error);
    static void stop_sharing(HormigaApp& app);
    /* Leave the database this device is in, on this device: stop sharing it,
     * close every link, forget who was present and the replica. What "New
     * database" and "Open" do first (the author, 2026-09-25: making a new one
     * "should boot you out of the old one, and you will need to rejoin"). The
     * old database's files and membership stay where they are; opening it again
     * (File > Recent) is how you are back in. */
    static void leave_database(HormigaApp& app);
    static void answer(HormigaApp& app, bool allow);

    static std::vector<hormiga::lan::Offer> offers(HormigaApp& app);
    static bool start_join(HormigaApp& app, const hormiga::lan::Offer& o,
                           const std::filesystem::path& dest, std::string& error);
    /* After the join thread wrote the files: back up what was open, open the new
     * database, keep the vault secrets, fetch the hosted pictures. */
    static void finish_join(HormigaApp& app);

    /* Once a frame: the beacon's payload, presence in and out, thread results
     * into the log. Cheap when nothing is shared. */
    static void tick(HormigaApp& app, double now);
    /* Sharing or joining right now: a phone keeps its screen on meanwhile,
     * since in the background it can be neither found nor asked (ui/share.cpp). */
    static bool wants_screen_on(const HormigaApp& app);

    /* Runes removed from a document before it leaves this device. */
    /* `antfarm_too`: member sync also leaves the Antfarm out -- wiring and keys come
     * from the host (lan-sharing.md §3a), they are not merged. */
    static std::string strip_private(HormigaApp& app, const std::string& state_json,
                                     const hormiga::collab::ShareSettings& s, int* withheld,
                                     bool antfarm_too = false);

    /* Member sync (app/lan_sync.cpp). */
    static std::string database_id(HormigaApp& app, bool create);

    /* ── A DATABASE'S NETWORK FILES ON THIS DEVICE (2026-10-18) ─────────────
     * The room key and the members registry used to be found by name in the
     * folder beside the .miga, then in the working copy's folder, which every
     * database searches. Every database a phone keeps in its one folder held
     * one room and one member list, and a test colony reached a real one. They
     * are now this database's, in the profile, under its sync id:
     * `<profile>/databases/<id>/<name>`. `name` is the Antfarm's (hol_lan_share
     * key_file, hol_membership file); an absolute name is used as it is.
     *
     * A database shared before this version keeps its room: the first time its
     * id has no folder here, the files beside its bundle (never the working
     * copy's folder) are copied in. "" when the database has no id, which is
     * every database that was never shared, and so has no room. */
    static std::filesystem::path database_file(HormigaApp& app, const std::string& name);
    /* The files a join just wrote beside the new bundle, into its keyring. */
    static void keep_arrived_files(HormigaApp& app, const std::filesystem::path& folder);
    /* A COPY IS A NEW DATABASE (the author, 2026-10-18). Called after a bundle
     * opens: if this id's home on this device is another file that still
     * exists, this file is a copy of it and is given an id of its own. Joining
     * is the only way two files are the same database. */
    static void claim_home(HormigaApp& app);
    /* Save as...: the working copy becomes a database of its own. Returns the
     * id it had ("" if none), so a save that fails can give it back. */
    static std::string fork_identity(HormigaApp& app);
    /* Where the open database lives on this device: its file, its working copy,
     * its identity, its keyring and whether it has a room. Label, value. */
    static std::vector<std::pair<std::string, std::string>> home_lines(HormigaApp& app);
    static void draw_home(HormigaApp& app); // ui/share.cpp
    static bool sync_prepare(HormigaApp& app, double now, bool force);
    static void sync_tick(HormigaApp& app, double now, bool presence);
    static void apply_incoming(HormigaApp& app);  // start of a frame
    static bool resolve_conflict(HormigaApp& app, const std::string& hash, std::size_t side);
    static std::set<std::pair<std::string, std::string>> private_keys(HormigaApp& app);
    static void swap_state(HormigaApp& app, const std::string& state);
    static void draw_sync_section(HormigaApp& app);
    /* What to do when members exist and none can be heard (ui/share.cpp):
     * nothing until it has gone on a while, then the public-Wi-Fi explanation
     * and this device's networks. Called by the sync section, so both shells. */
    static void draw_network_help(HormigaApp& app);

    /* This device's station lines for the open database (lan-station add). */
    static std::vector<StationLine> read_stations(const std::filesystem::path& file);
    static bool parse_station(const std::string& line, StationLine& out, std::string& error);

    /* The members registry (lan-sharing.md §4), its own small database. */
    static bool add_member(HormigaApp& app, const std::filesystem::path& file,
                           const hormiga::lan::Request& who, const std::string& role,
                           const std::string& invited_by, std::string& error);
    static std::vector<std::map<std::string, std::string>> members(
        HormigaApp& app, const std::filesystem::path& file);
    /* Q121: an admin marks a member `left` (by fingerprint or username) and
     * their links end; a device leaves for good (its row marked, its room key
     * deleted, the data kept). False with `error` when refused. */
    static bool remove_member(HormigaApp& app, const std::string& who, std::string& error);
    static bool leave_for_good(HormigaApp& app, std::string& error);

    /* Presence, for highlighting: the present members whose selection holds
     * `rune` (by id when the peer sent ids). The VIEWS no longer call this --
     * they read `app.roster`, which lan_presence.cpp fills. Kept for the
     * presence strip and the share window. */
    static std::vector<const hormiga::lan::Activity*> on_rune(const LanRuntime& rt,
                                                              const std::string& rune,
                                                              const std::string& id = {});
    static std::string color_of(const LanRuntime& rt, const std::string& fingerprint);

#ifdef HORMIGA_HAVE_NET
    /* Stage C (app/lan_net.cpp). Everything here runs on the FRAME thread
     * except `net_pump`, which only moves bytes. */
    static bool net_open(HormigaApp& app);
    static void net_close(LanRuntime& rt);
    static void net_tick(HormigaApp& app, double now);
    static void net_links(HormigaApp& app, double now);
    static void net_pump(std::shared_ptr<LanRuntime> rt, hormiga::sync::Session* session,
                         const std::string& link, double until);
    static void net_dial(std::shared_ptr<LanRuntime> rt, hormiga::sync::KeyPair keys,
                         hormiga::lan::Activity peer, int port, int tries = 6, std::string pin = {},
                         std::string kem_pin = {}, std::string kind = "lan");
    static void net_listen(std::shared_ptr<LanRuntime> rt, hormiga::sync::KeyPair keys, int port);
#endif

    /* This device's networking preferences, beside the profile (stage B). */
    static std::filesystem::path net_settings_file();
    static void load_net_settings(HormigaApp& app);
    static bool save_net_settings(HormigaApp& app);
    static void refresh_self(HormigaApp& app);   // profile -> net_settings.self

    /* The windows (ui/share.cpp, ui/profile_window.cpp). */
    static void draw_windows(HormigaApp& app);
    static void draw_presence_strip(HormigaApp& app);
    static void draw_profile(HormigaApp& app);
    static void draw_share(HormigaApp& app);
    static void draw_discover(HormigaApp& app);
    static void draw_discover_body(HormigaApp& app);  // also the phone's Together screen
    static void draw_profile_body(HormigaApp& app);   // also the phone's Me screen
    static void draw_look_maker(HormigaApp& app);     // the figure, chosen: the profile's top
    static void draw_log_out(HormigaApp& app);        // Settings > Advanced, on both front-ends
    static void draw_request(HormigaApp& app);
    /* A person's picture or, without one, their ant on their colour (app/avatar_draw.hpp). */
    static void draw_avatar(HormigaApp& app, const std::string& png_path, const std::string& name,
                            const std::string& color, float x, float y, float size);
    /* Highlighting (lan-sharing.md §6): marks on the last-drawn list row, and
     * outlines on a node canvas whose top-left screen corner is (x, y). */

    /* `effect lan-offers`, `effect lan-share`, `effect lan-join` (headless). */
    static int cli(HormigaApp& app, std::string_view op, const std::vector<std::string>& args,
                   const std::string& state_json, std::string& value);
};
