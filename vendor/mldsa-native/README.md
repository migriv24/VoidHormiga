# mldsa-native 2.0.0, as vendored by Void Hormiga

- Upstream: https://github.com/pq-code-package/mldsa-native (the Post-Quantum
  Cryptography Alliance), release v2.0.0.
- Tarball SHA-256:
  `97a7305c32b62cbcae97891823176e18ca96d9eaafc3728587d75bb113862a40`.
- Kept: the `mldsa/` directory and `LICENSE` (Apache-2.0 OR ISC OR MIT),
  unchanged.
- Built as ML-DSA-65 only, portable C (no native backends), with
  `MLD_CONFIG_FILE="mldsa_config.h"` (`src/sync/mldsa_config.h`): libsodium's
  `randombytes_buf` and `sodium_memzero`, and the `hz_mldsa65_` prefix.
- Used only through `src/sync/sign.hpp`. Tested by `tests/sign_smoke.cpp`
  against upstream's ML-DSA-65 known answers.
- Why 2.0.0 and not 2.1.0: 2.1.0 was 13 days old on 2026-12-09.
