#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-or-later
#
# Builds, tests and packages the program in a clean container, the way the
# release workflow does, and leaves the .deb or .rpm in ./dist.
#
#   packaging/containers/build-package.sh debian:13
#   packaging/containers/build-package.sh ubuntu:26.04
#   packaging/containers/build-package.sh fedora:44
#   packaging/containers/build-package.sh opensuse/tumbleweed
#
# The source tree is mounted read-only and copied inside, so no build files
# end up in it. Set ENGINE=docker to use Docker instead of Podman.
set -eu

[ $# -eq 1 ] || { echo "usage: $0 IMAGE" >&2; exit 2; }
image=$1
engine=${ENGINE:-podman}
root=$(cd "$(dirname "$0")/../.." && pwd)
mkdir -p "$root/dist"

case $image in
    debian:*|ubuntu:*) generator=DEB; pattern='*.deb' ;;
    fedora:*|opensuse/*) generator=RPM; pattern='*.rpm' ;;
    *) echo "$0: no package format known for $image" >&2; exit 2 ;;
esac

# A bind mount keeps the host's user and SELinux labels out of the way.
"$engine" run --rm -v "$root:/src:ro,z" -v "$root/dist:/dist:z" "$image" sh -eu -c "
    mkdir /w && cd /src && tar --exclude=./build --exclude=./dist --exclude=./.git -cf - . | tar -C /w -xf -
    cd /w
    sh packaging/install-build-deps.sh --runtime
    cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_INSTALL_PREFIX=/usr -DBUILD_TESTING=ON
    cmake --build build
    ctest --test-dir build --output-on-failure
    cd build && cpack -G $generator
    cp $pattern /dist/
"
ls -l "$root/dist"
