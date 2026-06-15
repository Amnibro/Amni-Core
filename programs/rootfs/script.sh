echo SH_START
for i in a b c; do echo LOOP_$i; done
echo PIPED | cat
echo SH_DONE
