#!/bin/bash
# Creates a self-signed code-signing certificate, imports it into the
# login keychain and trusts it for code signing (asks for the login
# password once). Builds signed with this identity keep macOS's permission
# grants — and their signature — stable across updates.
#
#   scripts/gen-cert.sh                     # identity "Rust Commander"
#   scripts/gen-cert.sh "My Name"           # a custom identity name
#
# The base64 P12 it prints is what the CI workflow reads from the
# MACOS_CERT_P12 secret, so CI builds carry the same signature.
set -euo pipefail

NAME="${1:-Rust Commander}"
TMP="$(mktemp -d /tmp/rust-commander-cert.XXXXXX)"
cleanup() { rm -rf "$TMP"; }
trap cleanup EXIT

echo "==> generating the certificate \"$NAME\" (valid 10 years)"
openssl req -x509 -newkey rsa:3072 -nodes -days 3650 \
  -subj "/CN=$NAME/O=rust-commander" \
  -addext "keyUsage=digitalSignature" \
  -addext "extendedKeyUsage=codeSigning" \
  -keyout "$TMP/key.pem" -out "$TMP/cert.pem"

echo "==> packing the P12"
openssl pkcs12 -export -out "$TMP/rc.p12" -inkey "$TMP/key.pem" -in "$TMP/cert.pem" \
  -password pass:rust-commander

echo "==> importing into the login keychain"
security import "$TMP/rc.p12" -P rust-commander -T /usr/bin/codesign

echo "==> trusting it for code signing (asks for the login password)"
sudo security add-trusted-cert -d -r trustRoot -p codeSign "$TMP/cert.pem"

echo
echo "Done. Sign a build with:"
echo "  codesign --force --deep -s \"$NAME\" <app>"
echo
echo "Base64 P12 for the MACOS_CERT_P12 secret (CI):"
base64 -i "$TMP/rc.p12"
