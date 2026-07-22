# Guardian Council r264

## Problem
PEER-LEAK after tidx isolation: accept runs on forked listen socket in client table.

## Vote
Store lgrp at listen; force accept onto listener fdgrp; detach cross-group client ends only.
