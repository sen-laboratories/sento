#!/bin/sh
# SPDX-License-Identifier: MIT
# SPDX-FileCopyrightText: 2026 SEN Labs e.U.
#
# Cross-builds SEN: compiles and links on the Mac (container), adds resources, catalogs and attributes in the VM.
# usage: build.sh [--clean] [sen-core] [shoji] [plugins] [plugin...]      (default: sen-core shoji plugins)
# Sources go from the Mac checkout to the scratch tree of the VM, the binaries into its bin folders. Package them there as
# after a native build: "./package.sh" in sen-core and shoji, "./package.sh <plugin>" in sensei.
# The repositories are the sibling folders of sento. Once before the first build: setup.sh.
# Several projects are built at the same time, and the object files stay in the container (--clean: compile everything).
# Settings: SEN_VM_PORT (2222), SEN_VM_USER (user), SEN_VM_HOST (localhost), SEN_CROSS_JOBS (projects at once, 4).
set -e
cd "$(dirname "$0")"
SEN=$(cd ../../.. && pwd)
PORT=${SEN_VM_PORT:-2222}
LOGIN=${SEN_VM_USER:-user}@${SEN_VM_HOST:-localhost}
SCRATCH=/Develop/scratch
# the release flags of sen-core/build.sh
CORE="OPTIMIZE=FULL SYMBOLS=FALSE DEBUGGER=FALSE"
JOBS=${SEN_CROSS_JOBS:-4}
# A connection to the VM is dropped now and then when several are opened at once: give up on a dead one after a while and try
# again (ssh and scp end with 255 then). Do not share one connection (ControlMaster) instead: the server of Haiku stops
# answering the sessions of a shared one.
LIMITS="-o ConnectTimeout=20 -o ServerAliveInterval=5 -o ServerAliveCountMax=6"
retry() {
	try=1
	while :; do
		rc=0
		"$@" || rc=$?
		if [ $rc != 255 ] || [ $try = 3 ]; then
			return $rc
		fi
		echo "the connection to the VM failed, trying again" >&2
		sleep $try
		try=$((try + 1))
	done
}
# (the output only of the try that worked)
vm_once() {
	out=$(mktemp "$TMP/out.XXXXXX")
	rc=0
	ssh $LIMITS -p "$PORT" "$LOGIN" "$@" </dev/null > "$out" || rc=$?
	[ $rc != 0 ] || cat "$out"
	rm "$out"
	return $rc
}
vm() { retry vm_once "$@"; }
copy() { retry scp -q $LIMITS -P "$PORT" "$1" "$LOGIN":"$2"; }
# (reads the archive again at each try)
unpack() { ssh $LIMITS -p "$PORT" "$LOGIN" "mkdir -p $SCRATCH && tar -xf - -C $SCRATCH 2>/dev/null" < "$1"; }

# sync <repository>: the Mac checkout to the container and to the VM
sync() {
	COPYFILE_DISABLE=1 tar -C "$SEN" -cf "$TMP/$1.tar" --exclude .git --exclude .DS_Store --exclude 'objects.*' --exclude bin --exclude generated --exclude package-build --exclude '*.hpkg' "$1"
	# the objects stay, everything else is replaced (so that a file that was deleted on the Mac goes too)
	docker exec -i haiku-cross sh -c "mkdir -p /work/$1 && find /work/$1 -name 'objects.*' -prune -o \( -type f -o -type l \) -exec rm -f {} + && tar -xf - -C /work 2>/dev/null" < "$TMP/$1.tar"
	retry unpack "$TMP/$1.tar"
}

# build <project folder> <name> <arguments of each make run...>
build() {
	dir=$1
	name=$2
	shift 2
	: > "$TMP/$name.cmds"
	for args; do
		# DEPENDS=: without the dependency files of make, which compile.sh has no use for. Making them is slow, and after an
		# edit make repeats it until the clock of the VM (often behind the Mac's) has passed the time of the changed file.
		vm "cd $SCRATCH/$dir && make DEPENDS= $args 2>/dev/null" >> "$TMP/$name.cmds" || return 1
	done
	binaries=$(sed -n -E 's/^(g\+\+|gcc|cc) -o "(\.\/)?bin\/([^"]*)".*/\3/p' "$TMP/$name.cmds")
	[ -n "$binaries" ] || return 1
	# no old binary may stay behind for package.sh when this build fails
	for b in $binaries; do
		vm "mkdir -p $SCRATCH/$dir/bin /tmp/crossbuild && rm -f $SCRATCH/$dir/bin/$b" || return 1
	done
	docker cp "$TMP/$name.cmds" haiku-cross:/work/$name.cmds || return 1
	docker exec -e CLEAN="$CLEAN" haiku-cross sh /work/compile.sh /work/$dir /work/$name.cmds || return 1
	mkdir -p "$TMP/$name"
	for b in $binaries; do
		docker cp "haiku-cross:/work/$dir/bin/$b" "$TMP/$name/$b" || return 1
		copy "$TMP/$name/$b" $SCRATCH/$dir/bin/ || return 1
	done
	# resources, type and catalogs
	copy "$TMP/$name.cmds" /tmp/crossbuild/ || return 1
	vm "cd $SCRATCH/$dir && chmod +x bin/* && grep -E '^(\[ -d |cat |rc |xres |mimeset |for )' /tmp/crossbuild/$name.cmds | sh -e" || return 1
}

# project <name>: one of the things that are built side by side
project() {
	case $1 in
	sen-core)
		build sen-core sen-core "-nB $CORE" "-f Makefile.settings -nB $CORE" "-f Makefile.access -nB $CORE" \
			"-f Makefile.accessaddon -nB $CORE" "-f Makefile.flow -nB $CORE"
		;;
	shoji)
		build shoji shoji "-nB" "-n bindcatalogs"
		;;
	*)
		# the plugin's own build.sh sets the attributes; its make does nothing here
		build sensei/plugins/$1 $1 "-nB" && vm "cd $SCRATCH/sensei/plugins/$1 && PATH=/tmp/crossbuild:\$PATH ./build.sh"
		;;
	esac
}

# build.sh --project <name>: called by the build below, once for each project
if [ "$1" = --project ]; then
	start=$(date +%s)
	if project "$2" > "$TMP/$2.log" 2>&1; then
		grep -v 'files compiled' "$TMP/$2.log" || true
		echo "$2: built in $(($(date +%s) - start)) s, $(grep 'files compiled' "$TMP/$2.log")"
	else
		cat "$TMP/$2.log"
		echo "$2: FAILED"
		exit 1
	fi
	exit 0
fi

total=$(date +%s)
CLEAN=""
if [ "$1" = --clean ]; then
	CLEAN=1
	shift
fi
export CLEAN
export TMP=$(mktemp -d)
trap 'rm -r "$TMP"' EXIT

docker start haiku-cross >/dev/null
# (first: without an answer of the VM the script ends here, before it would take the headers for outdated)
want=$(vm 'gcc -dumpversion')
# headers and libraries are a copy of the VM's: take them again when its packages or its compiler changed
if [ "$(./sysroot.sh --stamp)" != "$(docker exec haiku-cross cat /work/sysroot.stamp 2>/dev/null)" ]; then
	echo "the packages of the VM changed: copying headers and libraries"
	./sysroot.sh
fi
have=$(docker exec haiku-cross /work/haiku/generated/cross-tools-x86_64/bin/x86_64-unknown-haiku-gcc -dumpversion)
[ "${want%%.*}" = "${have%%.*}" ] || { echo "the VM has gcc $want, the cross compiler is $have: build it again (setup.sh)" >&2; exit 1; }

docker cp compile.sh haiku-cross:/work/compile.sh
# the headers of SEN change often and are not part of a package: take the ones that are installed in the VM
vm 'cd / && tar -cf - boot/home/config/non-packaged/develop/headers 2>/dev/null' | docker exec -i haiku-cross tar -xf - -C /work/sysroot

projects=""
[ $# -gt 0 ] || set -- sen-core shoji plugins
for target; do
	case $target in
	plugins) projects="$projects $(cd "$SEN/sensei/plugins" && ls */build.sh | cut -d/ -f1)" ;;
	*) projects="$projects $target" ;;
	esac
done
# the sources, each repository once
synced=""
for p in $projects; do
	case $p in
	sen-core | shoji) repo=$p ;;
	*) repo=sensei ;;
	esac
	case " $synced " in
	*" $repo "*) continue ;;
	esac
	sync $repo
	synced="$synced $repo"
done
vm 'mkdir -p /tmp/crossbuild && ln -sf /bin/true /tmp/crossbuild/make'

status=0
printf '%s\n' $projects | xargs -P "$JOBS" -n 1 sh ./build.sh --project || status=1
echo "total: $(($(date +%s) - total)) s"
[ $status = 0 ] || { echo "some projects failed, see above" >&2; exit 1; }
