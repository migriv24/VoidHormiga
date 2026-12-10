/* app/lan_wire.hpp — what goes on the network when a database is shared, as
 * bytes: the offer on the beacon, presence sealed to the room key, and the rule
 * for a file name that arrives from someone else.
 *
 * okf/concepts/platform/lan-sharing.md §2, §3, §6. Split from `lan_share.cpp`
 * so it can be tested without the application: it depends on `sync/` (the
 * sealing) and the vendored JSON, and on nothing that knows a rune.
 *
 * WHAT IS IN THE CLEAR AND WHAT IS NOT. An OFFER is readable by everyone on the
 * network -- the database's name and description and the host's username -- and
 * is only announced while a person has switched sharing on. PRESENCE says only
 * *a room id* in the clear; who is present and what they are on is sealed with
 * the room key, which only members hold.
 */
#pragma once

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

namespace hormiga::lan {

inline constexpr int kProtocol = 1;
inline constexpr std::size_t kFileChunk = 1 << 20;     // one file message on the wire
/* The largest sync frame a member link accepts: Void Palabra's own max_frame.
 * It was kFileChunk * 4 until 2026-09-25, and a phone's photo is often larger
 * than 4 MB: the link broke on it, Palabra resent it on the next link, and it
 * broke again, so pictures from a phone never arrived anywhere. */
inline constexpr std::size_t kMaxSyncFrame = 64u << 20;
inline constexpr std::size_t kMaxHeader = 4u << 20;    // a join or welcome message
inline constexpr long long kMaxTotal = 16LL << 30;     // refuse a transfer larger than this
inline constexpr int kMaxFiles = 50000;

/* A database someone is offering on this network. */
struct Offer {
    std::string peer_id, db, description, user, color, fingerprint, address;
    int port = 0;
    std::int64_t seen = 0;
};

/* What a member is doing, as the others see it. */
struct Activity {
    std::string fingerprint, user, color, section, mantle;
    std::vector<std::string> selection;
    /* The selected runes' spirit.id, parallel to `selection` (2026-09-19). Two
     * members can each mint a rune with the same NAME; Void Core's id is random
     * and is what sync merges on, so presence matches on it too. Empty from a
     * 0.1.4 peer, which is matched by name as before. */
    std::vector<std::string> ids;
    /* Void Maiz's presence payload (`presence_to_json`), carried whole. It is
     * the real one from 0.1.5 on; the fields above stay so a 0.1.4 peer is
     * still understood, and are how a 0.1.4 peer understands us. */
    std::string presence;
    /* WHERE TO REACH THIS DEVICE FOR SYNC (2026-09-19). It used to be one
     * constant for everybody, which is right on two machines and wrong on one:
     * a second Hormiga on this host dialled its OWN listener, because the
     * address and the port both matched. The port a database shares on decides
     * it (share.port + 1), so two databases on one machine differ. 0 = a 0.1.4
     * peer, which is only ever on kMemberSyncPort. */
    int sync_port = 0;
    std::string version;   // what this member's replica shows (lan-sharing.md §3b)
    std::string address;   // filled in by the receiver, from the datagram
    std::int64_t seen = 0;
    std::uint32_t heard = 0; // the receiver's count of this member's beacons (never sent)
};

/* 16 random bytes as hex after a prefix: a replica id (unique per device and per
 * database, which is what Void Palabra requires of one). */
std::string random_id(const char* prefix);

std::string b64(const std::string& raw);
std::string unb64(const std::string& text);  // "" on malformed input

/* 32 random bytes, and a short public name for them: members recognise their
 * room's beacons by this id, and learn nothing else from it. */
std::string new_room_key();
std::string room_id(const std::string& room_key);

/* A DATABASE IS ITS OWN ROOM (2026-10-18). The key a device uses is never the
 * 32 bytes of the key file: it is those bytes bound to the database's sync id,
 * so two databases that ended up holding one key file -- every database a
 * phone keeps in its one folder did -- are still two rooms that cannot hear
 * each other. "" unless the key is 32 bytes and the id is not empty. */
std::string database_room(const std::string& file_key, const std::string& database_id);

/* What a member link proves before its first frame: that the device on the
 * other end holds THIS database's room. `session_code` is the hex of the
 * session's channel binding (Session::channel_binding, since 2026-12-08: it
 * was the SAS, a function of the two public keys, which made a recorded proof
 * replayable), so a proof is good for one connection only; it travels inside
 * the sealed stream, so nobody else can see it. 64 hex characters. */
std::string room_proof(const std::string& room_key, const std::string& session_code,
                       const std::string& fingerprint);

/* The beacon's opaque `extra`: an optional offer, an optional room id with its
 * sealed presence. Trimmed to fit one datagram (sync::kMaxBeacon). */
std::string beacon_extra(const Offer* offer, const std::string& room,
                         const std::string& sealed_activity);
struct ExtraParts {
    bool has_offer = false;
    Offer offer;
    std::string room, sealed;
};
bool read_extra(const std::string& extra, ExtraParts& out);

std::string seal_activity(const Activity& a, const std::string& room_key);
bool open_activity(const std::string& sealed, const std::string& room_key, Activity& out);

/* A file name that came from the other device. Relative, no `..`, no drive or
 * root, no backslash, no control characters, not absurdly long. The joining
 * device writes only names this accepts: a host that names `../../.bashrc`
 * would otherwise be writing wherever it liked. */
bool safe_rel(const std::string& rel);

/* A folder-safe version of a database's name, for the file it arrives as. */
std::string file_stem(const std::string& name);

/* Why sharing over the local network is refused while a database is open in a
 * store (issue #6, 2026-11-25): Core holds only the loaded working set, so
 * `export_state()` would pack a database missing most of its runes, and packing
 * the whole .miga would send the private runes the plan exists to strip. Empty
 * when sharing may proceed. */
inline std::string sharing_refusal(bool partial) {
    return partial ? "this database is larger than this computer holds at once, so sharing it would send only the "
                     "loaded part - sharing is not offered until it can send the whole database"
                   : std::string();
}

}  // namespace hormiga::lan
