# Signed Integrity Manifest and Repair

## Current State (commit 1023be9+)

- `SignedManifest`, `canonicalBytes()`, `verifySignature()`, `verifySigned()` exist.
- `verifySignature()` uses OpenSSL Ed25519 with an embedded public key.
- Private key is NOT in the client or repository.
- `attemptRepair()` returns false until a trusted signed HTTPS source exists.
- Invalid signatures, missing files, and hash mismatches are rejected.

## Signing Tool

`tools/sign_manifest.py` signs a manifest JSON with an external private key.

Usage:
```
python tools/sign_manifest.py manifest.json private_key.pem
```

The private key must stay on the signing machine. Never commit it.
The client embeds only the corresponding public key.

## Canonical Format

Little-endian:
- version (u32)
- entry count (u32)
- for each entry: path length (u32), path bytes, size (u64), sha256 hex

## Repair Requirements (Production)

A trusted HTTPS endpoint must provide:
- Signed manifest (Ed25519 signature over canonical bytes)
- Individual files matching the manifest SHA-256 and size

Client behavior:
1. Fetch signed manifest over HTTPS with certificate validation.
2. Verify signature with embedded public key.
3. For each mismatched file, download and verify hash/size.
4. Atomically replace only after verification.
5. Re-verify the full manifest.
6. On any failure, stop. Do not proceed to license or main UI.
7. Never touch user packs, projects, licenses, or settings.

No such endpoint exists yet. `attemptRepair()` correctly returns false.

## License Server Requirements (Production)

- HTTPS API with role-based access (admin / customer)
- Password hashing (Argon2id or bcrypt)
- Device limit (max 2), 30-day transfer cooldown
- Online activation, 7-day offline grace
- Server-side signing of license responses (private key on server)
- Client verifies with public key only
- Admin audit log

Local skeleton exists in `server/license_server.py`. Not a production deployment.

## Android License Manager

Requires Android SDK, Gradle, and a CI workflow.
Not available in the current environment. APK not built.

## .fkgames v2 AAD Scope (current)

The writer currently authenticates only the 8-byte magic (`FKGAMES2`) as AAD.
Version, salt, filename, chunk index, and chunk length are NOT in the AAD.

Implication: tampering those fields does not automatically fail GCM tag verification.
The reader still rejects malformed structures via explicit checks (truncated, short chunk, bad magic).

Expanding AAD to include version/salt/filename would be a protocol change and break existing v2 files.
This is documented but not changed in this stage.
