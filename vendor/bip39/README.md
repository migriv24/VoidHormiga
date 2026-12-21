# BIP-0039 English word list (MIT)

Void Hormiga shows a pin (a profile's 128-bit public fingerprint) as 12 words
instead of 32 hex characters, the way BIP-0039 writes 128 bits: 11 bits a word,
the last word carrying a 4-bit check from SHA-256. Every word is unique by its
first four letters, so four typed letters are enough.

- `english.txt` — the list as published, unchanged
  (sha256 `2f5eed53a4727b4bf8880d8f3f199efc90e58503646d9ff8eff3a2ed3b24dbda`).
- `english.inc` — the same 2048 words as C++ string literals, generated from it.
- `LICENSE` — the BIP's MIT license.

A pin is public, not a secret: the key it names never leaves the device. These
words name a person; they never protect anything.
