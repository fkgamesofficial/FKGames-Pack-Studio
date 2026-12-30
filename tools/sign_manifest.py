#!/usr/bin/env python3
"""Ed25519 manifest signing tool. Private key stays on the signing machine.
Usage: python sign_manifest.py <manifest.json> <private_key.pem>
"""
import sys, json
from cryptography.hazmat.primitives.asymmetric import ed25519
from cryptography.hazmat.primitives import serialization

def canonical(m):
    out = bytearray()
    out += m["version"].to_bytes(4, "little")
    out += len(m["entries"]).to_bytes(4, "little")
    for e in m["entries"]:
        p = e["path"].encode()
        out += len(p).to_bytes(4, "little")
        out += p
        out += e["size"].to_bytes(8, "little")
        out += e["sha256"].encode()
    return bytes(out)

def main():
    if len(sys.argv) != 3:
        print("Usage: sign_manifest.py manifest.json private_key.pem")
        return 1
    with open(sys.argv[1]) as f:
        m = json.load(f)
    with open(sys.argv[2], "rb") as f:
        priv = serialization.load_pem_private_key(f.read(), password=None)
    sig = priv.sign(canonical(m))
    m["signature"] = sig.hex()
    print(json.dumps(m, indent=2))
    return 0

if __name__ == "__main__":
    sys.exit(main())
