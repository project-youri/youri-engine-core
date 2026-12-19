#!/usr/bin/env bash
# Usage: sign.sh <file>...   Needs ENGINE_SIGNING_KEY (PEM, Ed25519 private key). Writes <file>.sig and a sha256 list.
set -euo pipefail
printf '%s' "$ENGINE_SIGNING_KEY" > /tmp/key.pem
for f in "$@"; do openssl pkeyutl -sign -rawin -inkey /tmp/key.pem -in "$f" -out "$f.sig"; done
sha256sum "$@" > SHA256SUMS
rm -f /tmp/key.pem
