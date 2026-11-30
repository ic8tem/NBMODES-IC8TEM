#!/bin/bash
# $1 lista file, $2 output
while read f; do echo "#FILE $(basename $f)"; /home/claude/nbm-base/build/jt9 -8 -d 3 "$f" | grep "~"; done < $1 > $2
