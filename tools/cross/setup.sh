#!/bin/sh
# SPDX-License-Identifier: MIT
# SPDX-FileCopyrightText: 2026 SEN Labs e.U.
#
# Once: a container "haiku-cross" (OrbStack/Docker) with the Haiku cross compiler for x86_64, then the sysroot from the VM.
# Downloads Debian build packages and shallow clones of haiku/buildtools and haiku/haiku.
set -e
cd "$(dirname "$0")"
docker volume create haiku-cross >/dev/null
docker run -d --name haiku-cross -v haiku-cross:/work debian:trixie sleep infinity >/dev/null
docker exec haiku-cross sh -c 'apt-get update -qq && DEBIAN_FRONTEND=noninteractive apt-get install -y -qq --no-install-recommends \
	git ca-certificates build-essential nasm bison flex gawk texinfo autoconf automake libtool wget unzip zip xorriso mtools python3 \
	zlib1g-dev libzstd-dev libattr1-dev file bc rsync > /work/apt.log'
docker exec haiku-cross sh -c 'cd /work && git clone -q --depth 1 https://github.com/haiku/buildtools.git && git clone -q --depth 1 https://github.com/haiku/haiku.git'
docker exec haiku-cross sh -c 'mkdir -p /work/haiku/generated && cd /work/haiku/generated && ../configure -j$(nproc) --cross-tools-source ../../buildtools --build-cross-tools x86_64 > /work/cross-tools.log 2>&1'
./sysroot.sh
