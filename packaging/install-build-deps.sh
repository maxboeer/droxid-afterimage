#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-or-later
#
# Installs the packages needed to build Droxid Afterimage, for the distribution
# this runs on. This file is the one place that lists them: the CI workflows
# call it, and so can you.
#
#   packaging/install-build-deps.sh             build dependencies
#   packaging/install-build-deps.sh --runtime   also what the program needs at
#                                               run time (the tests start the
#                                               QML scene, so CI needs these)
#   packaging/install-build-deps.sh --print     only print the package names
#
# The runtime lists of the .deb and .rpm packages are separate (see
# packaging/cpack/dependencies.cmake); this script lists what a build tree
# needs, which is a superset.
set -eu

runtime=0
print_only=0
for arg in "$@"; do
    case $arg in
        --runtime) runtime=1 ;;
        --print) print_only=1 ;;
        -h|--help) sed -n '3,14p' "$0" | sed 's/^# \{0,1\}//'; exit 0 ;;
        *) echo "install-build-deps.sh: unknown option '$arg'" >&2; exit 2 ;;
    esac
done

if [ ! -r /etc/os-release ]; then
    echo "install-build-deps.sh: /etc/os-release not found, cannot tell the distribution" >&2
    exit 1
fi
# shellcheck disable=SC1091
. /etc/os-release
distro=${ID:-unknown}
version=${VERSION_ID:-}

sudo=
if [ "$(id -u)" -ne 0 ]; then
    if command -v sudo >/dev/null 2>&1; then
        sudo=sudo
    else
        echo "install-build-deps.sh: not root and sudo is not installed" >&2
        exit 1
    fi
fi

unsupported() {
    echo "install-build-deps.sh: $1" >&2
    echo "Droxid Afterimage needs Qt 6.8 or newer. Install the equivalents of the packages" >&2
    echo "listed in this script by hand, or use the Flatpak." >&2
    exit 1
}

# Package lists: build, then run-time. Optional libraries (layer-shell,
# KGlobalAccel, wayland-client) are included wherever the distribution's
# version is new enough to use.
case $distro in
    arch)
        build="base-devel cmake ninja pkgconf qt6-base qt6-declarative qt6-multimedia
            qt6-websockets qt6-wayland wayland layer-shell-qt kglobalaccel"
        run="qt6-svg qt6-wayland qt6-multimedia-ffmpeg"
        install="pacman -Syu --needed --noconfirm"
        ;;
    debian|ubuntu)
        case "$distro:$version" in
            debian:13|ubuntu:25.*|ubuntu:26.*) ;;
            debian:*|ubuntu:*) unsupported "$PRETTY_NAME has a Qt older than 6.8" ;;
        esac
        build="g++ dpkg-dev file cmake ninja-build pkg-config extra-cmake-modules qt6-base-dev
            qt6-declarative-dev qt6-declarative-dev-tools qt6-multimedia-dev
            qt6-websockets-dev libwayland-dev liblayershellqtinterface-dev
            libkf6globalaccel-dev"
        run="qml6-module-qtquick qml6-module-qtquick-controls qml6-module-qtquick-layouts
            qml6-module-qtquick-dialogs qml6-module-qtquick-effects
            qml6-module-qtquick-shapes qml6-module-qtquick-templates
            qml6-module-qtquick-window qml6-module-qtmultimedia
            qt6-svg-plugins qt6-wayland layer-shell-qt"
        install="env DEBIAN_FRONTEND=noninteractive apt-get install -y --no-install-recommends"
        refresh="apt-get update"
        ;;
    fedora)
        build="gcc-c++ rpm-build cmake ninja-build pkgconf-pkg-config qt6-qtbase-devel
            qt6-qtdeclarative-devel qt6-qtmultimedia-devel qt6-qtwebsockets-devel
            wayland-devel layer-shell-qt-devel kf6-kglobalaccel-devel"
        run="qt6-qtdeclarative qt6-qtmultimedia qt6-qtsvg qt6-qtwayland layer-shell-qt"
        install="dnf install -y"
        ;;
    opensuse-tumbleweed)
        build="gcc-c++ rpm-build cmake ninja pkgconf-pkg-config qt6-base-devel
            qt6-declarative-devel qt6-multimedia-devel qt6-websockets-devel
            wayland-devel layer-shell-qt6-devel kf6-kglobalaccel-devel"
        run="qt6-declarative-imports qt6-multimedia-imports libQt6Svg6 qt6-wayland layer-shell-qt6"
        install="zypper --non-interactive install --no-recommends"
        ;;
    *)
        unsupported "unknown distribution '$distro' (supported: Arch, Debian 13, Ubuntu 25.04 and newer, Fedora, openSUSE Tumbleweed)"
        ;;
esac

packages=$build
[ "$runtime" -eq 1 ] && packages="$packages $run"
# Collapse the line breaks of the lists above.
packages=$(echo $packages)

if [ "$print_only" -eq 1 ]; then
    echo "$packages"
    exit 0
fi

echo "Installing for $PRETTY_NAME: $packages"
[ -n "${refresh:-}" ] && $sudo $refresh
# shellcheck disable=SC2086
$sudo $install $packages
