#!/usr/bin/env bash
# Real TLS 1.3 interop: run amni_tls_client_handshake over a real TCP socket against
# OpenSSL s_server forced to TLS_CHACHA20_POLY1305_SHA256, then decrypt a real HTTP reply.
# Opt-in (needs openssl); NOT part of the hermetic run_tests suite.
set -uo pipefail
cd "$(dirname "$0")/.."
CLANG=${CLANG:-clang}
PORT=${1:-44330}
mkdir -p build/tlsnet
[ -f build/tlsnet/cert.pem ] || MSYS_NO_PATHCONV=1 openssl req -x509 -newkey rsa:2048 -keyout build/tlsnet/key.pem -out build/tlsnet/cert.pem -days 1 -nodes -subj "/CN=localhost" >/dev/null 2>&1
( cd build/tlsnet && openssl s_server -accept "$PORT" -tls1_3 -ciphersuites TLS_CHACHA20_POLY1305_SHA256 -cert cert.pem -key key.pem -www -quiet ) &
SRV=$!
sleep 1
$CLANG -O1 -Iinclude -D_CRT_SECURE_NO_WARNINGS tests/test_tls_net.c src/networking/tls.c src/kernel/x25519.c src/kernel/crypto.c src/kernel/chacha20poly1305.c -lws2_32 -o build/test_tls_net.exe
./build/test_tls_net.exe "$PORT"
RC=$?
kill "$SRV" 2>/dev/null
wait "$SRV" 2>/dev/null
exit $RC
