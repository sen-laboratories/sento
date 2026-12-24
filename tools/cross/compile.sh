#!/bin/sh
# SPDX-License-Identifier: MIT
# SPDX-FileCopyrightText: 2026 SEN Labs e.U.
#
# Runs in the container: the compile and link lines that "make -nB" prints in the VM, with the cross compiler and the sysroot.
# usage: compile.sh <project dir> <commands file>
set -e
G=/work/haiku/generated/cross-tools-x86_64/bin/x86_64-unknown-haiku
R=/work/sysroot/boot
cd "$1"
rm -rf objects.* bin
# the object folders that the compile lines write into
sed -n -E 's/.* -o "(objects[^"]*)\/[^"\/]*\.o".*/\1/p' "$2" | sort -u | while read -r obj; do mkdir -p "$obj"; done
mkdir -p bin
# the folders that the compiler of the VM searches by itself (BELIBRARIES)
L=""
for d in home/config/non-packaged/develop/lib home/config/non-packaged/lib home/config/develop/lib home/config/lib \
	system/non-packaged/develop/lib system/non-packaged/lib system/develop/lib system/lib; do
	L="$L -L$R/$d -Wl,-rpath-link,$R/$d"
done
# One line per object: several makefiles of one folder share objects, and make builds such an object only once (the first wins).
grep -E '^(g\+\+|gcc|cc) -c ' "$2" | awk -F'-o "' '!seen[$NF]++' \
	| sed -E "s#^g\+\+ #$G-g++ --sysroot=/work/sysroot #; s#^(gcc|cc) #$G-gcc --sysroot=/work/sysroot #; s#-isystem */boot/#-isystem$R/#g" > /tmp/compile
# (libgcc_s: the compiler of the VM links it by itself)
grep -E '^(g\+\+|gcc|cc) -o ' "$2" | sed -E "s#^(g\+\+|gcc|cc) #$G-gcc --sysroot=/work/sysroot $L #; s#-L/boot/#-L$R/#g; s#\$# -lgcc_s#" > /tmp/link
tr '\n' '\0' < /tmp/compile | xargs -0 -P "$(nproc)" -I{} sh -c '{}' 2> /tmp/compile.log || { grep -m10 -E 'error' /tmp/compile.log; exit 1; }
sh -e /tmp/link
