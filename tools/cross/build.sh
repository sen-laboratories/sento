#!/bin/sh
# SPDX-License-Identifier: MIT
# SPDX-FileCopyrightText: 2026 SEN Labs e.U.
#
# Cross-builds SEN: compiles and links on the Mac (container), adds resources, catalogs and attributes in the VM.
# usage: build.sh [sen-core] [shoji] [plugins] [plugin...]      (default: sen-core shoji plugins)
# Sources go from the Mac checkout to the scratch tree of the VM, the binaries into its bin folders. Package them there as
# after a native build: "./package.sh" in sen-core and shoji, "./package.sh <plugin>" in sensei.
# The repositories are the sibling folders of sento. Once before the first build: setup.sh.
# Settings: SEN_VM_PORT (2222), SEN_VM_USER (user), SEN_VM_HOST (localhost).
set -e
cd "$(dirname "$0")"
SEN=$(cd ../../.. && pwd)
PORT=${SEN_VM_PORT:-2222}
LOGIN=${SEN_VM_USER:-user}@${SEN_VM_HOST:-localhost}
SCRATCH=/Develop/scratch
# the release flags of sen-core/build.sh
CORE="OPTIMIZE=FULL SYMBOLS=FALSE DEBUGGER=FALSE"
TMP=$(mktemp -d)
trap 'rm -r "$TMP"' EXIT
vm() { ssh -p "$PORT" "$LOGIN" "$@" </dev/null; }

docker start haiku-cross >/dev/null
# headers and libraries are a copy of the VM's: take them again when its packages or its compiler changed
if [ "$(./sysroot.sh --stamp)" != "$(docker exec haiku-cross cat /work/sysroot.stamp 2>/dev/null)" ]; then
	echo "the packages of the VM changed: copying headers and libraries"
	./sysroot.sh
fi
want=$(vm 'gcc -dumpversion')
have=$(docker exec haiku-cross /work/haiku/generated/cross-tools-x86_64/bin/x86_64-unknown-haiku-gcc -dumpversion)
[ "${want%%.*}" = "${have%%.*}" ] || { echo "the VM has gcc $want, the cross compiler is $have: build it again (setup.sh)" >&2; exit 1; }

docker cp compile.sh haiku-cross:/work/compile.sh
# the headers of SEN change often and are not part of a package: take the ones that are installed in the VM
vm 'cd / && tar -cf - boot/home/config/non-packaged/develop/headers 2>/dev/null' | docker exec -i haiku-cross tar -xf - -C /work/sysroot

# sync <repository>: the Mac checkout to the container and to the VM
sync() {
	COPYFILE_DISABLE=1 tar -C "$SEN" -cf "$TMP/$1.tar" --exclude .git --exclude .DS_Store --exclude 'objects.*' --exclude bin --exclude generated --exclude package-build --exclude '*.hpkg' "$1"
	docker exec -i haiku-cross sh -c "rm -rf /work/$1 && tar -xf - -C /work 2>/dev/null" < "$TMP/$1.tar"
	ssh -p "$PORT" "$LOGIN" "mkdir -p $SCRATCH && tar -xf - -C $SCRATCH 2>/dev/null" < "$TMP/$1.tar"
}

# build <project folder> <name> <arguments of each make run...>
build() {
	dir=$1
	name=$2
	shift 2
	start=$(date +%s)
	: > "$TMP/$name.cmds"
	for args; do
		vm "cd $SCRATCH/$dir && make $args 2>/dev/null" >> "$TMP/$name.cmds" || return 1
	done
	binaries=$(sed -n -E 's/^(g\+\+|gcc|cc) -o "(\.\/)?bin\/([^"]*)".*/\3/p' "$TMP/$name.cmds")
	[ -n "$binaries" ] || return 1
	# no old binary may stay behind for package.sh when this build fails
	for b in $binaries; do
		vm "mkdir -p $SCRATCH/$dir/bin /tmp/crossbuild && rm -f $SCRATCH/$dir/bin/$b" || return 1
	done
	docker cp "$TMP/$name.cmds" haiku-cross:/work/$name.cmds || return 1
	docker exec haiku-cross sh /work/compile.sh /work/$dir /work/$name.cmds || return 1
	for b in $binaries; do
		docker cp "haiku-cross:/work/$dir/bin/$b" "$TMP/$b" || return 1
		scp -q -P "$PORT" "$TMP/$b" "$LOGIN":$SCRATCH/$dir/bin/ || return 1
	done
	# resources, type and catalogs
	scp -q -P "$PORT" "$TMP/$name.cmds" "$LOGIN":/tmp/crossbuild/ || return 1
	vm "cd $SCRATCH/$dir && chmod +x bin/* && grep -E '^(\[ -d |cat |rc |xres |mimeset |for )' /tmp/crossbuild/$name.cmds | sh -e" || return 1
}

plugins=""
synced=""
failed=""
[ $# -gt 0 ] || set -- sen-core shoji plugins
for target; do
	case $target in
	sen-core)
		sync sen-core
		build sen-core sen-core "-nB $CORE" "-f Makefile.settings -nB $CORE" "-f Makefile.access -nB $CORE" \
			"-f Makefile.accessaddon -nB $CORE" "-f Makefile.flow -nB $CORE" || failed="$failed $target"
		;;
	shoji)
		sync shoji
		build shoji shoji "-nB" "-n bindcatalogs" || failed="$failed $target"
		;;
	plugins)
		plugins="$plugins $(cd "$SEN/sensei/plugins" && ls */build.sh | cut -d/ -f1)"
		continue
		;;
	*)
		plugins="$plugins $target"
		continue
		;;
	esac
	case " $failed " in
	*" $target "*) echo "$target: FAILED" ;;
	*) echo "$target: built in $(($(date +%s) - start)) s" ;;
	esac
done

for p in $plugins; do
	if [ -z "$synced" ]; then
		sync sensei
		vm 'mkdir -p /tmp/crossbuild && ln -sf /bin/true /tmp/crossbuild/make'
		synced=yes
	fi
	# the plugin's own build.sh sets the attributes; its make does nothing here
	if build sensei/plugins/$p $p "-nB" && vm "cd $SCRATCH/sensei/plugins/$p && PATH=/tmp/crossbuild:\$PATH ./build.sh"; then
		echo "$p: built in $(($(date +%s) - start)) s"
	else
		echo "$p: FAILED"
		failed="$failed $p"
	fi
done
[ -z "$failed" ] || { echo "failed:$failed" >&2; exit 1; }
