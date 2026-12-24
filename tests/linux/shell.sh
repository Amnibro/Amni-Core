#!/bin/bash
echo "1 $(yes | head -3 | wc -l)"
x=$(echo sub; seq 1 5 | tail -1); echo "2" $x
for i in 1 2 3 4 5 6 7 8 9 10 11 12 13 14; do echo $i | cat; done | wc -l
(sleep 1; echo bg) & wait; echo "4 waited $?"
sleep 30 & p=$!; kill $p; wait $p; echo "5 killed $?"
cat <<X | grep -c l
hello
world
X
bash -c 'exit 7'; echo "7 code $?"
ls /nonexist 2>/dev/null || echo "8 no"
env A=nine sh -c 'echo $A'
timeout 1 sleep 9; echo "10 t $?"; timeout 5 echo ok; env A=1 env B=2 sh -c "echo \$A\$B"
echo hi > /root/work/a; sed -i s/hi/ho/ /root/work/a; cat /root/work/a
dd if=/dev/zero bs=65536 count=64 2>/dev/null | wc -c
for i in $(seq 1 30); do /bin/busybox true; done; echo "13 loop"
"$(dirname "$0")/args.sh" a b
diff <(echo a) <(echo b) > /dev/null; echo "15 diff $?"
printf 'x\ny\n' | while read l; do echo -n "$l."; done; echo
echo "17 $(ls /bin | sort | tr '\n' ' ')"
head -c 7 /dev/zero | od -An -tx1 | tr -d ' '; echo "p1"
echo "p2 $(printf abc | tr -d b)"
echo "p3 $(printf abc | od -An -tx1)"
echo "p4 $(printf abc | od -An -tx1 | tr -d ' ')"
echo "p5 $(printf 'a b c' | cat | tr -d ' ')"
echo "p6 $(printf 'a b c' | tr -d ' ' | cat) $(echo two | cat | cat)"
(sleep 1; echo late) | cat
(sleep 1; echo later) | od -c
(sleep 1; printf "a\nb\n") | grep b
read -t 1 x < <(sleep 3); echo "rt $?"
echo "s $( (sleep 1; echo sub) | sort | tr a-z A-Z)"
echo "a $(head -c 14 /dev/urandom | wc -c) $(head -c 7 /dev/zero | od -An -tx1 | tr -d ' ')"
echo x > /dev/full || echo "b full"
echo piped | cat /dev/stdin; echo fd | cat /proc/self/fd/0
[ -p /dev/fd/0 ] < <(echo) && echo "c pipe"
a=$(head -c 8 /dev/urandom | od -An -tx1); b=$(head -c 8 /dev/urandom | od -An -tx1); [ "$a" != "$b" ] && echo "d differ"
mkdir -p /root/work/d && cd /root/work/d && pwd && touch q w && ls | wc -l && rm q w && ls | wc -l
find /root/work -type f | sort | head -4
echo 'a b c' | awk '{print $2}' | xargs echo x
tar cf - -C /bin t1.sh | tar tf -
time sleep 1
trap 'echo "trap ok"' EXIT
set -o pipefail; false | true; echo "e $?"
(cd / && ls -d bin); pwd
wc -c < "$(dirname "$0")/args.sh"
