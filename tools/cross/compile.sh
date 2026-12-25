#!/bin/sh
# SPDX-License-Identifier: MIT
# SPDX-FileCopyrightText: 2026 SEN Labs e.U.
#
# Runs in the container: the compile and link lines that "make -nB" prints in the VM, with the cross compiler and the sysroot.
# Object files are kept: a source is compiled again only when its command, the compiler or the content of a file that the
# compiler read for it (sources and headers, those of the sysroot too) has changed. Times do not count.
# usage: compile.sh <project dir> <commands file>      CLEAN=1: compile everything again
set -e
G=/work/haiku/generated/cross-tools-x86_64/bin/x86_64-unknown-haiku
R=/work/sysroot/boot

# compile.sh --object <command>: one compile line, run in the project folder
if [ "$1" = --object ]; then
	cmd=$2
	obj=${cmd##* -o \"}
	obj=${obj%%\"*}
	key="$TOOLS $cmd"
	if [ -f "$obj" ] && [ "$(cat "$obj.cmd" 2>/dev/null)" = "$key" ] && sha1sum --status -c "$obj.sum" 2>/dev/null; then
		exit 0
	fi
	rm -f "$obj" "$obj.sum" "$obj.cmd"
	# wait for a slot: not more compilers at once than cores, however many projects are built at the same time
	slot=0
	while :; do
		exec 9> "/tmp/compile.slot$slot"
		flock -n 9 && break
		slot=$(((slot + 1) % $(nproc)))
		[ $slot -ne 0 ] || sleep 0.2
	done
	sh -c "$cmd -MD -MF '$obj.deps'"
	printf '%s\n' "$key" > "$obj.cmd"
	# the checksums of all files that were read
	sed -e 's/\\$//' -e '1s/^[^:]*://' "$obj.deps" | tr -s ' ' '\n' | grep . | tr '\n' '\0' | xargs -0 sha1sum > "$obj.sum" || rm -f "$obj.sum"
	echo "$obj" >> cross.compiled
	exit 0
fi

export TOOLS="$(stat -c %Y $G-g++)"
cd "$1"
[ -z "$CLEAN" ] || rm -rf objects.*
rm -rf bin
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
	| sed -E "s#^g\+\+ #$G-g++ --sysroot=/work/sysroot #; s#^(gcc|cc) #$G-gcc --sysroot=/work/sysroot #; s#-isystem */boot/#-isystem$R/#g" > cross.compile
# (libgcc_s: the compiler of the VM links it by itself)
grep -E '^(g\+\+|gcc|cc) -o ' "$2" | sed -E "s#^(g\+\+|gcc|cc) #$G-gcc --sysroot=/work/sysroot $L #; s#-L/boot/#-L$R/#g; s#\$# -lgcc_s#" > cross.link
: > cross.compiled
tr '\n' '\0' < cross.compile | xargs -0 -r -P "$(nproc)" -n1 sh /work/compile.sh --object 2> cross.log || { grep -m10 -E 'error' cross.log; exit 1; }
sh -e cross.link
echo "$(wc -l < cross.compiled) of $(wc -l < cross.compile) files compiled"
