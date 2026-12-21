/* sync/pin_words.cpp — see pin_words.hpp. */
#include "sync/pin_words.hpp"

#include <sodium.h>

#include <algorithm>
#include <cstdint>

namespace hormiga::pinwords {

namespace {

const char* const kWords[2048] = {
#include "../../vendor/bip39/english.inc"
};

int hex_val(char c) {
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'a' && c <= 'f') return c - 'a' + 10;
    if (c >= 'A' && c <= 'F') return c - 'A' + 10;
    return -1;
}

std::string lower(std::string s) {
    for (char& c : s)
        if (c >= 'A' && c <= 'Z') c = (char)(c - 'A' + 'a');
    return s;
}

std::vector<std::string> split_words(const std::string& typed) {
    std::vector<std::string> out;
    std::string cur;
    for (char c : typed) {
        if (c == ' ' || c == '-' || c == ',' || c == '\t' || c == '\n' || c == '\r' || c == '.' ||
            (unsigned char)c == 0xC2 || (unsigned char)c == 0xB7) {  // "·" is C2 B7
            if (!cur.empty()) out.push_back(lower(cur)), cur.clear();
        } else {
            cur += c;
        }
    }
    if (!cur.empty()) out.push_back(lower(cur));
    return out;
}

/* the 32 hex a pin was typed as before: spaces and dashes dropped */
std::string hex_pin(const std::string& typed) {
    std::string s;
    for (char c : typed) {
        if (c == ' ' || c == '-' || c == '\t') continue;
        if (hex_val(c) < 0) return {};
        s += (char)(c >= 'A' && c <= 'F' ? c - 'A' + 'a' : c);
    }
    return s.size() == 32 ? s : std::string();
}

}  // namespace

const std::vector<std::string>& word_list() {
    static const std::vector<std::string> v(std::begin(kWords), std::end(kWords));
    return v;
}

int word_index(const std::string& word) {
    const std::string w = lower(word);
    if (w.size() < 3) return -1;
    for (int i = 0; i < 2048; ++i)
        if (w == kWords[i]) return i;
    if (w.size() < 4) return -1;
    /* four letters name one word; more letters must agree with it */
    int found = -1;
    for (int i = 0; i < 2048; ++i) {
        const std::string k = kWords[i];
        if (k.compare(0, 4, w, 0, 4) != 0) continue;
        if (w.size() > k.size() || k.compare(0, w.size(), w) != 0) continue;
        if (found >= 0) return -1;
        found = i;
    }
    return found;
}

std::vector<std::string> words_of_pin(const std::string& pin) {
    if (pin.size() != 32) return {};
    unsigned char b[16];
    for (int i = 0; i < 16; ++i) {
        const int hi = hex_val(pin[2 * i]), lo = hex_val(pin[2 * i + 1]);
        if (hi < 0 || lo < 0) return {};
        b[i] = (unsigned char)(hi * 16 + lo);
    }
    unsigned char h[crypto_hash_sha256_BYTES];
    crypto_hash_sha256(h, b, sizeof b);
    /* 128 bits, then the first 4 bits of the hash: 132 bits, 12 words */
    std::vector<std::string> out;
    std::uint32_t acc = 0;
    int bits = 0;
    auto push = [&](unsigned v, int n) {
        acc = (acc << n) | v;
        bits += n;
        while (bits >= 11) {
            out.push_back(kWords[(acc >> (bits - 11)) & 2047]);
            bits -= 11;
            acc &= (1u << bits) - 1;
        }
    };
    for (unsigned char c : b) push(c, 8);
    push(h[0] >> 4, 4);
    return out;
}

std::string pin_as_words(const std::string& pin) {
    const auto w = words_of_pin(pin);
    if (w.size() != 12) return {};
    std::string s;
    for (std::size_t i = 0; i < w.size(); ++i) {
        if (i) s += (i % 4 == 0) ? "  \xC2\xB7  " : " ";
        s += w[i];
    }
    return s;
}

std::string pin_from_typed_words(const std::string& typed, std::string* why) {
    if (std::string h = hex_pin(typed); !h.empty()) return h;
    const auto w = split_words(typed);
    if (w.size() != 12) {
        if (why) *why = "a pin is twelve words (" + std::to_string(w.size()) + " typed)";
        return {};
    }
    std::uint32_t acc = 0;
    int bits = 0;
    std::vector<unsigned char> b;
    unsigned check = 0;
    for (std::size_t i = 0; i < 12; ++i) {
        const int k = word_index(w[i]);
        if (k < 0) {
            if (why) *why = "'" + w[i] + "' is not one of the words";
            return {};
        }
        acc = (acc << 11) | (std::uint32_t)k;
        bits += 11;
        while (bits >= 8 && b.size() < 16) {
            b.push_back((unsigned char)((acc >> (bits - 8)) & 0xFF));
            bits -= 8;
            acc &= (1u << bits) - 1;
        }
    }
    check = acc & 0xF;  // the 4 bits left
    unsigned char h[crypto_hash_sha256_BYTES];
    crypto_hash_sha256(h, b.data(), b.size());
    if ((h[0] >> 4) != check) {
        if (why) *why = "the words do not check: one of them was misheard or mistyped";
        return {};
    }
    static const char* hx = "0123456789abcdef";
    std::string out;
    for (unsigned char c : b) out += hx[c >> 4], out += hx[c & 15];
    return out;
}

std::string code_words(const std::string& code) {
    static const std::string abc = "23456789ABCDEFGHJKMNPQRSTUVWXYZ";
    if (code.size() != 6) return {};
    std::uint64_t v = 0;
    for (char c : code) {
        const auto p = abc.find(c);
        if (p == std::string::npos) return {};
        v = v * 31 + p;
    }
    /* 31^6 < 2^33: three words hold it exactly */
    return std::string(kWords[(v >> 22) & 2047]) + " " + kWords[(v >> 11) & 2047] + " " + kWords[v & 2047];
}

}  // namespace hormiga::pinwords
