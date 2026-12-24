#!/bin/bash
rm -rf /tmp/pin; mkdir -p /tmp/pin; exec 9< /tmp/pin
mkdir /proc/self/fd/9/in; echo "made $?"
echo hi > /proc/self/fd/9/in/f; cat /tmp/pin/in/f; ls -l /proc/self/fd/9/in | wc -l
readlink /proc/self/fd/9; readlink /dev/fd/9
mv /proc/self/fd/9/in/f /proc/self/fd/9/g; cat /dev/fd/9/g; ls /proc/self/fd/9/
rm -r /proc/self/fd/9/in; ls /tmp/pin | wc -l
touch /tmp/pin/g/x 2> /dev/null; echo "file as folder $?"
mkdir /tmp/pin/g/x 2> /dev/null; echo "file as folder $?"
cat /tmp/pin/g/x 2> /dev/null; echo "file as folder $?"
mkdir /proc/self/fd/9 2> /dev/null; echo "exists $?"
cd /proc/self/fd/9/; pwd -P; cd /; exec 9<&-
ls /proc/self/fd/9/ > /dev/null 2>&1; echo "closed $?"
rm -rf /tmp/pin; [ -e /tmp/pin ]; echo "gone $?"
