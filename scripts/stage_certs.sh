#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
P=build/efi_boot/EFI/amni/programs
[ -f build/cacert.pem ] || curl -sL --max-time 60 https://curl.se/ca/cacert.pem -o build/cacert.pem
mkdir -p "$P/etc/ssl/certs" "$P/etc/pki/tls/certs" "$P/usr/local/ssl/certs" "$P/usr/lib/ssl/certs"
cp build/cacert.pem "$P/etc/ssl/certs/ca-certificates.crt"
cp build/cacert.pem "$P/etc/ssl/cert.pem"
cp build/cacert.pem "$P/etc/pki/tls/certs/ca-bundle.crt"
cp build/cacert.pem "$P/usr/local/ssl/cert.pem"
cp build/cacert.pem "$P/usr/lib/ssl/cert.pem"
echo "OK: staged Mozilla CA bundle at /etc/ssl/certs/ca-certificates.crt (+ etc/ssl, etc/pki, usr/local/ssl, usr/lib/ssl)"
