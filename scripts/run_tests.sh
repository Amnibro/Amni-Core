#!/usr/bin/env bash
# Build + run the Amni-Core test suite (focused execution/crypto tests + the
# full kernel unit suite). No `make` needed. The full suite needs a large stack
# (some tests use big local buffers) — hence the /STACK linker flag on Windows.
set -uo pipefail
cd "$(dirname "$0")/.."
CLANG=${CLANG:-clang}
CF="-O1 -Iinclude -D_CRT_SECURE_NO_WARNINGS"
mkdir -p build
fails=0
run(){ if ./"$1" "${@:2}" >/tmp/amni_t.log 2>&1; then echo "  PASS  $1"; else echo "  FAIL  $1 (rc=$?)"; tail -3 /tmp/amni_t.log; fails=$((fails+1)); fi; }

echo "[focused] building guests + tests ..."
( cd programs && OUTDIR=../build bash build.sh >/dev/null 2>&1; OUTDIR=../build bash build_win.sh >/dev/null 2>&1; OUTDIR=../build bash build_mac.sh >/dev/null 2>&1 )
$CLANG $CF tests/test_elf_run.c   src/kernel/loader_elf.c   src/kernel/exec.c -o build/test_elf_run.exe 2>/dev/null
$CLANG $CF tests/test_macho_run.c src/kernel/loader_macho.c src/kernel/exec.c -o build/test_macho_run.exe 2>/dev/null
if [[ "${OSTYPE:-}" == "msys"* || "${OSTYPE:-}" == "cygwin"* || "${OSTYPE:-}" == "win32"* ]]; then
  $CLANG $CF tests/test_pe_run.c src/kernel/loader_pe.c src/kernel/loader.c src/kernel/loader_elf.c src/kernel/loader_macho.c src/kernel/exec.c src/kernel/win32_thunks.c src/kernel/compat_win32.c src/kernel/crypto.c -o build/test_pe_run.exe 2>/dev/null
else
  gcc -O1 -Iinclude -D_CRT_SECURE_NO_WARNINGS -mabi=ms -c src/kernel/win32_thunks.c -o build/win32_thunks.o 2>/dev/null
  $CLANG $CF tests/test_pe_run.c src/kernel/loader_pe.c src/kernel/loader.c src/kernel/loader_elf.c src/kernel/loader_macho.c src/kernel/exec.c src/kernel/compat_win32.c build/win32_thunks.o src/kernel/crypto.c -o build/test_pe_run.exe 2>/dev/null
fi
$CLANG $CF tests/test_chacha20poly1305.c src/kernel/chacha20poly1305.c -o build/test_cc20.exe 2>/dev/null
$CLANG $CF tests/test_tls_aead.c src/networking/tls.c src/kernel/crypto.c src/kernel/x25519.c src/kernel/chacha20poly1305.c src/kernel/aesgcm.c -o build/test_tls_aead.exe 2>/dev/null
$CLANG $CF tests/test_tls_keysched.c src/networking/tls.c src/kernel/crypto.c src/kernel/x25519.c src/kernel/chacha20poly1305.c src/kernel/aesgcm.c -o build/test_tls_keysched.exe 2>/dev/null
$CLANG $CF tests/test_x25519.c src/kernel/x25519.c -o build/test_x25519.exe 2>/dev/null
$CLANG $CF tests/test_tls_handshake.c src/networking/tls.c src/kernel/x25519.c src/kernel/crypto.c src/kernel/chacha20poly1305.c src/kernel/aesgcm.c -o build/test_tls_handshake.exe 2>/dev/null
$CLANG $CF tests/test_tls_transcript.c src/networking/tls.c src/kernel/x25519.c src/kernel/crypto.c src/kernel/chacha20poly1305.c src/kernel/aesgcm.c -o build/test_tls_transcript.exe 2>/dev/null
$CLANG $CF tests/test_tls_appsecrets.c src/networking/tls.c src/kernel/x25519.c src/kernel/crypto.c src/kernel/chacha20poly1305.c src/kernel/aesgcm.c -o build/test_tls_appsecrets.exe 2>/dev/null
$CLANG $CF tests/test_tls_record.c src/networking/tls.c src/kernel/x25519.c src/kernel/crypto.c src/kernel/chacha20poly1305.c src/kernel/aesgcm.c -o build/test_tls_record.exe 2>/dev/null
$CLANG $CF tests/test_tls_selftest.c src/networking/tls_selftest.c src/networking/tls.c src/kernel/x25519.c src/kernel/crypto.c src/kernel/chacha20poly1305.c src/kernel/aesgcm.c -o build/test_tls_selftest.exe 2>/dev/null
$CLANG $CF tests/test_pm4_conformance.c src/kernel/pm4.c -o build/test_pm4.exe 2>/dev/null
$CLANG $CF tests/test_amniscript.c src/kernel/amniscript.c -o build/test_amniscript.exe 2>/dev/null
$CLANG $CF tests/test_seg32.c src/kernel/seg32.c -o build/test_seg32.exe 2>/dev/null
$CLANG $CF tests/test_ksubstrate.c src/kernel/ksubstrate.c -o build/test_ksubstrate.exe 2>/dev/null
$CLANG $CF tests/test_linuxabi.c tests/mock_efi.c src/kernel/linuxabi.c src/kernel/exec.c src/kernel/ksubstrate.c -o build/test_linuxabi.exe 2>/dev/null
$CLANG $CF tests/test_x509.c src/kernel/x509.c -o build/test_x509.exe 2>/dev/null
$CLANG $CF tests/test_aesgcm.c src/kernel/aesgcm.c -o build/test_aesgcm.exe 2>/dev/null
$CLANG $CF tests/test_rsa.c src/kernel/rsa.c -o build/test_rsa.exe 2>/dev/null
$CLANG $CF tests/test_certlink.c src/kernel/x509.c src/kernel/rsa.c src/kernel/crypto.c -o build/test_certlink.exe 2>/dev/null
$CLANG $CF tests/test_ecdsa.c src/kernel/ec_p256.c -o build/test_ecdsa.exe 2>/dev/null
$CLANG $CF tests/test_eccertlink.c src/kernel/x509.c src/kernel/ec_p256.c src/kernel/crypto.c -o build/test_eccertlink.exe 2>/dev/null
$CLANG $CF tests/test_sha384.c src/kernel/sha512.c -o build/test_sha384.exe 2>/dev/null
$CLANG $CF tests/test_ecdsa384.c src/kernel/ec_p384.c -o build/test_ecdsa384.exe 2>/dev/null
$CLANG $CF tests/test_chain.c src/kernel/certverify.c src/kernel/x509.c src/kernel/rsa.c src/kernel/ec_p256.c src/kernel/ec_p384.c src/kernel/sha512.c src/kernel/crypto.c -o build/test_chain.exe 2>/dev/null
echo "[focused] running ..."
run build/test_elf_run.exe   build/hello.elf
run build/test_macho_run.exe build/hellomac
run build/test_pe_run.exe    build/hellowin.exe
run build/test_pe_run.exe    build/wincalc.exe
run build/test_pe_run.exe    build/winfile.exe
run build/test_pe_run.exe    build/winio2.exe
run build/test_pe_run.exe    build/winmsvc.exe
run build/test_pe_run.exe    build/winenv.exe
run build/test_pe_run.exe    build/wincon2.exe
run build/test_pe_run.exe    build/winhello_gui.exe
run build/test_pe_run.exe    build/winmsg_gui.exe
run build/test_pe_run.exe    build/winpaint_gui.exe
run build/test_pe_run.exe    build/winclick_gui.exe
run build/test_pe_run.exe    build/winkey_gui.exe
run build/test_pe_run.exe    build/wintext_gui.exe
run build/test_pe_run.exe    build/winreg.exe
run build/test_pe_run.exe    build/winmore.exe
run build/test_pe_run.exe    build/winmmap.exe
run build/test_pe_run.exe    build/winsock.exe
run build/test_pe_run.exe    build/winweb.exe
run build/test_pe_run.exe    build/winadvance.exe
run build/test_pe_run.exe    build/winstorage.exe
run build/test_pe_run.exe    build/winmem.exe
run build/test_pe_run.exe    build/winclip.exe
run build/test_pe_run.exe    build/winatomic.exe
run build/test_pe_run.exe    build/winpix.exe
run build/test_pe_run.exe    build/win32hi.exe
run build/test_pe_run.exe    build/win32gui.exe
run build/test_pe_run.exe    build/win32more.exe
run build/test_cc20.exe
run build/test_tls_aead.exe
run build/test_tls_keysched.exe
run build/test_x25519.exe
run build/test_tls_handshake.exe
run build/test_tls_transcript.exe
run build/test_tls_appsecrets.exe
run build/test_tls_record.exe
run build/test_tls_selftest.exe
run build/test_pm4.exe
run build/test_amniscript.exe
run build/test_seg32.exe
run build/test_ksubstrate.exe
run build/test_linuxabi.exe
run build/test_x509.exe
run build/test_aesgcm.exe
run build/test_rsa.exe
run build/test_certlink.exe
run build/test_ecdsa.exe
run build/test_eccertlink.exe
run build/test_sha384.exe
run build/test_ecdsa384.exe
run build/test_chain.exe

echo "[suite] building full kernel unit suite ..."
CORE=$(sed -n '/^CORE_SRCS = /,/^TEST_SRCS/p' Makefile | grep -oE '\$\([A-Z_]+_DIR\)/[a-z0-9_]+\.c' | grep -v TESTS_DIR \
  | sed -e 's#\$(KERNEL_DIR)#src/kernel#' -e 's#\$(DRIVERS_DIR)#src/drivers#' -e 's#\$(FS_DIR)#src/filesystem#' -e 's#\$(NET_DIR)#src/networking#' -e 's#\$(SRC_DIR)#src#' | sort -u | tr '\n' ' ')
STACK_FLAG="-Wl,-z,stack-size=0x8000000"
if [[ "${OSTYPE:-}" == "msys"* || "${OSTYPE:-}" == "cygwin"* || "${OSTYPE:-}" == "win32"* ]]; then
  STACK_FLAG="-Xlinker /STACK:0x8000000"
fi
make -s -j7 he-host >/dev/null 2>&1
HEO=$(sed -n "s/^HE_MODS = //p" Makefile | tr " " "\n" | sed "s#.*#build/he_&_host.o#" | tr "\n" " ")
$CLANG $CF $STACK_FLAG -o build/test_kernel.exe tests/test_kernel.c $CORE $HEO 2>/tmp/amni_suite_build.log
if [ $? -ne 0 ]; then echo "  FAIL  suite build"; grep -i error: /tmp/amni_suite_build.log | head; fails=$((fails+1)); else
  if ./build/test_kernel.exe >/tmp/amni_suite.log 2>&1; then echo "  PASS  full suite: $(grep -oE '[0-9]+ passed, [0-9]+ failed' /tmp/amni_suite.log | tail -1)"; else echo "  FAIL  full suite"; tail -3 /tmp/amni_suite.log; fails=$((fails+1)); fi
fi
echo "========================================"
[ $fails -eq 0 ] && echo "ALL GREEN" || echo "$fails group(s) FAILED"
exit $fails
