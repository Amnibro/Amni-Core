#!/bin/bash
hog(){ while :; do seq 1 400 > /dev/null; done; }
hog &
echo "type away"
n=0
while [ $n -lt 7 ] && read -r l; do n=$((n+1)); echo "[$l]"; done
echo "lines $n"
