#!/bin/bash
echo "id $$"
mkdir -p /tmp/swap
(sleep 1; echo late) &
exec /bin/busybox sh -c "echo one \$\$; sleep 2; exit 7"
