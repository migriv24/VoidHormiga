/* platform/profile.hpp — the person at THIS computer, outside every database.
 *
 * okf/concepts/platform/lan-sharing.md §1. The author (2026-09-16): *"a 'profile'
 * window. this is INDEPENDENT on a database. this is information that exists for
 * any database. this will automatically check what device the user has, their
 * operating system, the version of hormiga, etc. … This page will also allow the
 * user to set a username. no passwords yet."*
 *
 * WHAT IS STORED: a username, a preferred colour, a picture, and a keypair --
 * in the user's settings folder, never in a database. WHAT IS DETECTED: the
 * device facts, on every call, because a stored copy is wrong after the next
 * update.
 *
 * A PROFILE IS A CREDENTIAL, NOT A PERSON (identity.md). It never becomes a
 * contact and never publishes. The private key is a file with owner-only
 * permissions on POSIX -- the SSH posture, stated rather than dressed up, because
 * the author asked for no password yet. Sealing it to a passphrase is the vault
 * primitive and a later step.
 *
 * No GUI and no Void Core here: the window is ui/profile.cpp, and the Core
 * version is handed in by the caller that has one.
 */
#pragma once

#include <filesystem>
#include <string>
#include <vector>

namespace hormiga {
class Vault;  // platform/vault.hpp
}

namespace hormiga::profile {

struct Profile {
    std::string username;    // "" until the person sets one
    std::string color;       // "#rrggbb", the colour this person PREFERS
    std::string avatar;      // file name inside dir(); "" = the drawn default
    std::string public_key;  // 32 raw bytes (X25519, crypto_kx) -- public
    std::string secret_key;  // 32 raw bytes -- NEVER transmitted, never logged
    /* 2026-12-08: the X-Wing (post-quantum) key that authenticates this
     * person's devices in the sync handshake. Kept in profile.kem, drawn on
     * its own (never derived from the X25519 key above). */
    std::string kem_public;  // 1216 raw bytes -- public, derived from the seed
    std::string kem_secret;  // 32-byte seed -- NEVER transmitted, never logged
    /* 2026-12-09 (Q191): the post-quantum SIGNING key, ML-DSA-65 with Ed25519
     * as padding (sync/sign.hpp), in profile.sign. What signs a change, a
     * report, a station line; never used to prove a link (the X-Wing key does).
     * Only the seed: its public key is sync::sign::public_of(sign_secret). */
    std::string sign_secret;  // 32-byte seed -- NEVER transmitted, never logged
    std::string created;     // ISO date
    /* 2026-12-20 (the plaza): how this person is drawn, ten hex
     * (domain/look.hpp; "" = grown from the pin until they choose), and what
     * this device is ("phone", "tablet", "laptop", "desktop"; "" = guessed). */
    std::string look;
    std::string device;
};

/* `HORMIGA_PROFILE_DIR` when set (two profiles on one machine, for testing);
 * otherwise the per-OS settings folder. Created on demand. */
std::filesystem::path dir();

/* Load the profile, making the keypair and a colour on first run. Never fails
 * outright: a profile that cannot be written still works for this session, and
 * `error` says why it will not be remembered. */
Profile load_or_create(std::string* error = nullptr);
bool save(const Profile& p, std::string* error = nullptr);

/* LOG OUT: delete this device's profile (its keys, its picture). The next
 * load_or_create makes a new one. Every credential sealed with the old key
 * (credentials_key) can no longer be opened, which is what logging out means
 * here: there is no account to log back into (the author, 2026-09-25: no
 * server, "we'll fix the loggin issue later"). */
bool erase(std::string* error = nullptr);

/* Copy a picked picture into dir() as the avatar. "" = reset to the default. */
bool set_avatar(Profile& p, const std::filesystem::path& picked, std::string* error = nullptr);
std::filesystem::path avatar_path(const Profile& p);  // "" when default

/* A small square PNG of the avatar (centre-cropped, box-filtered), for sending
 * to other members. "" when there is no picture or it cannot be decoded. */
std::string avatar_png(const Profile& p, int size = 64);

/* THE KEY THAT SEALS THIS PERSON'S CREDENTIALS (2026-09-25). The author: an
 * "Encrypt credentials" option "would imply to a user that they aren't
 * automatically encrypted ... they shouldn't need to [manage encryption]". So
 * the credential vault is sealed with a key this profile already holds:
 * derived from the profile's secret key by libsodium's KDF under its own
 * context ("hrmgcred"), never stored, and returned hex so it opens the vault
 * as its passphrase would. Whoever can read this profile's folder can open the
 * vault: the threat model of saved logins in most applications, recorded in
 * okf/concepts/platform/security.md. Deleting the profile (log out) makes the
 * credentials unrecoverable, which is what logging out promises.
 * "" when the profile has no secret key. */
std::string credentials_key(const Profile& p);

/* SINCE 2026-12-08 the key comes from BOTH secrets, the X25519 one and the
 * X-Wing seed: the ruling that elliptic curves may fall made a key derived from
 * the X25519 secret alone one that anyone holding the public key could compute.
 * `credentials_key_legacy` is the one before (X25519 only), kept to open a vault
 * sealed with it. */
std::string credentials_key_legacy(const Profile& p);

/* Open the credential vault at `path` with this profile's key. A vault sealed
 * with the legacy key opens with it and is resealed with the current one at
 * once, so the old key opens nothing afterwards. False if neither opens it (a
 * passphrase vault, or another profile's). */
bool unlock_credentials(::hormiga::Vault& vault, const std::string& path, const Profile& p);

/* The name a person sees when no username is set yet. */
std::string display_name(const Profile& p);

/* THE PERSON, IN A FOLDER THE APPS SHARE (2026-12-04, the author: "get profile
 * info from folder ... use the same profile across all the applications").
 * `<folder>/hormiga-profile/person.json` and its picture: the name, the colour,
 * the picture, and NEVER the keys (Q157: a secret key in a folder any app with
 * file access can read is a credential on a shelf; each app stays its own
 * member, which is what lets two apps on one phone sync with each other). */
std::filesystem::path person_file(const std::filesystem::path& folder);
bool share_person(const Profile& p, const std::filesystem::path& folder, std::string* error = nullptr);
/* Take the person from the folder into `p` (and save it). False with `error`
 * empty when the folder holds none. */
bool take_person(Profile& p, const std::filesystem::path& folder, std::string* error = nullptr);
/* What the folder's person says, without taking it ("" fields = none there). */
Profile peek_person(const std::filesystem::path& folder);

struct Fact {
    std::string label, value;
};

/* Operating system and version, device name, architecture, cores, memory, the
 * Hormiga version, and whatever the caller adds (the Void Core version, the
 * graphics renderer). Detected now. */
std::vector<Fact> device_facts(const std::vector<Fact>& extra = {});

}  // namespace hormiga::profile
