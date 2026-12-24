#!/bin/sh
# SPDX-License-Identifier: MIT
# SPDX-FileCopyrightText: 2026 SEN Labs e.U.
#
# Copies headers and libraries of the VM into the container: what the cross compiler builds and links against (the
# sysroot). It is a snapshot; build.sh takes it again by itself when the packages or the compiler of the VM changed.
#   sysroot.sh           copy now (also after installing something outside of pkgman, which build.sh cannot see)
#   sysroot.sh --stamp   print the fingerprint of what the VM has
set -e
vm() { ssh -p "${SEN_VM_PORT:-2222}" "${SEN_VM_USER:-user}@${SEN_VM_HOST:-localhost}" "$@" </dev/null; }
# the installed packages without SEN's own ones (they change with every release and bring no headers), and the compiler
stamp() {
	vm 'gcc -dumpversion; ls /boot/system/packages /boot/home/config/packages | grep "\.hpkg$" | grep -vE "^(sen_|shoji-|akita-|basho-)"' | cksum
}
if [ "$1" = --stamp ]; then
	stamp
	exit
fi
docker start haiku-cross >/dev/null
now=$(stamp)
vm 'cd / && D=""; for d in boot/system/develop/headers boot/system/develop/lib boot/system/lib boot/system/non-packaged/develop boot/system/non-packaged/lib boot/home/config/develop boot/home/config/lib boot/home/config/non-packaged/develop boot/home/config/non-packaged/lib; do [ -d $d ] && D="$D $d"; done; tar -cf - --exclude="libLLVM*" --exclude="libclang*" --exclude="liblld*" --exclude="libWebKit*" --exclude="libJavaScriptCore*" --exclude="lib/python*" --exclude="lib/perl5" $D 2>/dev/null' \
	| docker exec -i haiku-cross sh -c 'rm -rf /work/sysroot /work/sysroot.stamp; mkdir -p /work/sysroot && tar -xf - -C /work/sysroot && du -sh /work/sysroot'
docker exec -i haiku-cross sh -c 'cat > /work/sysroot.stamp' <<EOF
$now
EOF
