# .fkgames v3 Design (Not Implemented)

## Purpose
Design a new format that authenticates all security-relevant fields via AES-256-GCM AAD, without breaking existing v1/v2 files.

## Current v2 Limitations
- AAD covers only the 8-byte magic.
- Version, salt, filename, chunk index, and chunk length are not authenticated.
- Nonce is random + counter XOR within a single write call.
- Path traversal is rejected by string check, not canonical path resolution.

## v3 Canonical AAD (proposed)
Little-endian, deterministic:
- Magic (8 bytes)
- Version (u32)
- Algorithm IDs (fixed)
- KDF parameters (Argon2id time/memory/parallelism)
- Salt (16 bytes)
- Pack ID (derived from salt)
- Filename (length-prefixed)
- Chunk index (u32)
- Chunk plaintext length (u32)
- Chunk metadata (if any)

Any change to these fields must fail GCM verification.

## Nonce
- 12-byte random per chunk.
- Counter XOR for uniqueness within a write.
- Document that cross-package nonce reuse is safe because HKDF pack key differs per salt.

## Compatibility
- v1 reader remains.
- v2 reader remains (with documented limitations).
- v3 reader/writer is additive.
- No forced migration of existing files.

## Status
Design only. Implementation requires separate approval.

## Implementation Status (partial)

V3 writer and reader exist in `src/format/fkgames/v3/`.
- Magic: FKGAMES3
- AAD covers: magic, version, salt, filename, chunk index, chunk length
- Nonce: RAND_bytes only (no random_device fallback)
- Path traversal rejected
- V1/V2 readers unchanged

Tests: tests/test_fkgames_v3.cpp (basic write/read, wrong password, path traversal)

## Nonce Design Notes (current)

- Nonce is 12 bytes from RAND_bytes, XOR'd with a local counter.
- Counter is local to a single write call.
- Cross-package nonce reuse is safe because pack key differs per salt (HKDF domain separation).
- Absolute uniqueness is probabilistic for the random part; the counter ensures uniqueness within one write.
- RAND_bytes failure is fail-closed (no random_device fallback).

## Known Limitations

- Algorithm and KDF parameters are hardcoded, not stored or authenticated.
- Pack ID is derived from salt, not independently stored.
- Full per-field metadata tamper tests beyond magic are not yet implemented.
- No UI integration.
