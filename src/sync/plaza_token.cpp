/* sync/plaza_token.cpp — see plaza_token.hpp. */
#include "sync/plaza_token.hpp"

#include <sodium.h>

namespace hormiga::sync::plaza {
namespace {

bool ready() {
    static const bool ok = sodium_init() >= 0;
    return ok;
}

std::string to_hex(const unsigned char* p, std::size_t n) {
    std::string out(n * 2 + 1, '\0');
    sodium_bin2hex(out.data(), out.size(), p, n);
    out.pop_back();
    return out;
}

bool lower_hex(const std::string& s, std::size_t n) {
    if (s.size() != n) return false;
    for (char c : s)
        if (!((c >= '0' && c <= '9') || (c >= 'a' && c <= 'f'))) return false;
    return true;
}

std::string keyed_hash(const std::string& key, const std::string& msg) {
    unsigned char out[32];
    if (crypto_generichash(out, sizeof out, reinterpret_cast<const unsigned char*>(msg.data()), msg.size(),
                           reinterpret_cast<const unsigned char*>(key.data()), key.size()) != 0)
        return {};
    std::string r(reinterpret_cast<const char*>(out), sizeof out);
    sodium_memzero(out, sizeof out);
    return r;
}

std::string message(const std::string& tag_id, const std::string& pin, int epoch) {
    return "hormiga-bestowal-v1|" + tag_id + "|" + pin + "|" + std::to_string(epoch);
}

}  // namespace

std::string new_tag_id() {
    if (!ready()) return {};
    unsigned char id[16];
    randombytes_buf(id, sizeof id);
    return to_hex(id, sizeof id);
}

std::string master_key(const std::string& kem_secret) {
    if (!ready() || kem_secret.size() != 32) return {};
    return keyed_hash(kem_secret, "hormiga-plaza-master-v1");
}

std::string tag_key(const std::string& master, const std::string& tag_id) {
    if (!ready() || master.size() != 32 || !lower_hex(tag_id, 32)) return {};
    return keyed_hash(master, "hormiga-plaza-tag-v1|" + tag_id);
}

std::string token(const std::string& tag_key, const std::string& tag_id, const std::string& pin, int epoch) {
    static_assert(crypto_auth_KEYBYTES == 32 && crypto_auth_BYTES == 32, "HMAC-SHA-512-256");
    if (!ready() || tag_key.size() != crypto_auth_KEYBYTES || !lower_hex(tag_id, 32) || !lower_hex(pin, 32) ||
        epoch < 1)
        return {};
    const std::string m = message(tag_id, pin, epoch);
    unsigned char mac[crypto_auth_BYTES];
    crypto_auth(mac, reinterpret_cast<const unsigned char*>(m.data()), m.size(),
                reinterpret_cast<const unsigned char*>(tag_key.data()));
    return to_hex(mac, sizeof mac);
}

bool verify(const std::string& tag_key, const std::string& tag_id, const std::string& pin, int epoch,
            const std::string& token_hex) {
    if (!ready() || tag_key.size() != crypto_auth_KEYBYTES || !lower_hex(tag_id, 32) || !lower_hex(pin, 32) ||
        epoch < 1 || !lower_hex(token_hex, crypto_auth_BYTES * 2))
        return false;
    unsigned char mac[crypto_auth_BYTES];
    std::size_t n = 0;
    if (sodium_hex2bin(mac, sizeof mac, token_hex.data(), token_hex.size(), nullptr, &n, nullptr) != 0 ||
        n != sizeof mac)
        return false;
    const std::string m = message(tag_id, pin, epoch);
    return crypto_auth_verify(mac, reinterpret_cast<const unsigned char*>(m.data()), m.size(),
                              reinterpret_cast<const unsigned char*>(tag_key.data())) == 0;
}

}  // namespace hormiga::sync::plaza
