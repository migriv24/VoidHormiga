# libsodium — vendored as source (since 2026-12-08)

- **What**: libsodium **1.0.22**, the one crypto dependency
  (okf/concepts/platform/security.md: libsodium only, never hand-roll). ISC
  license (`LICENSE`, from the same release).
- **Why 1.0.22**: it is the first release with **X-Wing** (`crypto_kem_*`:
  ML-KEM-768 + X25519) and ML-KEM-768, the post-quantum KEM the sync handshake
  authenticates with since 2026-12-08 (protocol 3). It also has
  `crypto_kdf_hkdf_sha256_*`, which the handshake's key schedule uses. It has
  no post-quantum signature, which is why the handshake proves identity by
  decapsulation (KEMTLS-style) instead.
- **Source**: `libsodium-1.0.22.tar.gz` from
  https://download.libsodium.org/libsodium/releases/, released 2026-04-09.
  SHA-256 `adbdd8f16149e81ac6078a03aca6fc03b592b89ef7b5ed83841c086191be3349`.
  **Its minisign signature was verified** (timestamp 1775774745) against
  libsodium's published key
  (`RWQf6LRCGA9i53mlYecO4IzT51TGPpvWucNSCh1CBM0QTaLn73Y7GFO3`) with
  `android/verify_minisig.py`, which needs only Python's `cryptography`.
- **What is kept**: `src/libsodium/` of the tarball, with its autotools files
  (`Makefile.am`, `Makefile.in`, `version.h.in`) removed and
  `include/sodium/version.h` taken from the tarball's `builds/msvc/version.h`
  (the file `configure` would write; it names 1.0.22).
- **Built by `CMakeLists.txt` here**, translated from libsodium's own
  `build.zig`, so there is no `configure` and no POSIX shell to need: every
  `.c` file, the x86-64 assembly only off Windows, the per-OS and per-CPU
  defines `build.zig` uses, and its flags. One static `sodium` target for the
  desktop, the CLI, the station and Android alike. **Q67 is closed by this**:
  the prebuilt Windows `.a` this folder held until 2026-12-08 was a dependency
  on one toolchain dressed as a vendored file; the first Linux build found it.
- **Verified 2026-12-08**: 15 of libsodium's own test programs, built from
  this tree with this CMake, passed on Windows (MSYS2 UCRT64 GCC 15.2);
  Hormiga's vault, backup and sync tests (the handshake's X-Wing among them)
  pass against it. Not yet built on Linux, macOS or Android from this tree.
- **To update**: verify the new tarball's signature, replace `src/libsodium/`
  and `LICENSE`, re-take `version.h`, diff `build.zig` against the last one for
  new files or defines, and run libsodium's tests and Hormiga's.
