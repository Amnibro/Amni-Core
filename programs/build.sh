#!/bin/bash
# Build test programs for Amni-Core
# Requires: clang with x86_64 ELF target support

CLANG="${CLANG:-clang}"
OUTDIR="${OUTDIR:-../build}"

echo "Building hello.elf (static-PIE — required: efi_alloc uses AllocateAnyPages, loader relocates ET_DYN only)..."
$CLANG -target x86_64-unknown-linux-elf \
    -nostdlib -static-pie -fpie -ffreestanding \
    -fno-stack-protector -fno-unwind-tables -fno-asynchronous-unwind-tables \
    -fuse-ld=lld -e _start \
    -O2 -I. -o "$OUTDIR/hello.elf" \
    crt0_amni.c hello.c

if [ $? -eq 0 ]; then
    SIZE=$(stat -f%z "$OUTDIR/hello.elf" 2>/dev/null || stat -c%s "$OUTDIR/hello.elf" 2>/dev/null)
    echo "Built: $OUTDIR/hello.elf ($SIZE bytes)"
else
    echo "Build failed!"
    exit 1
fi

echo "Building exectest (ET_EXEC linked at 0x200000 -- paging-window native-loader probe)..."
$CLANG -target x86_64-unknown-linux-elf \
    -nostdlib -static -no-pie -ffreestanding \
    -fno-stack-protector -fno-unwind-tables -fno-asynchronous-unwind-tables \
    -fuse-ld=lld -e _start -Wl,-Ttext=0x200000 \
    -mstackrealign -O2 -I. -o "$OUTDIR/exectest" \
    exectest.c
if [ $? -eq 0 ]; then echo "Built: $OUTDIR/exectest"; else echo "exectest build failed!"; fi
echo "Building selfexe (ET_EXEC -- /proc/self/exe readlink+open+read self-image probe)..."
$CLANG -target x86_64-unknown-linux-elf \
    -nostdlib -static -no-pie -ffreestanding \
    -fno-stack-protector -fno-unwind-tables -fno-asynchronous-unwind-tables \
    -fuse-ld=lld -e _start -Wl,-Ttext=0x200000 \
    -mstackrealign -O2 -I. -o "$OUTDIR/selfexe" \
    selfexe.c
if [ $? -eq 0 ]; then echo "Built: $OUTDIR/selfexe"; else echo "selfexe build failed!"; fi
echo "Building mmaploop (ET_EXEC -- mmap/munmap 256MB x20 reclaim probe)..."
$CLANG -target x86_64-unknown-linux-elf \
    -nostdlib -static -no-pie -ffreestanding \
    -fno-stack-protector -fno-unwind-tables -fno-asynchronous-unwind-tables \
    -fuse-ld=lld -e _start -Wl,-Ttext=0x200000 \
    -mstackrealign -O2 -I. -o "$OUTDIR/mmaploop" \
    mmaploop.c
if [ $? -eq 0 ]; then echo "Built: $OUTDIR/mmaploop"; else echo "mmaploop build failed!"; fi
echo "Building forktest (ET_EXEC -- fork/vfork + wait4 multiprocess probe)..."
$CLANG -target x86_64-unknown-linux-elf \
    -nostdlib -static -no-pie -ffreestanding \
    -fno-stack-protector -fno-unwind-tables -fno-asynchronous-unwind-tables \
    -fuse-ld=lld -e _start -Wl,-Ttext=0x200000 \
    -mstackrealign -O2 -I. -o "$OUTDIR/forktest" \
    forktest.c
if [ $? -eq 0 ]; then echo "Built: $OUTDIR/forktest"; else echo "forktest build failed!"; fi
echo "Building forkcow (ET_EXEC -- real fork() COW-isolation probe)..."
$CLANG -target x86_64-unknown-linux-elf \
    -nostdlib -static -no-pie -ffreestanding \
    -fno-stack-protector -fno-unwind-tables -fno-asynchronous-unwind-tables \
    -fuse-ld=lld -e _start -Wl,-Ttext=0x200000 \
    -mstackrealign -O2 -I. -o "$OUTDIR/forkcow" \
    forkcow.c
if [ $? -eq 0 ]; then echo "Built: $OUTDIR/forkcow"; else echo "forkcow build failed!"; fi
echo "Building forkcow3 (ET_EXEC -- concurrent fork: parent+child interleave via sched_yield)..."
$CLANG -target x86_64-unknown-linux-elf \
    -nostdlib -static -no-pie -ffreestanding \
    -fno-stack-protector -fno-unwind-tables -fno-asynchronous-unwind-tables \
    -fuse-ld=lld -e _start -Wl,-Ttext=0x200000 \
    -mstackrealign -O2 -I. -o "$OUTDIR/forkcow3" \
    forkcow3.c
if [ $? -eq 0 ]; then echo "Built: $OUTDIR/forkcow3"; else echo "forkcow3 build failed!"; fi
echo "Building forkcow3b (ET_EXEC -- TWO concurrent children, both isolated + reaped)..."
$CLANG -target x86_64-unknown-linux-elf \
    -nostdlib -static -no-pie -ffreestanding \
    -fno-stack-protector -fno-unwind-tables -fno-asynchronous-unwind-tables \
    -fuse-ld=lld -e _start -Wl,-Ttext=0x200000 \
    -mstackrealign -O2 -I. -o "$OUTDIR/forkcow3b" \
    forkcow3b.c
if [ $? -eq 0 ]; then echo "Built: $OUTDIR/forkcow3b"; else echo "forkcow3b build failed!"; fi
echo "Building forkcow3exec (ET_EXEC -- concurrent fork+EXEC: child execs /exectest while parent runs)..."
$CLANG -target x86_64-unknown-linux-elf \
    -nostdlib -static -no-pie -ffreestanding \
    -fno-stack-protector -fno-unwind-tables -fno-asynchronous-unwind-tables \
    -fuse-ld=lld -e _start -Wl,-Ttext=0x200000 \
    -mstackrealign -O2 -I. -o "$OUTDIR/forkcow3exec" \
    forkcow3exec.c
if [ $? -eq 0 ]; then echo "Built: $OUTDIR/forkcow3exec"; else echo "forkcow3exec build failed!"; fi
echo "Building forkcow3fb (ET_EXEC -- two concurrent processes both draw to /dev/fb0)..."
$CLANG -target x86_64-unknown-linux-elf \
    -nostdlib -static -no-pie -ffreestanding \
    -fno-stack-protector -fno-unwind-tables -fno-asynchronous-unwind-tables \
    -fuse-ld=lld -e _start -Wl,-Ttext=0x200000 \
    -mstackrealign -O2 -I. -o "$OUTDIR/forkcow3fb" \
    forkcow3fb.c
if [ $? -eq 0 ]; then echo "Built: $OUTDIR/forkcow3fb"; else echo "forkcow3fb build failed!"; fi
echo "Building forkcow3win (ET_EXEC -- two processes each present a WM-managed window via the compositor present ioctl)..."
$CLANG -target x86_64-unknown-linux-elf \
    -nostdlib -static -no-pie -ffreestanding \
    -fno-stack-protector -fno-unwind-tables -fno-asynchronous-unwind-tables \
    -fuse-ld=lld -e _start -Wl,-Ttext=0x200000 \
    -mstackrealign -O2 -I. -o "$OUTDIR/forkcow3win" \
    forkcow3win.c
if [ $? -eq 0 ]; then echo "Built: $OUTDIR/forkcow3win"; else echo "forkcow3win build failed!"; fi
echo "Building wmclick (ET_EXEC -- WM input routing: a click is hit-tested + focuses + reports rel coords to the window)..."
$CLANG -target x86_64-unknown-linux-elf \
    -nostdlib -static -no-pie -ffreestanding \
    -fno-stack-protector -fno-unwind-tables -fno-asynchronous-unwind-tables \
    -fuse-ld=lld -e _start -Wl,-Ttext=0x200000 \
    -mstackrealign -O2 -I. -o "$OUTDIR/wmclick" \
    wmclick.c
if [ $? -eq 0 ]; then echo "Built: $OUTDIR/wmclick"; else echo "wmclick build failed!"; fi
echo "Building wmdrag (ET_EXEC -- WM z-order layering + raise + move/recomposite)..."
$CLANG -target x86_64-unknown-linux-elf \
    -nostdlib -static -no-pie -ffreestanding \
    -fno-stack-protector -fno-unwind-tables -fno-asynchronous-unwind-tables \
    -fuse-ld=lld -e _start -Wl,-Ttext=0x200000 \
    -mstackrealign -O2 -I. -o "$OUTDIR/wmdrag" \
    wmdrag.c
if [ $? -eq 0 ]; then echo "Built: $OUTDIR/wmdrag"; else echo "wmdrag build failed!"; fi
echo "Building dupwrite (ET_EXEC -- dup2 stdout->pipe redirect)..."
$CLANG -target x86_64-unknown-linux-elf \
    -nostdlib -static -no-pie -ffreestanding \
    -fno-stack-protector -fno-unwind-tables -fno-asynchronous-unwind-tables \
    -fuse-ld=lld -e _start -Wl,-Ttext=0x200000 \
    -mstackrealign -O2 -I. -o "$OUTDIR/dupwrite" \
    dupwrite.c
if [ $? -eq 0 ]; then echo "Built: $OUTDIR/dupwrite"; else echo "dupwrite build failed!"; fi
echo "Building wmrealdrag (ET_EXEC -- WM drag by a real evdev pointer sequence)..."
$CLANG -target x86_64-unknown-linux-elf \
    -nostdlib -static -no-pie -ffreestanding \
    -fno-stack-protector -fno-unwind-tables -fno-asynchronous-unwind-tables \
    -fuse-ld=lld -e _start -Wl,-Ttext=0x200000 \
    -mstackrealign -O2 -I. -o "$OUTDIR/wmrealdrag" \
    wmrealdrag.c
if [ $? -eq 0 ]; then echo "Built: $OUTDIR/wmrealdrag"; else echo "wmrealdrag build failed!"; fi
echo "Building wmtext (ET_EXEC -- text rendered into a WM window via kgo_text)..."
$CLANG -target x86_64-unknown-linux-elf \
    -nostdlib -static -no-pie -ffreestanding \
    -fno-stack-protector -fno-unwind-tables -fno-asynchronous-unwind-tables \
    -fuse-ld=lld -e _start -Wl,-Ttext=0x200000 \
    -mstackrealign -O2 -I. -o "$OUTDIR/wmtext" \
    wmtext.c
if [ $? -eq 0 ]; then echo "Built: $OUTDIR/wmtext"; else echo "wmtext build failed!"; fi
echo "Building clockwin (ET_EXEC -- live clock window: redraws wall-clock HH:MM:SS each frame via AMNI_WM_FILL+TEXT)..."
$CLANG -target x86_64-unknown-linux-elf \
    -nostdlib -static -no-pie -ffreestanding \
    -fno-stack-protector -fno-unwind-tables -fno-asynchronous-unwind-tables \
    -fuse-ld=lld -e _start -Wl,-Ttext=0x200000 \
    -mstackrealign -O2 -I. -o "$OUTDIR/clockwin" \
    clockwin.c
if [ $? -eq 0 ]; then echo "Built: $OUTDIR/clockwin"; else echo "clockwin build failed!"; fi
echo "Building wmclose (ET_EXEC -- WM window close: present 2 windows, close one, verify it's removed + the other stays)..."
$CLANG -target x86_64-unknown-linux-elf \
    -nostdlib -static -no-pie -ffreestanding \
    -fno-stack-protector -fno-unwind-tables -fno-asynchronous-unwind-tables \
    -fuse-ld=lld -e _start -Wl,-Ttext=0x200000 \
    -mstackrealign -O2 -I. -o "$OUTDIR/wmclose" \
    wmclose.c
if [ $? -eq 0 ]; then echo "Built: $OUTDIR/wmclose"; else echo "wmclose build failed!"; fi
echo "Building wmmin (ET_EXEC -- window minimize/restore: hide a window then show it again)..."
$CLANG -target x86_64-unknown-linux-elf -nostdlib -static -no-pie -ffreestanding -fno-stack-protector -fno-unwind-tables -fno-asynchronous-unwind-tables -fuse-ld=lld -e _start -Wl,-Ttext=0x200000 -mstackrealign -O2 -I. -o "$OUTDIR/wmmin" wmmin.c
if [ $? -eq 0 ]; then echo "Built: $OUTDIR/wmmin"; else echo "wmmin build failed!"; fi
echo "Building wmown (ET_EXEC -- per-process window ownership: child window auto-closes on child exit, parent window stays)..."
$CLANG -target x86_64-unknown-linux-elf \
    -nostdlib -static -no-pie -ffreestanding \
    -fno-stack-protector -fno-unwind-tables -fno-asynchronous-unwind-tables \
    -fuse-ld=lld -e _start -Wl,-Ttext=0x200000 \
    -mstackrealign -O2 -I. -o "$OUTDIR/wmown" \
    wmown.c
if [ $? -eq 0 ]; then echo "Built: $OUTDIR/wmown"; else echo "wmown build failed!"; fi
echo "Building wmterm (ET_EXEC -- scrolling multi-line text window: AMNI_WM_PUTS appends+auto-scrolls lines)..."
$CLANG -target x86_64-unknown-linux-elf \
    -nostdlib -static -no-pie -ffreestanding \
    -fno-stack-protector -fno-unwind-tables -fno-asynchronous-unwind-tables \
    -fuse-ld=lld -e _start -Wl,-Ttext=0x200000 \
    -mstackrealign -O2 -I. -o "$OUTDIR/wmterm" \
    wmterm.c
if [ $? -eq 0 ]; then echo "Built: $OUTDIR/wmterm"; else echo "wmterm build failed!"; fi
echo "Building wmpipe (ET_EXEC -- a program's piped output rendered into a console window via AMNI_WM_WRITE)..."
$CLANG -target x86_64-unknown-linux-elf \
    -nostdlib -static -no-pie -ffreestanding \
    -fno-stack-protector -fno-unwind-tables -fno-asynchronous-unwind-tables \
    -fuse-ld=lld -e _start -Wl,-Ttext=0x200000 \
    -mstackrealign -O2 -I. -o "$OUTDIR/wmpipe" \
    wmpipe.c
if [ $? -eq 0 ]; then echo "Built: $OUTDIR/wmpipe"; else echo "wmpipe build failed!"; fi
echo "Building wmlive (ET_EXEC -- live cross-process console: forked child streams lines into the parent's console window over time)..."
$CLANG -target x86_64-unknown-linux-elf \
    -nostdlib -static -no-pie -ffreestanding \
    -fno-stack-protector -fno-unwind-tables -fno-asynchronous-unwind-tables \
    -fuse-ld=lld -e _start -Wl,-Ttext=0x200000 \
    -mstackrealign -O2 -I. -o "$OUTDIR/wmlive" \
    wmlive.c
if [ $? -eq 0 ]; then echo "Built: $OUTDIR/wmlive"; else echo "wmlive build failed!"; fi
echo "Building wmwrap (ET_EXEC -- console line-wrap: a line longer than COLS wraps to the next row)..."
$CLANG -target x86_64-unknown-linux-elf \
    -nostdlib -static -no-pie -ffreestanding \
    -fno-stack-protector -fno-unwind-tables -fno-asynchronous-unwind-tables \
    -fuse-ld=lld -e _start -Wl,-Ttext=0x200000 \
    -mstackrealign -O2 -I. -o "$OUTDIR/wmwrap" \
    wmwrap.c
if [ $? -eq 0 ]; then echo "Built: $OUTDIR/wmwrap"; else echo "wmwrap build failed!"; fi
echo "Building wmresize (ET_EXEC -- WM window resize: grow a window so it covers a previously-outside point)..."
$CLANG -target x86_64-unknown-linux-elf \
    -nostdlib -static -no-pie -ffreestanding \
    -fno-stack-protector -fno-unwind-tables -fno-asynchronous-unwind-tables \
    -fuse-ld=lld -e _start -Wl,-Ttext=0x200000 \
    -mstackrealign -O2 -I. -o "$OUTDIR/wmresize" \
    wmresize.c
if [ $? -eq 0 ]; then echo "Built: $OUTDIR/wmresize"; else echo "wmresize build failed!"; fi
echo "Building wmtitle (ET_EXEC -- WM window title: a title string drawn in the title bar)..."
$CLANG -target x86_64-unknown-linux-elf \
    -nostdlib -static -no-pie -ffreestanding \
    -fno-stack-protector -fno-unwind-tables -fno-asynchronous-unwind-tables \
    -fuse-ld=lld -e _start -Wl,-Ttext=0x200000 \
    -mstackrealign -O2 -I. -o "$OUTDIR/wmtitle" \
    wmtitle.c
if [ $? -eq 0 ]; then echo "Built: $OUTDIR/wmtitle"; else echo "wmtitle build failed!"; fi
echo "Building wmyield (ET_EXEC -- cow2 cooperative MULTI-yield interleave proof: parent<->child ping-pong across 3 yields)..."
$CLANG -target x86_64-unknown-linux-elf \
    -nostdlib -static -no-pie -ffreestanding \
    -fno-stack-protector -fno-unwind-tables -fno-asynchronous-unwind-tables \
    -fuse-ld=lld -e _start -Wl,-Ttext=0x200000 \
    -mstackrealign -O2 -I. -o "$OUTDIR/wmyield" \
    wmyield.c
if [ $? -eq 0 ]; then echo "Built: $OUTDIR/wmyield"; else echo "wmyield build failed!"; fi
echo "Building wmstream (ET_EXEC -- LIVE streaming console: forked child streams 6 lines via a pipe across yields, parent renders each live)..."
$CLANG -target x86_64-unknown-linux-elf \
    -nostdlib -static -no-pie -ffreestanding \
    -fno-stack-protector -fno-unwind-tables -fno-asynchronous-unwind-tables \
    -fuse-ld=lld -e _start -Wl,-Ttext=0x200000 \
    -mstackrealign -O2 -I. -o "$OUTDIR/wmstream" \
    wmstream.c
if [ $? -eq 0 ]; then echo "Built: $OUTDIR/wmstream"; else echo "wmstream build failed!"; fi
echo "Building wmcc (ET_EXEC -- TWO concurrent cow2 programs streaming live into two windows simultaneously via the multi-yield fix)..."
$CLANG -target x86_64-unknown-linux-elf -nostdlib -static -no-pie -ffreestanding -fno-stack-protector -fno-unwind-tables -fno-asynchronous-unwind-tables -fuse-ld=lld -e _start -Wl,-Ttext=0x200000 -mstackrealign -O2 -I. -o "$OUTDIR/wmcc" wmcc.c
if [ $? -eq 0 ]; then echo "Built: $OUTDIR/wmcc"; else echo "wmcc build failed!"; fi
echo "Building wmcc2 (ET_EXEC -- TWO concurrent cow2 children BOTH reaped cleanly via the multi-zombie reaper)..."
$CLANG -target x86_64-unknown-linux-elf -nostdlib -static -no-pie -ffreestanding -fno-stack-protector -fno-unwind-tables -fno-asynchronous-unwind-tables -fuse-ld=lld -e _start -Wl,-Ttext=0x200000 -mstackrealign -O2 -I. -o "$OUTDIR/wmcc2" wmcc2.c
if [ $? -eq 0 ]; then echo "Built: $OUTDIR/wmcc2"; else echo "wmcc2 build failed!"; fi
echo "Building wmcc3 (ET_EXEC -- THREE concurrent cow2 children all isolated + all reaped, proving cow2 scales past 2)..."
$CLANG -target x86_64-unknown-linux-elf -nostdlib -static -no-pie -ffreestanding -fno-stack-protector -fno-unwind-tables -fno-asynchronous-unwind-tables -fuse-ld=lld -e _start -Wl,-Ttext=0x200000 -mstackrealign -O2 -I. -o "$OUTDIR/wmcc3" wmcc3.c
if [ $? -eq 0 ]; then echo "Built: $OUTDIR/wmcc3"; else echo "wmcc3 build failed!"; fi
echo "Building wmcc5 (ET_EXEC -- FIVE concurrent cow2 children via the dynamic page-table pool, all isolated + all reaped, proving past the old static cap of 4)..."
$CLANG -target x86_64-unknown-linux-elf -nostdlib -static -no-pie -ffreestanding -fno-stack-protector -fno-unwind-tables -fno-asynchronous-unwind-tables -fuse-ld=lld -e _start -Wl,-Ttext=0x200000 -mstackrealign -O2 -I. -o "$OUTDIR/wmcc5" wmcc5.c
if [ $? -eq 0 ]; then echo "Built: $OUTDIR/wmcc5"; else echo "wmcc5 build failed!"; fi
echo "Building appwin (ET_EXEC -- a launchable 'app': presents a green window titled App, moves it, yields)..."
$CLANG -target x86_64-unknown-linux-elf -nostdlib -static -no-pie -ffreestanding -fno-stack-protector -fno-unwind-tables -fno-asynchronous-unwind-tables -fuse-ld=lld -e _start -Wl,-Ttext=0x200000 -mstackrealign -O2 -I. -o "$OUTDIR/appwin" appwin.c
if [ $? -eq 0 ]; then echo "Built: $OUTDIR/appwin"; else echo "appwin build failed!"; fi
echo "Building launcher (ET_EXEC -- a start-menu/app-launcher: a button window; a click fork+execs /appwin whose window appears)..."
$CLANG -target x86_64-unknown-linux-elf -nostdlib -static -no-pie -ffreestanding -fno-stack-protector -fno-unwind-tables -fno-asynchronous-unwind-tables -fuse-ld=lld -e _start -Wl,-Ttext=0x200000 -mstackrealign -O2 -I. -o "$OUTDIR/launcher" launcher.c
if [ $? -eq 0 ]; then echo "Built: $OUTDIR/launcher"; else echo "launcher build failed!"; fi
echo "Building menuapp (ET_EXEC -- a launchable app selecting color+position from argv[1] (1=red 2=green 3=blue), stays open)..."
$CLANG -target x86_64-unknown-linux-elf -nostdlib -static -no-pie -ffreestanding -fno-stack-protector -fno-unwind-tables -fno-asynchronous-unwind-tables -fuse-ld=lld -e _start -Wl,-Ttext=0x200000 -mstackrealign -O2 -I. -o "$OUTDIR/menuapp" menuapp.c
if [ $? -eq 0 ]; then echo "Built: $OUTDIR/menuapp"; else echo "menuapp build failed!"; fi
echo "Building desktop (ET_EXEC -- a start menu: 3 buttons, each click fork+execs /menuapp into its own window; 3 apps coexist)..."
$CLANG -target x86_64-unknown-linux-elf -nostdlib -static -no-pie -ffreestanding -fno-stack-protector -fno-unwind-tables -fno-asynchronous-unwind-tables -fuse-ld=lld -e _start -Wl,-Ttext=0x200000 -mstackrealign -O2 -I. -o "$OUTDIR/desktop" desktop.c
if [ $? -eq 0 ]; then echo "Built: $OUTDIR/desktop"; else echo "desktop build failed!"; fi
echo "Building deskfocus (ET_EXEC -- launch 2 overlapping apps, click the back one -> it raises to front (z-order focus))..."
$CLANG -target x86_64-unknown-linux-elf -nostdlib -static -no-pie -ffreestanding -fno-stack-protector -fno-unwind-tables -fno-asynchronous-unwind-tables -fuse-ld=lld -e _start -Wl,-Ttext=0x200000 -mstackrealign -O2 -I. -o "$OUTDIR/deskfocus" deskfocus.c
if [ $? -eq 0 ]; then echo "Built: $OUTDIR/deskfocus"; else echo "deskfocus build failed!"; fi
echo "Building deskdrag (ET_EXEC -- launch an app, drag its title bar via injected evdev -> the window moves old->new)..."
$CLANG -target x86_64-unknown-linux-elf -nostdlib -static -no-pie -ffreestanding -fno-stack-protector -fno-unwind-tables -fno-asynchronous-unwind-tables -fuse-ld=lld -e _start -Wl,-Ttext=0x200000 -mstackrealign -O2 -I. -o "$OUTDIR/deskdrag" deskdrag.c
if [ $? -eq 0 ]; then echo "Built: $OUTDIR/deskdrag"; else echo "deskdrag build failed!"; fi
echo "Building wmls (ET_EXEC -- busybox 'ls --color=always /' fork+exec'd, its real directory listing rendered in a console window)..."
$CLANG -target x86_64-unknown-linux-elf -nostdlib -static -no-pie -ffreestanding -fno-stack-protector -fno-unwind-tables -fno-asynchronous-unwind-tables -fuse-ld=lld -e _start -Wl,-Ttext=0x200000 -mstackrealign -O2 -I. -o "$OUTDIR/wmls" wmls.c
if [ $? -eq 0 ]; then echo "Built: $OUTDIR/wmls"; else echo "wmls build failed!"; fi
echo "Building wmsh (ET_EXEC -- the REAL busybox sh: feed a script via stdin pipe, render its output in a console window)..."
$CLANG -target x86_64-unknown-linux-elf -nostdlib -static -no-pie -ffreestanding -fno-stack-protector -fno-unwind-tables -fno-asynchronous-unwind-tables -fuse-ld=lld -e _start -Wl,-Ttext=0x200000 -mstackrealign -O2 -I. -o "$OUTDIR/wmsh" wmsh.c
if [ $? -eq 0 ]; then echo "Built: $OUTDIR/wmsh"; else echo "wmsh build failed!"; fi
echo "Building termsession (ET_EXEC -- a terminal SESSION: 3 busybox sh commands run sequentially, each prompt+output rendered into one scrolling console)..."
$CLANG -target x86_64-unknown-linux-elf -nostdlib -static -no-pie -ffreestanding -fno-stack-protector -fno-unwind-tables -fno-asynchronous-unwind-tables -fuse-ld=lld -e _start -Wl,-Ttext=0x200000 -mstackrealign -O2 -I. -o "$OUTDIR/termsession" termsession.c
if [ $? -eq 0 ]; then echo "Built: $OUTDIR/termsession"; else echo "termsession build failed!"; fi
echo "Building wmrepl (ET_EXEC -- a LIVE-KEYSTROKE shell: types a command via injected key events read from /dev/input, echoes it, runs it via sh, renders output)..."
$CLANG -target x86_64-unknown-linux-elf -nostdlib -static -no-pie -ffreestanding -fno-stack-protector -fno-unwind-tables -fno-asynchronous-unwind-tables -fuse-ld=lld -e _start -Wl,-Ttext=0x200000 -mstackrealign -O2 -I. -o "$OUTDIR/wmrepl" wmrepl.c
if [ $? -eq 0 ]; then echo "Built: $OUTDIR/wmrepl"; else echo "wmrepl build failed!"; fi
echo "Building wmrepl2 (ET_EXEC -- a MULTI-LINE live REPL: type+run 3 commands in one session, building a scrolling transcript)..."
$CLANG -target x86_64-unknown-linux-elf -nostdlib -static -no-pie -ffreestanding -fno-stack-protector -fno-unwind-tables -fno-asynchronous-unwind-tables -fuse-ld=lld -e _start -Wl,-Ttext=0x200000 -mstackrealign -O2 -I. -o "$OUTDIR/wmrepl2" wmrepl2.c
if [ $? -eq 0 ]; then echo "Built: $OUTDIR/wmrepl2"; else echo "wmrepl2 build failed!"; fi
echo "Building wmkey (ET_EXEC -- reads REAL PS/2 keyboard scancodes from /dev/input (kernel polls port 0x60), renders + counts physical keypresses)..."
$CLANG -target x86_64-unknown-linux-elf -nostdlib -static -no-pie -ffreestanding -fno-stack-protector -fno-unwind-tables -fno-asynchronous-unwind-tables -fuse-ld=lld -e _start -Wl,-Ttext=0x200000 -mstackrealign -O2 -I. -o "$OUTDIR/wmkey" wmkey.c
if [ $? -eq 0 ]; then echo "Built: $OUTDIR/wmkey"; else echo "wmkey build failed!"; fi
echo "Building wmkbsh (ET_EXEC -- a REAL-KEYBOARD terminal: maps set-1 scancodes to ASCII, physical typing runs the command via sh)..."
$CLANG -target x86_64-unknown-linux-elf -nostdlib -static -no-pie -ffreestanding -fno-stack-protector -fno-unwind-tables -fno-asynchronous-unwind-tables -fuse-ld=lld -e _start -Wl,-Ttext=0x200000 -mstackrealign -O2 -I. -o "$OUTDIR/wmkbsh" wmkbsh.c
if [ $? -eq 0 ]; then echo "Built: $OUTDIR/wmkbsh"; else echo "wmkbsh build failed!"; fi
echo "Building wmcat (ET_EXEC -- busybox 'cat /hello.txt' fork+exec'd, a REAL file's contents rendered in a console window)..."
$CLANG -target x86_64-unknown-linux-elf -nostdlib -static -no-pie -ffreestanding -fno-stack-protector -fno-unwind-tables -fno-asynchronous-unwind-tables -fuse-ld=lld -e _start -Wl,-Ttext=0x200000 -mstackrealign -O2 -I. -o "$OUTDIR/wmcat" wmcat.c
if [ $? -eq 0 ]; then echo "Built: $OUTDIR/wmcat"; else echo "wmcat build failed!"; fi
echo "Building cowfault (ET_EXEC -- triggers the gated kernel #PF-driven COW-page probe and reports the result)..."
$CLANG -target x86_64-unknown-linux-elf -nostdlib -static -no-pie -ffreestanding -fno-stack-protector -fno-unwind-tables -fno-asynchronous-unwind-tables -fuse-ld=lld -e _start -Wl,-Ttext=0x200000 -mstackrealign -O2 -I. -o "$OUTDIR/cowfault" cowfault.c
if [ $? -eq 0 ]; then echo "Built: $OUTDIR/cowfault"; else echo "cowfault build failed!"; fi
echo "Building cowfaultn (ET_EXEC -- triggers the gated multi-page #PF-COW probe w/ a frame allocator (3 pages each get a private copy))..."
$CLANG -target x86_64-unknown-linux-elf -nostdlib -static -no-pie -ffreestanding -fno-stack-protector -fno-unwind-tables -fno-asynchronous-unwind-tables -fuse-ld=lld -e _start -Wl,-Ttext=0x200000 -mstackrealign -O2 -I. -o "$OUTDIR/cowfaultn" cowfaultn.c
if [ $? -eq 0 ]; then echo "Built: $OUTDIR/cowfaultn"; else echo "cowfaultn build failed!"; fi
echo "Building nodecow (ET_EXEC -- triggers the gated node-fork probe: a contiguous 4-page parent region mapped RO; child writes 2 -> private copies, reads 2 -> shared = lazy/selective COW)..."
$CLANG -target x86_64-unknown-linux-elf -nostdlib -static -no-pie -ffreestanding -fno-stack-protector -fno-unwind-tables -fno-asynchronous-unwind-tables -fuse-ld=lld -e _start -Wl,-Ttext=0x200000 -mstackrealign -O2 -I. -o "$OUTDIR/nodecow" nodecow.c
if [ $? -eq 0 ]; then echo "Built: $OUTDIR/nodecow"; else echo "nodecow build failed!"; fi
echo "Building noderegions (ET_EXEC -- the node-fork region-list probe: large shareable RO code + RO->COW heap + preserved PROT_NONE guard, only heap writes copy)..."
$CLANG -target x86_64-unknown-linux-elf -nostdlib -static -no-pie -ffreestanding -fno-stack-protector -fno-unwind-tables -fno-asynchronous-unwind-tables -fuse-ld=lld -e _start -Wl,-Ttext=0x200000 -mstackrealign -O2 -I. -o "$OUTDIR/noderegions" noderegions.c
if [ $? -eq 0 ]; then echo "Built: $OUTDIR/noderegions"; else echo "noderegions build failed!"; fi
echo "Building noderealmap (ET_EXEC -- reports the kernel's snapshot of node's REAL loaded layout: image extent + heap mmap extent + stack vbase)..."
$CLANG -target x86_64-unknown-linux-elf -nostdlib -static -no-pie -ffreestanding -fno-stack-protector -fno-unwind-tables -fno-asynchronous-unwind-tables -fuse-ld=lld -e _start -Wl,-Ttext=0x200000 -mstackrealign -O2 -I. -o "$OUTDIR/noderealmap" noderealmap.c
if [ $? -eq 0 ]; then echo "Built: $OUTDIR/noderealmap"; else echo "noderealmap build failed!"; fi
echo "Building noderealcow (ET_EXEC -- the keystone: build a child page-table set from node's REAL sourced extents [image RO-shared + heap RO->COW] + run it under the #PF-COW handler)..."
$CLANG -target x86_64-unknown-linux-elf -nostdlib -static -no-pie -ffreestanding -fno-stack-protector -fno-unwind-tables -fno-asynchronous-unwind-tables -fuse-ld=lld -e _start -Wl,-Ttext=0x200000 -mstackrealign -O2 -I. -o "$OUTDIR/noderealcow" noderealcow.c
if [ $? -eq 0 ]; then echo "Built: $OUTDIR/noderealcow"; else echo "noderealcow build failed!"; fi
echo "Building livecow (ET_EXEC -- #PF-COW driven by a real loop through the LIVE guest IDT [only vec14 patched in-place], guest stays alive)..."
$CLANG -target x86_64-unknown-linux-elf -nostdlib -static -no-pie -ffreestanding -fno-stack-protector -fno-unwind-tables -fno-asynchronous-unwind-tables -fuse-ld=lld -e _start -Wl,-Ttext=0x200000 -mstackrealign -O2 -I. -o "$OUTDIR/livecow" livecow.c
if [ $? -eq 0 ]; then echo "Built: $OUTDIR/livecow"; else echo "livecow build failed!"; fi
echo "Building livecow2 (ET_EXEC -- the final surgery: walk the LIVE CR3, split a 2MiB huge page, mark a 4KiB page RO, write it -> #PF-COW on the LIVE CR3 in-place)..."
$CLANG -target x86_64-unknown-linux-elf -nostdlib -static -no-pie -ffreestanding -fno-stack-protector -fno-unwind-tables -fno-asynchronous-unwind-tables -fuse-ld=lld -e _start -Wl,-Ttext=0x200000 -mstackrealign -O2 -I. -o "$OUTDIR/livecow2" livecow2.c
if [ $? -eq 0 ]; then echo "Built: $OUTDIR/livecow2"; else echo "livecow2 build failed!"; fi
echo "Building forkcowlazy (ET_EXEC -- two-CR3 parent/child COW isolation: child writes a shared RO page -> private copy, parent's page UNCHANGED)..."
$CLANG -target x86_64-unknown-linux-elf -nostdlib -static -no-pie -ffreestanding -fno-stack-protector -fno-unwind-tables -fno-asynchronous-unwind-tables -fuse-ld=lld -e _start -Wl,-Ttext=0x200000 -mstackrealign -O2 -I. -o "$OUTDIR/forkcowlazy" forkcowlazy.c
if [ $? -eq 0 ]; then echo "Built: $OUTDIR/forkcowlazy"; else echo "forkcowlazy build failed!"; fi
echo "Building forkcowlazyn (ET_EXEC -- multi-page SELECTIVE fork COW isolation: child writes 2 of 4 shared pages -> private copies, reads 2 -> shared, parent's 4 pages ALL unchanged)..."
$CLANG -target x86_64-unknown-linux-elf -nostdlib -static -no-pie -ffreestanding -fno-stack-protector -fno-unwind-tables -fno-asynchronous-unwind-tables -fuse-ld=lld -e _start -Wl,-Ttext=0x200000 -mstackrealign -O2 -I. -o "$OUTDIR/forkcowlazyn" forkcowlazyn.c
if [ $? -eq 0 ]; then echo "Built: $OUTDIR/forkcowlazyn"; else echo "forkcowlazyn build failed!"; fi
echo "Building noderealfork (ET_EXEC -- CAPSTONE: selective fork isolation over node's REAL image [share 3pg, 0 copies] + heap [COW 2pg], parent image+heap unchanged)..."
$CLANG -target x86_64-unknown-linux-elf -nostdlib -static -no-pie -ffreestanding -fno-stack-protector -fno-unwind-tables -fno-asynchronous-unwind-tables -fuse-ld=lld -e _start -Wl,-Ttext=0x200000 -mstackrealign -O2 -I. -o "$OUTDIR/noderealfork" noderealfork.c
if [ $? -eq 0 ]; then echo "Built: $OUTDIR/noderealfork"; else echo "noderealfork build failed!"; fi
echo "Building forkcow4k (ET_EXEC -- 4KiB-granular fork COW isolation: split 2MiB->4KiB, mark one 4KiB page RO, child writes it -> 4KiB private copy, parent's 4KiB page unchanged)..."
$CLANG -target x86_64-unknown-linux-elf -nostdlib -static -no-pie -ffreestanding -fno-stack-protector -fno-unwind-tables -fno-asynchronous-unwind-tables -fuse-ld=lld -e _start -Wl,-Ttext=0x200000 -mstackrealign -O2 -I. -o "$OUTDIR/forkcow4k" forkcow4k.c
if [ $? -eq 0 ]; then echo "Built: $OUTDIR/forkcow4k"; else echo "forkcow4k build failed!"; fi
echo "Building fkcov (ET_EXEC -- the cowgate prereq: read-only walk a cow2-identical child CR3, confirm it maps the #PF handler + COW BSS [g_pf_pool/g_split_pt] present+RW)..."
$CLANG -target x86_64-unknown-linux-elf -nostdlib -static -no-pie -ffreestanding -fno-stack-protector -fno-unwind-tables -fno-asynchronous-unwind-tables -fuse-ld=lld -e _start -Wl,-Ttext=0x200000 -mstackrealign -O2 -I. -o "$OUTDIR/fkcov" fkcov.c
if [ $? -eq 0 ]; then echo "Built: $OUTDIR/fkcov"; else echo "fkcov build failed!"; fi
echo "Building wmdock (ET_EXEC -- a bottom TASKBAR/DOCK showing all open windows: present 3 titled windows -> dock strip with a cell per window, focused highlighted)..."
$CLANG -target x86_64-unknown-linux-elf -nostdlib -static -no-pie -ffreestanding -fno-stack-protector -fno-unwind-tables -fno-asynchronous-unwind-tables -fuse-ld=lld -e _start -Wl,-Ttext=0x200000 -mstackrealign -O2 -I. -o "$OUTDIR/wmdock" wmdock.c
if [ $? -eq 0 ]; then echo "Built: $OUTDIR/wmdock"; else echo "wmdock build failed!"; fi
echo "Building dockclick (ET_EXEC -- the dock is INTERACTIVE: click a dock cell -> that window raises+focuses; present A+B overlapping, click A's dock cell -> A comes to front)..."
$CLANG -target x86_64-unknown-linux-elf -nostdlib -static -no-pie -ffreestanding -fno-stack-protector -fno-unwind-tables -fno-asynchronous-unwind-tables -fuse-ld=lld -e _start -Wl,-Ttext=0x200000 -mstackrealign -O2 -I. -o "$OUTDIR/dockclick" dockclick.c
if [ $? -eq 0 ]; then echo "Built: $OUTDIR/dockclick"; else echo "dockclick build failed!"; fi
echo "Building docktray (ET_EXEC -- a LIVE clock HH:MM:SS in the dock tray (right edge), read from the RTC + redrawn each compositor frame)..."
$CLANG -target x86_64-unknown-linux-elf -nostdlib -static -no-pie -ffreestanding -fno-stack-protector -fno-unwind-tables -fno-asynchronous-unwind-tables -fuse-ld=lld -e _start -Wl,-Ttext=0x200000 -mstackrealign -O2 -I. -o "$OUTDIR/docktray" docktray.c
if [ $? -eq 0 ]; then echo "Built: $OUTDIR/docktray"; else echo "docktray build failed!"; fi
echo "Building dockmax (ET_EXEC -- WINDOW MAXIMIZE/RESTORE: a window fills the desktop above the dock then restores its prior geometry)..."
$CLANG -target x86_64-unknown-linux-elf -nostdlib -static -no-pie -ffreestanding -fno-stack-protector -fno-unwind-tables -fno-asynchronous-unwind-tables -fuse-ld=lld -e _start -Wl,-Ttext=0x200000 -mstackrealign -O2 -I. -o "$OUTDIR/dockmax" dockmax.c
if [ $? -eq 0 ]; then echo "Built: $OUTDIR/dockmax"; else echo "dockmax build failed!"; fi
echo "Building wmbtn (ET_EXEC -- TITLE-BAR BUTTONS: mouse-driven min/max/close chrome on each window's title bar)..."
$CLANG -target x86_64-unknown-linux-elf -nostdlib -static -no-pie -ffreestanding -fno-stack-protector -fno-unwind-tables -fno-asynchronous-unwind-tables -fuse-ld=lld -e _start -Wl,-Ttext=0x200000 -mstackrealign -O2 -I. -o "$OUTDIR/wmbtn" wmbtn.c
if [ $? -eq 0 ]; then echo "Built: $OUTDIR/wmbtn"; else echo "wmbtn build failed!"; fi
echo "Building wmsnap (ET_EXEC -- WINDOW SNAP: snap a window to the left/right half of the desktop above the dock + restore)..."
$CLANG -target x86_64-unknown-linux-elf -nostdlib -static -no-pie -ffreestanding -fno-stack-protector -fno-unwind-tables -fno-asynchronous-unwind-tables -fuse-ld=lld -e _start -Wl,-Ttext=0x200000 -mstackrealign -O2 -I. -o "$OUTDIR/wmsnap" wmsnap.c
if [ $? -eq 0 ]; then echo "Built: $OUTDIR/wmsnap"; else echo "wmsnap build failed!"; fi
echo "Building wmdragsnap (ET_EXEC -- DRAG-TO-EDGE AUTO-SNAP: drag a window's title bar to the screen edge -> auto-snaps to that half)..."
$CLANG -target x86_64-unknown-linux-elf -nostdlib -static -no-pie -ffreestanding -fno-stack-protector -fno-unwind-tables -fno-asynchronous-unwind-tables -fuse-ld=lld -e _start -Wl,-Ttext=0x200000 -mstackrealign -O2 -I. -o "$OUTDIR/wmdragsnap" wmdragsnap.c
if [ $? -eq 0 ]; then echo "Built: $OUTDIR/wmdragsnap"; else echo "wmdragsnap build failed!"; fi
echo "Building wmtiled (ET_EXEC -- CONCURRENT MULTI-PROGRAM TILED DESKTOP: 3 cow2 children stream DISTINCT live output into 3 tiled windows)..."
$CLANG -target x86_64-unknown-linux-elf -nostdlib -static -no-pie -ffreestanding -fno-stack-protector -fno-unwind-tables -fno-asynchronous-unwind-tables -fuse-ld=lld -e _start -Wl,-Ttext=0x200000 -mstackrealign -O2 -I. -o "$OUTDIR/wmtiled" wmtiled.c
if [ $? -eq 0 ]; then echo "Built: $OUTDIR/wmtiled"; else echo "wmtiled build failed!"; fi
echo "Building wmkbd (ET_EXEC -- KEYBOARD WINDOW CHORDS: Super+arrows snap/max + Alt+Tab cycle focus on the focused window)..."
$CLANG -target x86_64-unknown-linux-elf -nostdlib -static -no-pie -ffreestanding -fno-stack-protector -fno-unwind-tables -fno-asynchronous-unwind-tables -fuse-ld=lld -e _start -Wl,-Ttext=0x200000 -mstackrealign -O2 -I. -o "$OUTDIR/wmkbd" wmkbd.c
if [ $? -eq 0 ]; then echo "Built: $OUTDIR/wmkbd"; else echo "wmkbd build failed!"; fi
echo "Building wmbig (ET_EXEC -- BIGGER WINDOW SURFACE: a 300x200 client viewport renders real content past the old 160x120 cap)..."
$CLANG -target x86_64-unknown-linux-elf -nostdlib -static -no-pie -ffreestanding -fno-stack-protector -fno-unwind-tables -fno-asynchronous-unwind-tables -fuse-ld=lld -e _start -Wl,-Ttext=0x200000 -mstackrealign -O2 -I. -o "$OUTDIR/wmbig" wmbig.c
if [ $? -eq 0 ]; then echo "Built: $OUTDIR/wmbig"; else echo "wmbig build failed!"; fi
echo "Building guirender (ET_EXEC -- SOFTWARE 2D RENDER: gradient + alpha-composite + shapes into a window = the render layer a GUI needs)..."
$CLANG -target x86_64-unknown-linux-elf -nostdlib -static -no-pie -ffreestanding -fno-stack-protector -fno-unwind-tables -fno-asynchronous-unwind-tables -fuse-ld=lld -e _start -Wl,-Ttext=0x200000 -mstackrealign -O2 -I. -o "$OUTDIR/guirender" guirender.c
if [ $? -eq 0 ]; then echo "Built: $OUTDIR/guirender"; else echo "guirender build failed!"; fi
echo "Building guiproto (ET_EXEC -- DISPLAY PROTOCOL: client process serializes draw commands over AF_UNIX, server process deserializes + presents via WM = the X11/Wayland connection model)..."
$CLANG -target x86_64-unknown-linux-elf -nostdlib -static -no-pie -ffreestanding -fno-stack-protector -fno-unwind-tables -fno-asynchronous-unwind-tables -fuse-ld=lld -e _start -Wl,-Ttext=0x200000 -mstackrealign -O2 -I. -o "$OUTDIR/guiproto" guiproto.c
if [ $? -eq 0 ]; then echo "Built: $OUTDIR/guiproto"; else echo "guiproto build failed!"; fi
if [ -f glibclink/Scrt1.o ]; then
echo "Building glibcgui (glibc-DYNAMIC GUI: a binary linked against REAL glibc renders a window via the WM)..."
MSYS2_ARG_CONV_EXCL='*' MSYS_NO_PATHCONV=1 $CLANG -target x86_64-unknown-linux-gnu -fuse-ld=lld -fPIE -O2 -nostdlib glibclink/Scrt1.o glibclink/crti.o glibcgui.c glibclink/crtn.o glibclink/libc.so.6 glibclink/libc_nonshared.a "-Wl,--dynamic-linker,/lib64/ld-linux-x86-64.so.2" -Wl,-pie -o "$OUTDIR/glibcgui"
if [ $? -eq 0 ]; then echo "Built: $OUTDIR/glibcgui"; else echo "glibcgui build failed!"; fi
echo "Building glibcchat (glibc-DYNAMIC: renders a Claude-Desktop-shaped chat UI -- header/logo/bubbles/input-bar -- software-rendered)..."
MSYS2_ARG_CONV_EXCL='*' MSYS_NO_PATHCONV=1 $CLANG -target x86_64-unknown-linux-gnu -fuse-ld=lld -fPIE -O2 -nostdlib glibclink/Scrt1.o glibclink/crti.o glibcchat.c glibclink/crtn.o glibclink/libc.so.6 glibclink/libc_nonshared.a "-Wl,--dynamic-linker,/lib64/ld-linux-x86-64.so.2" -Wl,-pie -o "$OUTDIR/glibcchat"
if [ $? -eq 0 ]; then echo "Built: $OUTDIR/glibcchat"; else echo "glibcchat build failed!"; fi
XL=rootfs/lib/x86_64-linux-gnu
echo "Building xcbprobe (glibc-DYNAMIC: links REAL libxcb -- loads+runs libxcb's connection machinery via ld-linux)..."
MSYS2_ARG_CONV_EXCL='*' MSYS_NO_PATHCONV=1 $CLANG -target x86_64-unknown-linux-gnu -fuse-ld=lld -fPIE -O2 -nostdlib glibclink/Scrt1.o glibclink/crti.o xcbprobe.c glibclink/crtn.o $XL/libxcb.so.1 $XL/libXau.so.6 $XL/libXdmcp.so.6 glibclink/libc.so.6 glibclink/libc_nonshared.a "-Wl,--dynamic-linker,/lib64/ld-linux-x86-64.so.2" -Wl,-pie -Wl,--allow-shlib-undefined -o "$OUTDIR/xcbprobe"
if [ $? -eq 0 ]; then echo "Built: $OUTDIR/xcbprobe"; else echo "xcbprobe build failed!"; fi
echo "Building xcbraw (glibc-DYNAMIC: pthread server + raw 8/116 setup read -- red-zone syscall-ABI regression, no libxcb)..."
MSYS2_ARG_CONV_EXCL='*' MSYS_NO_PATHCONV=1 $CLANG -target x86_64-unknown-linux-gnu -fuse-ld=lld -fPIE -O2 -nostdlib glibclink/Scrt1.o glibclink/crti.o xcbraw.c glibclink/crtn.o glibclink/libc.so.6 glibclink/libc_nonshared.a "-Wl,--dynamic-linker,/lib64/ld-linux-x86-64.so.2" -Wl,-pie -o "$OUTDIR/xcbraw"
if [ $? -eq 0 ]; then echo "Built: $OUTDIR/xcbraw"; else echo "xcbraw build failed!"; fi
echo "Building xcbhand (glibc-DYNAMIC: real libxcb client + a pthread X11 server -> real X11 connection handshake)..."
MSYS2_ARG_CONV_EXCL='*' MSYS_NO_PATHCONV=1 $CLANG -target x86_64-unknown-linux-gnu -fuse-ld=lld -fPIE -O2 -nostdlib glibclink/Scrt1.o glibclink/crti.o xcbhand.c glibclink/crtn.o $XL/libxcb.so.1 $XL/libXau.so.6 $XL/libXdmcp.so.6 glibclink/libc.so.6 glibclink/libc_nonshared.a "-Wl,--dynamic-linker,/lib64/ld-linux-x86-64.so.2" -Wl,-pie -Wl,--allow-shlib-undefined -o "$OUTDIR/xcbhand"
if [ $? -eq 0 ]; then echo "Built: $OUTDIR/xcbhand"; else echo "xcbhand build failed!"; fi
echo "Building xcbwin (glibc-DYNAMIC: real libxcb client paints a filled window onto our framebuffer via a pthread X11 server + WM ioctls)..."
MSYS2_ARG_CONV_EXCL='*' MSYS_NO_PATHCONV=1 $CLANG -target x86_64-unknown-linux-gnu -fuse-ld=lld -fPIE -O2 -nostdlib glibclink/Scrt1.o glibclink/crti.o xcbwin.c glibclink/crtn.o $XL/libxcb.so.1 $XL/libXau.so.6 $XL/libXdmcp.so.6 glibclink/libc.so.6 glibclink/libc_nonshared.a "-Wl,--dynamic-linker,/lib64/ld-linux-x86-64.so.2" -Wl,-pie -Wl,--allow-shlib-undefined -o "$OUTDIR/xcbwin"
if [ $? -eq 0 ]; then echo "Built: $OUTDIR/xcbwin"; else echo "xcbwin build failed!"; fi
echo "Building xcbwreal (glibc-DYNAMIC: REAL libxcb client -- NO embedded server -- connects to the kernel X server and renders a real window)..."
MSYS2_ARG_CONV_EXCL='*' MSYS_NO_PATHCONV=1 $CLANG -target x86_64-unknown-linux-gnu -fuse-ld=lld -fPIE -O2 -nostdlib glibclink/Scrt1.o glibclink/crti.o xcbwreal.c glibclink/crtn.o $XL/libxcb.so.1 $XL/libXau.so.6 $XL/libXdmcp.so.6 glibclink/libc.so.6 glibclink/libc_nonshared.a "-Wl,--dynamic-linker,/lib64/ld-linux-x86-64.so.2" -Wl,-pie -Wl,--allow-shlib-undefined -o "$OUTDIR/xcbwreal"
if [ $? -eq 0 ]; then echo "Built: $OUTDIR/xcbwreal"; else echo "xcbwreal build failed!"; fi
echo "Building xkbmap (glibc-DYNAMIC: REAL libxcb -- xcb_query_keymap reply-request, verifies unhandled reply-ops no longer hang)..."
MSYS2_ARG_CONV_EXCL='*' MSYS_NO_PATHCONV=1 $CLANG -target x86_64-unknown-linux-gnu -fuse-ld=lld -fPIE -O2 -nostdlib glibclink/Scrt1.o glibclink/crti.o xkbmap.c glibclink/crtn.o $XL/libxcb.so.1 $XL/libXau.so.6 $XL/libXdmcp.so.6 glibclink/libc.so.6 glibclink/libc_nonshared.a "-Wl,--dynamic-linker,/lib64/ld-linux-x86-64.so.2" -Wl,-pie -Wl,--allow-shlib-undefined -o "$OUTDIR/xkbmap"
if [ $? -eq 0 ]; then echo "Built: $OUTDIR/xkbmap"; else echo "xkbmap build failed!"; fi
echo "Building sdlwin (glibc-DYNAMIC: REAL libSDL2 -- hello-window via SDL2 x11 video driver; run scripts/stage_sdl2.sh to stage its dep closure)..."
MSYS2_ARG_CONV_EXCL='*' MSYS_NO_PATHCONV=1 $CLANG -target x86_64-unknown-linux-gnu -fuse-ld=lld -fPIE -O2 -nostdlib glibclink/Scrt1.o glibclink/crti.o sdlwin.c glibclink/crtn.o $XL/libSDL2-2.0.so.0 glibclink/libc.so.6 glibclink/libc_nonshared.a "-Wl,--dynamic-linker,/lib64/ld-linux-x86-64.so.2" -Wl,-pie -Wl,--allow-shlib-undefined -o "$OUTDIR/sdlwin"
if [ $? -eq 0 ]; then echo "Built: $OUTDIR/sdlwin"; else echo "sdlwin build failed!"; fi
echo "Building sdlev (glibc-DYNAMIC: REAL libSDL2 -- SDL_PollEvent input loop; proves X keypress -> SDL_KEYDOWN, i.e. SDL2 games are playable; run scripts/qsdlev.ps1 to inject keys)..."
MSYS2_ARG_CONV_EXCL='*' MSYS_NO_PATHCONV=1 $CLANG -target x86_64-unknown-linux-gnu -fuse-ld=lld -fPIE -O2 -nostdlib glibclink/Scrt1.o glibclink/crti.o sdlev.c glibclink/crtn.o $XL/libSDL2-2.0.so.0 glibclink/libc.so.6 glibclink/libc_nonshared.a "-Wl,--dynamic-linker,/lib64/ld-linux-x86-64.so.2" -Wl,-pie -Wl,--allow-shlib-undefined -o "$OUTDIR/sdlev"
if [ $? -eq 0 ]; then echo "Built: $OUTDIR/sdlev"; else echo "sdlev build failed!"; fi
echo "Building xcbcmap (glibc-DYNAMIC: REAL libxcb -- full window-setup protocol: colormap/window/attrs/geometry/atoms/properties/configure/map -> renders a titled window)..."
MSYS2_ARG_CONV_EXCL='*' MSYS_NO_PATHCONV=1 $CLANG -target x86_64-unknown-linux-gnu -fuse-ld=lld -fPIE -O2 -nostdlib glibclink/Scrt1.o glibclink/crti.o xcbcmap.c glibclink/crtn.o $XL/libxcb.so.1 $XL/libXau.so.6 $XL/libXdmcp.so.6 glibclink/libc.so.6 glibclink/libc_nonshared.a "-Wl,--dynamic-linker,/lib64/ld-linux-x86-64.so.2" -Wl,-pie -Wl,--allow-shlib-undefined -o "$OUTDIR/xcbcmap"
if [ $? -eq 0 ]; then echo "Built: $OUTDIR/xcbcmap"; else echo "xcbcmap build failed!"; fi
echo "Building pthr64 (glibc-DYNAMIC: REAL x86-64 pthreads -- pthread_create+join)..."
MSYS2_ARG_CONV_EXCL='*' MSYS_NO_PATHCONV=1 $CLANG -target x86_64-unknown-linux-gnu -fuse-ld=lld -fPIE -O2 -nostdlib glibclink/Scrt1.o glibclink/crti.o pthr64.c glibclink/crtn.o glibclink/libc.so.6 glibclink/libc_nonshared.a "-Wl,--dynamic-linker,/lib64/ld-linux-x86-64.so.2" -Wl,-pie -Wl,--allow-shlib-undefined -o "$OUTDIR/pthr64"
if [ $? -eq 0 ]; then echo "Built: $OUTDIR/pthr64"; else echo "pthr64 build failed!"; fi
echo "Building nstest (glibc-DYNAMIC: verifies nanosleep(35) actually delays via clock_gettime around a 500ms sleep)..."
MSYS2_ARG_CONV_EXCL='*' MSYS_NO_PATHCONV=1 $CLANG -target x86_64-unknown-linux-gnu -fuse-ld=lld -fPIE -O2 -nostdlib glibclink/Scrt1.o glibclink/crti.o nstest.c glibclink/crtn.o glibclink/libc.so.6 glibclink/libc_nonshared.a "-Wl,--dynamic-linker,/lib64/ld-linux-x86-64.so.2" -Wl,-pie -Wl,--allow-shlib-undefined -o "$OUTDIR/nstest"
if [ $? -eq 0 ]; then echo "Built: $OUTDIR/nstest"; else echo "nstest build failed!"; fi
echo "Building xcbput (glibc-DYNAMIC: REAL libxcb -- XPutImage pixel-blit, the browser/Electron rendering path -> renders a gradient into a window)..."
MSYS2_ARG_CONV_EXCL='*' MSYS_NO_PATHCONV=1 $CLANG -target x86_64-unknown-linux-gnu -fuse-ld=lld -fPIE -O2 -nostdlib glibclink/Scrt1.o glibclink/crti.o xcbput.c glibclink/crtn.o $XL/libxcb.so.1 $XL/libXau.so.6 $XL/libXdmcp.so.6 glibclink/libc.so.6 glibclink/libc_nonshared.a "-Wl,--dynamic-linker,/lib64/ld-linux-x86-64.so.2" -Wl,-pie -Wl,--allow-shlib-undefined -o "$OUTDIR/xcbput"
if [ $? -eq 0 ]; then echo "Built: $OUTDIR/xcbput"; else echo "xcbput build failed!"; fi
echo "Building xcbtext (glibc-DYNAMIC: REAL libxcb -- core X11 font text via ImageText8(op76)+PolyText8(op74)+QueryFont(op47) -> renders text)..."
MSYS2_ARG_CONV_EXCL='*' MSYS_NO_PATHCONV=1 $CLANG -target x86_64-unknown-linux-gnu -fuse-ld=lld -fPIE -O2 -nostdlib glibclink/Scrt1.o glibclink/crti.o xcbtext.c glibclink/crtn.o $XL/libxcb.so.1 $XL/libXau.so.6 $XL/libXdmcp.so.6 glibclink/libc.so.6 glibclink/libc_nonshared.a "-Wl,--dynamic-linker,/lib64/ld-linux-x86-64.so.2" -Wl,-pie -Wl,--allow-shlib-undefined -o "$OUTDIR/xcbtext"
if [ $? -eq 0 ]; then echo "Built: $OUTDIR/xcbtext"; else echo "xcbtext build failed!"; fi
echo "Building xcbimg (glibc-DYNAMIC: REAL libxcb xcb_put_image -- blits an RGB image to a window via the kernel X server PutImage)..."
MSYS2_ARG_CONV_EXCL='*' MSYS_NO_PATHCONV=1 $CLANG -target x86_64-unknown-linux-gnu -fuse-ld=lld -fPIE -O2 -nostdlib glibclink/Scrt1.o glibclink/crti.o xcbimg.c glibclink/crtn.o $XL/libxcb.so.1 $XL/libXau.so.6 $XL/libXdmcp.so.6 glibclink/libc.so.6 glibclink/libc_nonshared.a "-Wl,--dynamic-linker,/lib64/ld-linux-x86-64.so.2" -Wl,-pie -Wl,--allow-shlib-undefined -o "$OUTDIR/xcbimg"
if [ $? -eq 0 ]; then echo "Built: $OUTDIR/xcbimg"; else echo "xcbimg build failed!"; fi
echo "Building xcbanim (glibc-DYNAMIC: REAL libxcb software-render PRESENT LOOP -- CPU-render frame -> xcb_put_image -> repeat, the Chromium/Electron/Servo software present path)..."
MSYS2_ARG_CONV_EXCL='*' MSYS_NO_PATHCONV=1 $CLANG -target x86_64-unknown-linux-gnu -fuse-ld=lld -fPIE -O2 -nostdlib glibclink/Scrt1.o glibclink/crti.o xcbanim.c glibclink/crtn.o $XL/libxcb.so.1 $XL/libXau.so.6 $XL/libXdmcp.so.6 glibclink/libc.so.6 glibclink/libc_nonshared.a "-Wl,--dynamic-linker,/lib64/ld-linux-x86-64.so.2" -Wl,-pie -Wl,--allow-shlib-undefined -o "$OUTDIR/xcbanim"
if [ $? -eq 0 ]; then echo "Built: $OUTDIR/xcbanim"; else echo "xcbanim build failed!"; fi
echo "Building xcbtitle (glibc-DYNAMIC: REAL libxcb xcb_change_property WM_NAME -> window title in the WM)..."
MSYS2_ARG_CONV_EXCL='*' MSYS_NO_PATHCONV=1 $CLANG -target x86_64-unknown-linux-gnu -fuse-ld=lld -fPIE -O2 -nostdlib glibclink/Scrt1.o glibclink/crti.o xcbtitle.c glibclink/crtn.o $XL/libxcb.so.1 $XL/libXau.so.6 $XL/libXdmcp.so.6 glibclink/libc.so.6 glibclink/libc_nonshared.a "-Wl,--dynamic-linker,/lib64/ld-linux-x86-64.so.2" -Wl,-pie -Wl,--allow-shlib-undefined -o "$OUTDIR/xcbtitle"
if [ $? -eq 0 ]; then echo "Built: $OUTDIR/xcbtitle"; else echo "xcbtitle build failed!"; fi
echo "Building xcbpix (glibc-DYNAMIC: REAL libxcb double-buffer -- PutImage to a Pixmap then CopyArea pixmap->window)..."
MSYS2_ARG_CONV_EXCL='*' MSYS_NO_PATHCONV=1 $CLANG -target x86_64-unknown-linux-gnu -fuse-ld=lld -fPIE -O2 -nostdlib glibclink/Scrt1.o glibclink/crti.o xcbpix.c glibclink/crtn.o $XL/libxcb.so.1 $XL/libXau.so.6 $XL/libXdmcp.so.6 glibclink/libc.so.6 glibclink/libc_nonshared.a "-Wl,--dynamic-linker,/lib64/ld-linux-x86-64.so.2" -Wl,-pie -Wl,--allow-shlib-undefined -o "$OUTDIR/xcbpix"
if [ $? -eq 0 ]; then echo "Built: $OUTDIR/xcbpix"; else echo "xcbpix build failed!"; fi
echo "Building xcbline (glibc-DYNAMIC: REAL libxcb xcb_poly_segment + xcb_poly_line -> lines in the window)..."
MSYS2_ARG_CONV_EXCL='*' MSYS_NO_PATHCONV=1 $CLANG -target x86_64-unknown-linux-gnu -fuse-ld=lld -fPIE -O2 -nostdlib glibclink/Scrt1.o glibclink/crti.o xcbline.c glibclink/crtn.o $XL/libxcb.so.1 $XL/libXau.so.6 $XL/libXdmcp.so.6 glibclink/libc.so.6 glibclink/libc_nonshared.a "-Wl,--dynamic-linker,/lib64/ld-linux-x86-64.so.2" -Wl,-pie -Wl,--allow-shlib-undefined -o "$OUTDIR/xcbline"
if [ $? -eq 0 ]; then echo "Built: $OUTDIR/xcbline"; else echo "xcbline build failed!"; fi
echo "Building xcbarc (glibc-DYNAMIC: REAL libxcb xcb_poly_fill_arc -> full circle + pie slices, verifies arc angle support)..."
MSYS2_ARG_CONV_EXCL='*' MSYS_NO_PATHCONV=1 $CLANG -target x86_64-unknown-linux-gnu -fuse-ld=lld -fPIE -O2 -nostdlib glibclink/Scrt1.o glibclink/crti.o xcbarc.c glibclink/crtn.o $XL/libxcb.so.1 $XL/libXau.so.6 $XL/libXdmcp.so.6 glibclink/libc.so.6 glibclink/libc_nonshared.a "-Wl,--dynamic-linker,/lib64/ld-linux-x86-64.so.2" -Wl,-pie -Wl,--allow-shlib-undefined -o "$OUTDIR/xcbarc"
if [ $? -eq 0 ]; then echo "Built: $OUTDIR/xcbarc"; else echo "xcbarc build failed!"; fi
if [ -f rootfs/lib/x86_64-linux-gnu/libOSMesa.so.8 ]; then echo "Building osmtri (glibc-DYNAMIC: REAL Mesa OSMesa software-GL -> render a triangle offscreen, pixel-verify)..."; MSYS2_ARG_CONV_EXCL='*' MSYS_NO_PATHCONV=1 $CLANG -target x86_64-unknown-linux-gnu -fuse-ld=lld -fPIE -O2 -nostdlib glibclink/Scrt1.o glibclink/crti.o osmtri.c glibclink/crtn.o rootfs/lib/x86_64-linux-gnu/libOSMesa.so.8 glibclink/libc.so.6 glibclink/libc_nonshared.a "-Wl,--dynamic-linker,/lib64/ld-linux-x86-64.so.2" -Wl,-pie -Wl,--allow-shlib-undefined -o "$OUTDIR/osmtri"; if [ $? -eq 0 ]; then echo "Built: $OUTDIR/osmtri"; else echo "osmtri build failed!"; fi; echo "Building osmcube (REAL OSMesa software-GL: depth-tested spinning 3D cube -> X window)..."; MSYS2_ARG_CONV_EXCL='*' MSYS_NO_PATHCONV=1 $CLANG -target x86_64-unknown-linux-gnu -fuse-ld=lld -fPIE -O2 -nostdlib glibclink/Scrt1.o glibclink/crti.o osmcube.c glibclink/crtn.o rootfs/lib/x86_64-linux-gnu/libOSMesa.so.8 rootfs/lib/x86_64-linux-gnu/libxcb.so.1 rootfs/lib/x86_64-linux-gnu/libXau.so.6 rootfs/lib/x86_64-linux-gnu/libXdmcp.so.6 glibclink/libc.so.6 glibclink/libc_nonshared.a "-Wl,--dynamic-linker,/lib64/ld-linux-x86-64.so.2" -Wl,-pie -Wl,--allow-shlib-undefined -o "$OUTDIR/osmcube"; if [ $? -eq 0 ]; then echo "Built: $OUTDIR/osmcube"; else echo "osmcube build failed!"; fi; fi
if [ -f rootfs/lib/x86_64-linux-gnu/libEGL.so.1 ]; then echo "Building eglprobe (REAL EGL surfaceless: glvnd->Mesa EGL->swrast llvmpipe context)..."; MSYS2_ARG_CONV_EXCL='*' MSYS_NO_PATHCONV=1 $CLANG -target x86_64-unknown-linux-gnu -fuse-ld=lld -fPIE -O2 -nostdlib glibclink/Scrt1.o glibclink/crti.o eglprobe.c glibclink/crtn.o rootfs/lib/x86_64-linux-gnu/libEGL.so.1 glibclink/libc.so.6 glibclink/libc_nonshared.a "-Wl,--dynamic-linker,/lib64/ld-linux-x86-64.so.2" -Wl,-pie -Wl,--allow-shlib-undefined -o "$OUTDIR/eglprobe"; if [ $? -eq 0 ]; then echo "Built: $OUTDIR/eglprobe"; else echo "eglprobe build failed!"; fi; echo "Building egltri (REAL EGL: surfaceless pbuffer -> GL triangle -> glReadPixels -> xcb_put_image)..."; MSYS2_ARG_CONV_EXCL='*' MSYS_NO_PATHCONV=1 $CLANG -target x86_64-unknown-linux-gnu -fuse-ld=lld -fPIE -O2 -nostdlib glibclink/Scrt1.o glibclink/crti.o egltri.c glibclink/crtn.o rootfs/lib/x86_64-linux-gnu/libEGL.so.1 rootfs/lib/x86_64-linux-gnu/libxcb.so.1 rootfs/lib/x86_64-linux-gnu/libXau.so.6 rootfs/lib/x86_64-linux-gnu/libXdmcp.so.6 glibclink/libc.so.6 glibclink/libc_nonshared.a "-Wl,--dynamic-linker,/lib64/ld-linux-x86-64.so.2" -Wl,-pie -Wl,--allow-shlib-undefined -o "$OUTDIR/egltri"; if [ $? -eq 0 ]; then echo "Built: $OUTDIR/egltri"; else echo "egltri build failed!"; fi; echo "Building egcube (REAL EGL: pbuffer + depth-tested spinning cube -> glReadPixels -> X window)..."; MSYS2_ARG_CONV_EXCL='*' MSYS_NO_PATHCONV=1 $CLANG -target x86_64-unknown-linux-gnu -fuse-ld=lld -fPIE -O2 -nostdlib glibclink/Scrt1.o glibclink/crti.o egcube.c glibclink/crtn.o rootfs/lib/x86_64-linux-gnu/libEGL.so.1 rootfs/lib/x86_64-linux-gnu/libxcb.so.1 rootfs/lib/x86_64-linux-gnu/libXau.so.6 rootfs/lib/x86_64-linux-gnu/libXdmcp.so.6 glibclink/libc.so.6 glibclink/libc_nonshared.a "-Wl,--dynamic-linker,/lib64/ld-linux-x86-64.so.2" -Wl,-pie -Wl,--allow-shlib-undefined -o "$OUTDIR/egcube"; if [ $? -eq 0 ]; then echo "Built: $OUTDIR/egcube"; else echo "egcube build failed!"; fi; fi
echo "Building xcbev (glibc-DYNAMIC: REAL libxcb selects KeyPress/ButtonPress -> receives X input events from the WM)..."
MSYS2_ARG_CONV_EXCL='*' MSYS_NO_PATHCONV=1 $CLANG -target x86_64-unknown-linux-gnu -fuse-ld=lld -fPIE -O2 -nostdlib glibclink/Scrt1.o glibclink/crti.o xcbev.c glibclink/crtn.o $XL/libxcb.so.1 $XL/libXau.so.6 $XL/libXdmcp.so.6 glibclink/libc.so.6 glibclink/libc_nonshared.a "-Wl,--dynamic-linker,/lib64/ld-linux-x86-64.so.2" -Wl,-pie -Wl,--allow-shlib-undefined -o "$OUTDIR/xcbev"
if [ $? -eq 0 ]; then echo "Built: $OUTDIR/xcbev"; else echo "xcbev build failed!"; fi
echo "Building xcbkey (glibc-DYNAMIC: REAL libxcb interactive demo -- changes window color on each KeyPress)..."
MSYS2_ARG_CONV_EXCL='*' MSYS_NO_PATHCONV=1 $CLANG -target x86_64-unknown-linux-gnu -fuse-ld=lld -fPIE -O2 -nostdlib glibclink/Scrt1.o glibclink/crti.o xcbkey.c glibclink/crtn.o $XL/libxcb.so.1 $XL/libXau.so.6 $XL/libXdmcp.so.6 glibclink/libc.so.6 glibclink/libc_nonshared.a "-Wl,--dynamic-linker,/lib64/ld-linux-x86-64.so.2" -Wl,-pie -Wl,--allow-shlib-undefined -o "$OUTDIR/xcbkey"
if [ $? -eq 0 ]; then echo "Built: $OUTDIR/xcbkey"; else echo "xcbkey build failed!"; fi
echo "Building glibcthread (glibc-DYNAMIC diagnostic: pthread_create+join -- DEADLOCKS in the cooperative clone/futex scheduler, NOT in qreg)..."
MSYS2_ARG_CONV_EXCL='*' MSYS_NO_PATHCONV=1 $CLANG -target x86_64-unknown-linux-gnu -fuse-ld=lld -fPIE -O2 -nostdlib glibclink/Scrt1.o glibclink/crti.o glibcthread.c glibclink/crtn.o glibclink/libc.so.6 glibclink/libc_nonshared.a "-Wl,--dynamic-linker,/lib64/ld-linux-x86-64.so.2" -Wl,-pie -o "$OUTDIR/glibcthread"
if [ $? -eq 0 ]; then echo "Built: $OUTDIR/glibcthread"; else echo "glibcthread build failed!"; fi
fi
echo "Building wmexec (ET_EXEC -- a REAL program's stdout (busybox seq) dup2'd to a pipe + rendered live in a console window)..."
$CLANG -target x86_64-unknown-linux-elf \
    -nostdlib -static -no-pie -ffreestanding \
    -fno-stack-protector -fno-unwind-tables -fno-asynchronous-unwind-tables \
    -fuse-ld=lld -e _start -Wl,-Ttext=0x200000 \
    -mstackrealign -O2 -I. -o "$OUTDIR/wmexec" \
    wmexec.c
if [ $? -eq 0 ]; then echo "Built: $OUTDIR/wmexec"; else echo "wmexec build failed!"; fi
echo "Building wmtwo (ET_EXEC -- multi-process desktop: TWO console windows, each showing a different fork+exec'd program's output)..."
$CLANG -target x86_64-unknown-linux-elf \
    -nostdlib -static -no-pie -ffreestanding \
    -fno-stack-protector -fno-unwind-tables -fno-asynchronous-unwind-tables \
    -fuse-ld=lld -e _start -Wl,-Ttext=0x200000 \
    -mstackrealign -O2 -I. -o "$OUTDIR/wmtwo" \
    wmtwo.c
if [ $? -eq 0 ]; then echo "Built: $OUTDIR/wmtwo"; else echo "wmtwo build failed!"; fi
echo "Building ansiout (ET_EXEC -- emits ANSI SGR colored lines to stdout)..."
$CLANG -target x86_64-unknown-linux-elf -nostdlib -static -no-pie -ffreestanding -fno-stack-protector -fno-unwind-tables -fno-asynchronous-unwind-tables -fuse-ld=lld -e _start -Wl,-Ttext=0x200000 -mstackrealign -O2 -I. -o "$OUTDIR/ansiout" ansiout.c
if [ $? -eq 0 ]; then echo "Built: $OUTDIR/ansiout"; else echo "ansiout build failed!"; fi
echo "Building wmansi (ET_EXEC -- a real program's ANSI-colored stdout rendered in a console via the AMNI_WM_WRITE ANSI parser)..."
$CLANG -target x86_64-unknown-linux-elf -nostdlib -static -no-pie -ffreestanding -fno-stack-protector -fno-unwind-tables -fno-asynchronous-unwind-tables -fuse-ld=lld -e _start -Wl,-Ttext=0x200000 -mstackrealign -O2 -I. -o "$OUTDIR/wmansi" wmansi.c
if [ $? -eq 0 ]; then echo "Built: $OUTDIR/wmansi"; else echo "wmansi build failed!"; fi
echo "Building forkexec (ET_EXEC -- serial fork+execve launcher: child execs /exectest in its own COW window)..."
$CLANG -target x86_64-unknown-linux-elf \
    -nostdlib -static -no-pie -ffreestanding \
    -fno-stack-protector -fno-unwind-tables -fno-asynchronous-unwind-tables \
    -fuse-ld=lld -e _start -Wl,-Ttext=0x200000 \
    -mstackrealign -O2 -I. -o "$OUTDIR/forkexec" \
    forkexec.c
if [ $? -eq 0 ]; then echo "Built: $OUTDIR/forkexec"; else echo "forkexec build failed!"; fi
echo "Building exectest2 (ET_EXEC -- argv-echo target for the fork+exec launcher passthrough)..."
$CLANG -target x86_64-unknown-linux-elf \
    -nostdlib -static -no-pie -ffreestanding \
    -fno-stack-protector -fno-unwind-tables -fno-asynchronous-unwind-tables \
    -fuse-ld=lld -e _start -Wl,-Ttext=0x200000 \
    -mstackrealign -O2 -I. -o "$OUTDIR/exectest2" \
    exectest2.c
if [ $? -eq 0 ]; then echo "Built: $OUTDIR/exectest2"; else echo "exectest2 build failed!"; fi
echo "Building forkexec2 (ET_EXEC -- serial fork+execve with real argv passthrough)..."
$CLANG -target x86_64-unknown-linux-elf \
    -nostdlib -static -no-pie -ffreestanding \
    -fno-stack-protector -fno-unwind-tables -fno-asynchronous-unwind-tables \
    -fuse-ld=lld -e _start -Wl,-Ttext=0x200000 \
    -mstackrealign -O2 -I. -o "$OUTDIR/forkexec2" \
    forkexec2.c
if [ $? -eq 0 ]; then echo "Built: $OUTDIR/forkexec2"; else echo "forkexec2 build failed!"; fi
echo "Building forkexec3 (ET_EXEC -- serial fork+execve of a DYNAMIC/interp ELF: child execs /dynhello)..."
$CLANG -target x86_64-unknown-linux-elf \
    -nostdlib -static -no-pie -ffreestanding \
    -fno-stack-protector -fno-unwind-tables -fno-asynchronous-unwind-tables \
    -fuse-ld=lld -e _start -Wl,-Ttext=0x200000 \
    -mstackrealign -O2 -I. -o "$OUTDIR/forkexec3" \
    forkexec3.c
if [ $? -eq 0 ]; then echo "Built: $OUTDIR/forkexec3"; else echo "forkexec3 build failed!"; fi
echo "Building forkexec4 (ET_EXEC -- serial fork+execve of BUSYBOX: child execs /bin/busybox echo)..."
$CLANG -target x86_64-unknown-linux-elf \
    -nostdlib -static -no-pie -ffreestanding \
    -fno-stack-protector -fno-unwind-tables -fno-asynchronous-unwind-tables \
    -fuse-ld=lld -e _start -Wl,-Ttext=0x200000 \
    -mstackrealign -O2 -I. -o "$OUTDIR/forkexec4" \
    forkexec4.c
if [ $? -eq 0 ]; then echo "Built: $OUTDIR/forkexec4"; else echo "forkexec4 build failed!"; fi
echo "Building forkexec5 (ET_EXEC -- serial fork+execve of NODE: child execs /usr/bin/node /thello.js)..."
$CLANG -target x86_64-unknown-linux-elf \
    -nostdlib -static -no-pie -ffreestanding \
    -fno-stack-protector -fno-unwind-tables -fno-asynchronous-unwind-tables \
    -fuse-ld=lld -e _start -Wl,-Ttext=0x200000 \
    -mstackrealign -O2 -I. -o "$OUTDIR/forkexec5" \
    forkexec5.c
if [ $? -eq 0 ]; then echo "Built: $OUTDIR/forkexec5"; else echo "forkexec5 build failed!"; fi
echo "Building forkexec6 (ET_EXEC -- serial fork+execve of NODE with crypto: child execs /usr/bin/node /thello2.js)..."
$CLANG -target x86_64-unknown-linux-elf \
    -nostdlib -static -no-pie -ffreestanding \
    -fno-stack-protector -fno-unwind-tables -fno-asynchronous-unwind-tables \
    -fuse-ld=lld -e _start -Wl,-Ttext=0x200000 \
    -mstackrealign -O2 -I. -o "$OUTDIR/forkexec6" \
    forkexec6.c
if [ $? -eq 0 ]; then echo "Built: $OUTDIR/forkexec6"; else echo "forkexec6 build failed!"; fi
echo "Building forkexec7 (ET_EXEC -- serial fork+execve of NODE with TLS: child execs /usr/bin/node /thello_tls.js)..."
$CLANG -target x86_64-unknown-linux-elf \
    -nostdlib -static -no-pie -ffreestanding \
    -fno-stack-protector -fno-unwind-tables -fno-asynchronous-unwind-tables \
    -fuse-ld=lld -e _start -Wl,-Ttext=0x200000 \
    -mstackrealign -O2 -I. -o "$OUTDIR/forkexec7" \
    forkexec7.c
if [ $? -eq 0 ]; then echo "Built: $OUTDIR/forkexec7"; else echo "forkexec7 build failed!"; fi
echo "Building forkexec8 (ET_EXEC -- serial fork+execve with ENVP passthrough: child execs busybox env with a custom var)..."
$CLANG -target x86_64-unknown-linux-elf \
    -nostdlib -static -no-pie -ffreestanding \
    -fno-stack-protector -fno-unwind-tables -fno-asynchronous-unwind-tables \
    -fuse-ld=lld -e _start -Wl,-Ttext=0x200000 \
    -mstackrealign -O2 -I. -o "$OUTDIR/forkexec8" \
    forkexec8.c
if [ $? -eq 0 ]; then echo "Built: $OUTDIR/forkexec8"; else echo "forkexec8 build failed!"; fi
echo "Building forkexec9 (ET_EXEC -- serial fork+execve of NODE with VERIFIED TLS: child execs node /thello_tls2.js, NODE_EXTRA_CA_CERTS via envp)..."
$CLANG -target x86_64-unknown-linux-elf \
    -nostdlib -static -no-pie -ffreestanding \
    -fno-stack-protector -fno-unwind-tables -fno-asynchronous-unwind-tables \
    -fuse-ld=lld -e _start -Wl,-Ttext=0x200000 \
    -mstackrealign -O2 -I. -o "$OUTDIR/forkexec9" \
    forkexec9.c
if [ $? -eq 0 ]; then echo "Built: $OUTDIR/forkexec9"; else echo "forkexec9 build failed!"; fi
echo "Building accesstest (ET_EXEC -- access(2) syscall probe)..."
$CLANG -target x86_64-unknown-linux-elf -nostdlib -static -no-pie -ffreestanding -fno-stack-protector -fno-unwind-tables -fno-asynchronous-unwind-tables -fuse-ld=lld -e _start -Wl,-Ttext=0x200000 -mstackrealign -O2 -I. -o "$OUTDIR/accesstest" accesstest.c
if [ $? -eq 0 ]; then echo "Built: $OUTDIR/accesstest"; else echo "accesstest build failed!"; fi
echo "Building forkcow2 (ET_EXEC -- multi-child sequential COW-isolation probe)..."
$CLANG -target x86_64-unknown-linux-elf \
    -nostdlib -static -no-pie -ffreestanding \
    -fno-stack-protector -fno-unwind-tables -fno-asynchronous-unwind-tables \
    -fuse-ld=lld -e _start -Wl,-Ttext=0x200000 \
    -mstackrealign -O2 -I. -o "$OUTDIR/forkcow2" \
    forkcow2.c
if [ $? -eq 0 ]; then echo "Built: $OUTDIR/forkcow2"; else echo "forkcow2 build failed!"; fi
echo "Building coforked (ET_EXEC -- explicit cow: opt-in fork probe, non-forkcow name)..."
$CLANG -target x86_64-unknown-linux-elf \
    -nostdlib -static -no-pie -ffreestanding \
    -fno-stack-protector -fno-unwind-tables -fno-asynchronous-unwind-tables \
    -fuse-ld=lld -e _start -Wl,-Ttext=0x200000 \
    -mstackrealign -O2 -I. -o "$OUTDIR/coforked" \
    coforked.c
if [ $? -eq 0 ]; then echo "Built: $OUTDIR/coforked"; else echo "coforked build failed!"; fi
echo "Building unixsock (ET_EXEC -- NAMED AF_UNIX socket: bind/listen/connect/accept by pathname)..."
$CLANG -target x86_64-unknown-linux-elf -nostdlib -static -no-pie -ffreestanding -fno-stack-protector -fno-unwind-tables -fno-asynchronous-unwind-tables -fuse-ld=lld -e _start -Wl,-Ttext=0x200000 -mstackrealign -O2 -I. -o "$OUTDIR/unixsock" unixsock.c
if [ $? -eq 0 ]; then echo "Built: $OUTDIR/unixsock"; else echo "unixsock build failed!"; fi
echo "Building unixsockc (ET_EXEC -- NAMED AF_UNIX cross-process: child connects to parent's listener by pathname, vfork)..."
$CLANG -target x86_64-unknown-linux-elf -nostdlib -static -no-pie -ffreestanding -fno-stack-protector -fno-unwind-tables -fno-asynchronous-unwind-tables -fuse-ld=lld -e _start -Wl,-Ttext=0x200000 -mstackrealign -O2 -I. -o "$OUTDIR/unixsockc" unixsockc.c
if [ $? -eq 0 ]; then echo "Built: $OUTDIR/unixsockc"; else echo "unixsockc build failed!"; fi
echo "Building sockpairtest (ET_EXEC -- AF_UNIX socketpair bidirectional probe)..."
$CLANG -target x86_64-unknown-linux-elf \
    -nostdlib -static -no-pie -ffreestanding \
    -fno-stack-protector -fno-unwind-tables -fno-asynchronous-unwind-tables \
    -fuse-ld=lld -e _start -Wl,-Ttext=0x200000 \
    -mstackrealign -O2 -I. -o "$OUTDIR/sockpairtest" \
    sockpairtest.c
if [ $? -eq 0 ]; then echo "Built: $OUTDIR/sockpairtest"; else echo "sockpairtest build failed!"; fi
echo "Building shmtest (ET_EXEC -- memfd_create + shared mmap probe)..."
$CLANG -target x86_64-unknown-linux-elf \
    -nostdlib -static -no-pie -ffreestanding \
    -fno-stack-protector -fno-unwind-tables -fno-asynchronous-unwind-tables \
    -fuse-ld=lld -e _start -Wl,-Ttext=0x200000 \
    -mstackrealign -O2 -I. -o "$OUTDIR/shmtest" \
    shmtest.c
if [ $? -eq 0 ]; then echo "Built: $OUTDIR/shmtest"; else echo "shmtest build failed!"; fi
echo "Building fbtest (ET_EXEC -- /dev/fb0 Linux framebuffer draw probe)..."
$CLANG -target x86_64-unknown-linux-elf -nostdlib -static -no-pie -ffreestanding -fno-stack-protector -fno-unwind-tables -fno-asynchronous-unwind-tables -fuse-ld=lld -e _start -Wl,-Ttext=0x200000 -mstackrealign -O2 -I. -o "$OUTDIR/fbtest" fbtest.c
if [ $? -eq 0 ]; then echo "Built: $OUTDIR/fbtest"; else echo "fbtest build failed!"; fi
echo "Building inputtest (ET_EXEC -- evdev /dev/input/event0 read probe)..."
$CLANG -target x86_64-unknown-linux-elf -nostdlib -static -no-pie -ffreestanding -fno-stack-protector -fno-unwind-tables -fno-asynchronous-unwind-tables -fuse-ld=lld -e _start -Wl,-Ttext=0x200000 -mstackrealign -O2 -I. -o "$OUTDIR/inputtest" inputtest.c
if [ $? -eq 0 ]; then echo "Built: $OUTDIR/inputtest"; else echo "inputtest build failed!"; fi

echo "Building mmaptest (raw-syscall probe: mmap 128MB anon + touch every page)..."
$CLANG -target x86_64-unknown-linux-elf -nostdlib -static-pie -fpie -ffreestanding -fno-stack-protector -fno-unwind-tables -fno-asynchronous-unwind-tables -fuse-ld=lld -e _start -mstackrealign -O2 -I. -o "$OUTDIR/mmaptest" mmaptest.c
if [ $? -eq 0 ]; then echo "Built: $OUTDIR/mmaptest"; else echo "mmaptest build failed!"; fi
echo "Building argvtest (raw-syscall probe: print argc/argv)..."
$CLANG -target x86_64-unknown-linux-elf -nostdlib -static-pie -fpie -ffreestanding -fno-stack-protector -fno-unwind-tables -fno-asynchronous-unwind-tables -fuse-ld=lld -e _start -O2 -I. -o "$OUTDIR/argvtest" argvtest.c
if [ $? -eq 0 ]; then echo "Built: $OUTDIR/argvtest"; else echo "argvtest build failed!"; fi
echo "Building linuxhello (REAL Linux syscall-ABI ELF -- raw syscall, no crt0)..."
$CLANG -target x86_64-unknown-linux-elf \
    -nostdlib -static-pie -fpie -ffreestanding \
    -fno-stack-protector -fno-unwind-tables -fno-asynchronous-unwind-tables \
    -fuse-ld=lld -e _start \
    -mstackrealign -O2 -I. -o "$OUTDIR/linuxhello" \
    linuxhello.c
if [ $? -eq 0 ]; then
    SIZE=$(stat -f%z "$OUTDIR/linuxhello" 2>/dev/null || stat -c%s "$OUTDIR/linuxhello" 2>/dev/null)
    echo "Built: $OUTDIR/linuxhello ($SIZE bytes)"
else
    echo "linuxhello build failed!"
fi

echo "Building linuxhello2 (REAL Linux ELF -- exercises brk/arch_prctl/clock_gettime/getrandom)..."
$CLANG -target x86_64-unknown-linux-elf \
    -nostdlib -static-pie -fpie -ffreestanding \
    -fno-stack-protector -fno-unwind-tables -fno-asynchronous-unwind-tables \
    -fuse-ld=lld -e _start \
    -mstackrealign -O2 -I. -o "$OUTDIR/linuxhello2" \
    linuxhello2.c
if [ $? -eq 0 ]; then
    SIZE=$(stat -f%z "$OUTDIR/linuxhello2" 2>/dev/null || stat -c%s "$OUTDIR/linuxhello2" 2>/dev/null)
    echo "Built: $OUTDIR/linuxhello2 ($SIZE bytes)"
else
    echo "linuxhello2 build failed!"
fi

echo "Building linuxauxv (REAL Linux ELF -- crt0-style _start parses argc/argv/envp/auxv + uname/futex)..."
$CLANG -target x86_64-unknown-linux-elf \
    -nostdlib -static-pie -fpie -ffreestanding \
    -fno-stack-protector -fno-unwind-tables -fno-asynchronous-unwind-tables \
    -fuse-ld=lld -e _start \
    -mstackrealign -O2 -I. -o "$OUTDIR/linuxauxv" \
    linuxauxv.c
if [ $? -eq 0 ]; then
    SIZE=$(stat -f%z "$OUTDIR/linuxauxv" 2>/dev/null || stat -c%s "$OUTDIR/linuxauxv" 2>/dev/null)
    echo "Built: $OUTDIR/linuxauxv ($SIZE bytes)"
else
    echo "linuxauxv build failed!"
fi

echo "Building linuxget (REAL Linux ELF -- open amni:// HTTP fetch via the OS net stack)..."
$CLANG -target x86_64-unknown-linux-elf \
    -nostdlib -static-pie -fpie -ffreestanding \
    -fno-stack-protector -fno-unwind-tables -fno-asynchronous-unwind-tables \
    -fuse-ld=lld -e _start \
    -mstackrealign -O2 -I. -o "$OUTDIR/linuxget" \
    linuxget.c
if [ $? -eq 0 ]; then echo "Built: $OUTDIR/linuxget"; else echo "linuxget build failed!"; fi

echo "Building linuxnet (REAL Linux ELF -- socket()/connect() socket-layer probe)..."
$CLANG -target x86_64-unknown-linux-elf \
    -nostdlib -static-pie -fpie -ffreestanding \
    -fno-stack-protector -fno-unwind-tables -fno-asynchronous-unwind-tables \
    -fuse-ld=lld -e _start \
    -mstackrealign -O2 -I. -o "$OUTDIR/linuxnet" \
    linuxnet.c
if [ $? -eq 0 ]; then echo "Built: $OUTDIR/linuxnet"; else echo "linuxnet build failed!"; fi

echo "Building linuxsock (REAL Linux ELF -- raw POSIX socket connect/send/recv over the in-kernel TCP)..."
$CLANG -target x86_64-unknown-linux-elf \
    -nostdlib -static-pie -fpie -ffreestanding \
    -fno-stack-protector -fno-unwind-tables -fno-asynchronous-unwind-tables \
    -fuse-ld=lld -e _start \
    -mstackrealign -O2 -I. -o "$OUTDIR/linuxsock" \
    linuxsock.c
if [ $? -eq 0 ]; then echo "Built: $OUTDIR/linuxsock"; else echo "linuxsock build failed!"; fi

echo "Building linuxjit (REAL Linux ELF -- exec-from-mmap / V8-JIT feasibility probe)..."
$CLANG -target x86_64-unknown-linux-elf \
    -nostdlib -static-pie -fpie -ffreestanding \
    -fno-stack-protector -fno-unwind-tables -fno-asynchronous-unwind-tables \
    -fuse-ld=lld -e _start \
    -mstackrealign -O2 -I. -o "$OUTDIR/linuxjit" \
    linuxjit.c
if [ $? -eq 0 ]; then echo "Built: $OUTDIR/linuxjit"; else echo "linuxjit build failed!"; fi

echo "Building linuxpoll (REAL Linux ELF -- multi-socket + non-blocking + epoll libuv-readiness)..."
$CLANG -target x86_64-unknown-linux-elf \
    -nostdlib -static-pie -fpie -ffreestanding \
    -fno-stack-protector -fno-unwind-tables -fno-asynchronous-unwind-tables \
    -fuse-ld=lld -e _start \
    -mstackrealign -O2 -I. -o "$OUTDIR/linuxpoll" \
    linuxpoll.c
if [ $? -eq 0 ]; then echo "Built: $OUTDIR/linuxpoll"; else echo "linuxpoll build failed!"; fi

echo "Building linuxgap (REAL Linux ELF -- Node-startup syscall gap-probe + timerfd/epoll demo)..."
$CLANG -target x86_64-unknown-linux-elf \
    -nostdlib -static-pie -fpie -ffreestanding \
    -fno-stack-protector -fno-unwind-tables -fno-asynchronous-unwind-tables \
    -fuse-ld=lld -e _start \
    -mstackrealign -O2 -I. -o "$OUTDIR/linuxgap" \
    linuxgap.c
if [ $? -eq 0 ]; then echo "Built: $OUTDIR/linuxgap"; else echo "linuxgap build failed!"; fi

echo "Building linuxopen (ANY-binary PROBE: open/fstat/read/mmap/MAP_FIXED of staged shared libs)..."
$CLANG -target x86_64-unknown-linux-elf \
    -nostdlib -static-pie -fpie -ffreestanding \
    -fno-stack-protector -fno-unwind-tables -fno-asynchronous-unwind-tables \
    -fuse-ld=lld -e _start \
    -mstackrealign -O2 -I. -o "$OUTDIR/linuxopen" \
    linuxopen.c
if [ $? -eq 0 ]; then echo "Built: $OUTDIR/linuxopen"; else echo "linuxopen build failed!"; fi

echo "Building linuxmmap (ANY-binary PROBE: file-backed mmap(fd,offset) -- what ld.so needs)..."
$CLANG -target x86_64-unknown-linux-elf \
    -nostdlib -static-pie -fpie -ffreestanding \
    -fno-stack-protector -fno-unwind-tables -fno-asynchronous-unwind-tables \
    -fuse-ld=lld -e _start \
    -mstackrealign -O2 -I. -o "$OUTDIR/linuxmmap" \
    linuxmmap.c
if [ $? -eq 0 ]; then echo "Built: $OUTDIR/linuxmmap"; else echo "linuxmmap build failed!"; fi

echo "Building linuxudp (REAL Linux ELF -- SOCK_DGRAM UDP socket + real DNS)..."
$CLANG -target x86_64-unknown-linux-elf \
    -nostdlib -static-pie -fpie -ffreestanding \
    -fno-stack-protector -fno-unwind-tables -fno-asynchronous-unwind-tables \
    -fuse-ld=lld -e _start \
    -mstackrealign -O2 -I. -o "$OUTDIR/linuxudp" \
    linuxudp.c
if [ $? -eq 0 ]; then echo "Built: $OUTDIR/linuxudp"; else echo "linuxudp build failed!"; fi

echo "Building linuxwritev (REAL Linux ELF -- exercises writev/fstat/nanosleep)..."
$CLANG -target x86_64-unknown-linux-elf \
    -nostdlib -static-pie -fpie -ffreestanding \
    -fno-stack-protector -fno-unwind-tables -fno-asynchronous-unwind-tables \
    -fuse-ld=lld -e _start \
    -mstackrealign -O2 -I. -o "$OUTDIR/linuxwritev" \
    linuxwritev.c
if [ $? -eq 0 ]; then
    SIZE=$(stat -f%z "$OUTDIR/linuxwritev" 2>/dev/null || stat -c%s "$OUTDIR/linuxwritev" 2>/dev/null)
    echo "Built: $OUTDIR/linuxwritev ($SIZE bytes)"
else
    echo "linuxwritev build failed!"
fi

ZIG="${ZIG:-/c/Users/antho/scoop/shims/zig.exe}"
if [ -f "$ZIG" ] || command -v "$ZIG" >/dev/null 2>&1; then
    echo "Building hellomusl (REAL static-PIE musl libc binary via zig cc -- printf/puts)..."
    "$ZIG" cc -target x86_64-linux-musl -fPIE -pie -O2 -o "$OUTDIR/hellomusl" hellomusl.c
    if [ $? -eq 0 ]; then
        SIZE=$(stat -f%z "$OUTDIR/hellomusl" 2>/dev/null || stat -c%s "$OUTDIR/hellomusl" 2>/dev/null)
        echo "Built: $OUTDIR/hellomusl ($SIZE bytes) [ET_DYN static-PIE musl]"
    else
        echo "hellomusl build failed!"
    fi
    echo "Building muslcat (REAL static-PIE musl libc binary -- open/read/close real file I/O)..."
    "$ZIG" cc -target x86_64-linux-musl -fPIE -pie -O2 -o "$OUTDIR/muslcat" muslcat.c
    if [ $? -eq 0 ]; then
        SIZE=$(stat -f%z "$OUTDIR/muslcat" 2>/dev/null || stat -c%s "$OUTDIR/muslcat" 2>/dev/null)
        echo "Built: $OUTDIR/muslcat ($SIZE bytes) [ET_DYN static-PIE musl]"
    else
        echo "muslcat build failed!"
    fi
    echo "Building muslwrite (REAL static-PIE musl libc binary -- open O_CREAT/write/read-back)..."
    "$ZIG" cc -target x86_64-linux-musl -fPIE -pie -O2 -o "$OUTDIR/muslwrite" muslwrite.c
    if [ $? -eq 0 ]; then
        SIZE=$(stat -f%z "$OUTDIR/muslwrite" 2>/dev/null || stat -c%s "$OUTDIR/muslwrite" 2>/dev/null)
        echo "Built: $OUTDIR/muslwrite ($SIZE bytes) [ET_DYN static-PIE musl]"
    else
        echo "muslwrite build failed!"
    fi
    echo "Building musltool (REAL static-PIE musl libc -- getenv+time+read+transform+write chain)..."
    "$ZIG" cc -target x86_64-linux-musl -fPIE -pie -O2 -o "$OUTDIR/musltool" musltool.c
    if [ $? -eq 0 ]; then
        SIZE=$(stat -f%z "$OUTDIR/musltool" 2>/dev/null || stat -c%s "$OUTDIR/musltool" 2>/dev/null)
        echo "Built: $OUTDIR/musltool ($SIZE bytes) [ET_DYN static-PIE musl]"
    else
        echo "musltool build failed!"
    fi
    echo "Building dynhello (ANY-binary PROBE: DYNAMICALLY-linked musl ELF -- ET_DYN + PT_INTERP /lib/ld-musl-x86_64.so.1)..."
    "$ZIG" cc -target x86_64-linux-musl -dynamic -fPIE -pie -O2 -o "$OUTDIR/dynhello" dynhello.c
    if [ $? -eq 0 ]; then
        SIZE=$(stat -f%z "$OUTDIR/dynhello" 2>/dev/null || stat -c%s "$OUTDIR/dynhello" 2>/dev/null)
        echo "Built: $OUTDIR/dynhello ($SIZE bytes) [ET_DYN DYNAMIC musl, needs ld-musl]"
    else
        echo "dynhello build failed!"
    fi
    echo "Building muslthread (Node-gap PROBE: pthread_create -> clone/futex; expected to need clone)..."
    "$ZIG" cc -target x86_64-linux-musl -fPIE -pie -O2 -o "$OUTDIR/muslthread" muslthread.c
    if [ $? -eq 0 ]; then
        SIZE=$(stat -f%z "$OUTDIR/muslthread" 2>/dev/null || stat -c%s "$OUTDIR/muslthread" 2>/dev/null)
        echo "Built: $OUTDIR/muslthread ($SIZE bytes) [ET_DYN static-PIE musl]"
    else
        echo "muslthread build failed!"
    fi
    echo "Building musldir (REAL static-PIE musl libc -- opendir/readdir directory listing)..."
    "$ZIG" cc -target x86_64-linux-musl -fPIE -pie -O2 -o "$OUTDIR/musldir" musldir.c
    if [ $? -eq 0 ]; then
        SIZE=$(stat -f%z "$OUTDIR/musldir" 2>/dev/null || stat -c%s "$OUTDIR/musldir" 2>/dev/null)
        echo "Built: $OUTDIR/musldir ($SIZE bytes) [ET_DYN static-PIE musl]"
    else
        echo "musldir build failed!"
    fi
    echo "Building muslstat (REAL static-PIE musl libc -- stat() by path over the OS FS)..."
    "$ZIG" cc -target x86_64-linux-musl -fPIE -pie -O2 -o "$OUTDIR/muslstat" muslstat.c
    if [ $? -eq 0 ]; then
        SIZE=$(stat -f%z "$OUTDIR/muslstat" 2>/dev/null || stat -c%s "$OUTDIR/muslstat" 2>/dev/null)
        echo "Built: $OUTDIR/muslstat ($SIZE bytes) [ET_DYN static-PIE musl]"
    else
        echo "muslstat build failed!"
    fi
    echo "Building muslthreads (REAL static-PIE musl libc -- 3 pthreads + mutex)..."
    "$ZIG" cc -target x86_64-linux-musl -fPIE -pie -O2 -o "$OUTDIR/muslthreads" muslthreads.c
    if [ $? -eq 0 ]; then
        SIZE=$(stat -f%z "$OUTDIR/muslthreads" 2>/dev/null || stat -c%s "$OUTDIR/muslthreads" 2>/dev/null)
        echo "Built: $OUTDIR/muslthreads ($SIZE bytes) [ET_DYN static-PIE musl]"
    else
        echo "muslthreads build failed!"
    fi
    echo "Building musleventfd (REAL static-PIE musl libc -- eventfd + pipe event-loop primitives)..."
    "$ZIG" cc -target x86_64-linux-musl -fPIE -pie -O2 -o "$OUTDIR/musleventfd" musleventfd.c
    if [ $? -eq 0 ]; then
        SIZE=$(stat -f%z "$OUTDIR/musleventfd" 2>/dev/null || stat -c%s "$OUTDIR/musleventfd" 2>/dev/null)
        echo "Built: $OUTDIR/musleventfd ($SIZE bytes) [ET_DYN static-PIE musl]"
    else
        echo "musleventfd build failed!"
    fi
    echo "Building muslepoll (REAL static-PIE musl libc -- epoll readiness, libuv-style loop step)..."
    "$ZIG" cc -target x86_64-linux-musl -fPIE -pie -O2 -o "$OUTDIR/muslepoll" muslepoll.c
    if [ $? -eq 0 ]; then
        SIZE=$(stat -f%z "$OUTDIR/muslepoll" 2>/dev/null || stat -c%s "$OUTDIR/muslepoll" 2>/dev/null)
        echo "Built: $OUTDIR/muslepoll ($SIZE bytes) [ET_DYN static-PIE musl]"
    else
        echo "muslepoll build failed!"
    fi
else
    echo "zig not found ($ZIG) -- skipping hellomusl/muslcat (real musl libc) builds"
fi
cp -f hello.txt "$OUTDIR/hello.txt" && echo "Staged data file: hello.txt"
