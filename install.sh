#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-or-later
#
# Builds Droxid Afterimage from this source tree and installs it. For
# distributions without a ready-made package; see README.md for those.

set -eu

PACKAGE=droxid-afterimage
SOURCE_DIR=$(CDPATH='' cd -- "$(dirname -- "$0")" && pwd)

prefix=/usr/local
install_deps=yes
action=install

usage() {
    cat <<EOF
Usage: ./install.sh [options]

Builds Droxid Afterimage and installs it.

  --user          Install for the current user only, into ~/.local (no root needed
                  for the installation itself)
  --prefix DIR    Install into DIR instead of /usr/local
  --no-deps       Do not install build and runtime dependencies with the system's
                  package manager
  --uninstall     Remove a previous installation from the chosen prefix
  -h, --help      Show this help

Root rights are requested through sudo (or doas) only for the steps that need
them: installing dependencies, and writing into a prefix you can not write to.
EOF
}

die() {
    printf 'install.sh: %s\n' "$*" >&2
    exit 1
}

while [ $# -gt 0 ]; do
    case "$1" in
        --user) prefix="$HOME/.local" ;;
        --prefix)
            [ $# -ge 2 ] || die "--prefix needs a directory"
            prefix=$2
            shift
            ;;
        --prefix=*) prefix=${1#--prefix=} ;;
        --no-deps) install_deps=no ;;
        --uninstall) action=uninstall ;;
        -h | --help)
            usage
            exit 0
            ;;
        *) die "unknown option: $1 (see --help)" ;;
    esac
    shift
done

case "$prefix" in
    /*) ;;
    *) die "the prefix must be an absolute path: $prefix" ;;
esac

# Runs a command as root, asking for the rights only if we lack them.
as_root() {
    if [ "$(id -u)" -eq 0 ]; then
        "$@"
    elif command -v sudo >/dev/null 2>&1; then
        sudo "$@"
    elif command -v doas >/dev/null 2>&1; then
        doas "$@"
    else
        die "root rights are needed for: $* (neither sudo nor doas is available)"
    fi
}

# True if the current user can create files below the prefix.
prefix_writable() {
    dir=$prefix
    while [ ! -e "$dir" ]; do
        dir=$(dirname -- "$dir")
    done
    [ -w "$dir" ]
}

# Runs a command that writes into the prefix, as root only if necessary.
in_prefix() {
    if prefix_writable; then
        "$@"
    else
        as_root "$@"
    fi
}

manifest="$prefix/share/$PACKAGE/install_manifest.txt"

refresh_caches() {
    # Menus and icon themes are cached; without this the new entry may only
    # show up after the next login.
    if command -v update-desktop-database >/dev/null 2>&1; then
        in_prefix update-desktop-database -q "$prefix/share/applications" 2>/dev/null || true
    fi
    if command -v gtk-update-icon-cache >/dev/null 2>&1; then
        in_prefix gtk-update-icon-cache -q -t -f "$prefix/share/icons/hicolor" 2>/dev/null || true
    fi
}

do_uninstall() {
    [ -f "$manifest" ] || die "nothing to uninstall: $manifest does not exist"
    while IFS= read -r file; do
        [ -n "$file" ] || continue
        # Only ever remove files below the prefix, whatever the manifest says.
        case "$file" in
            "$prefix"/*) in_prefix rm -f -- "$file" ;;
            *) printf 'skipping %s (outside %s)\n' "$file" "$prefix" >&2 ;;
        esac
    done <"$manifest"
    in_prefix rm -f -- "$manifest"
    in_prefix rmdir -- "$prefix/share/$PACKAGE" 2>/dev/null || true
    refresh_caches
    printf 'Droxid Afterimage was removed from %s.\n' "$prefix"
    printf 'Your settings in ~/.config/droxid-afterimage were kept.\n'
}

do_install() {
    [ -f "$SOURCE_DIR/CMakeLists.txt" ] || die "run this script from the source tree it came with"

    if [ "$install_deps" = yes ]; then
        printf '==> Installing dependencies\n'
        sh "$SOURCE_DIR/packaging/install-build-deps.sh" --runtime
    fi
    command -v cmake >/dev/null 2>&1 || die "cmake is not installed (run without --no-deps, or install the dependencies yourself)"

    build_dir=$(mktemp -d "${TMPDIR:-/tmp}/$PACKAGE-build.XXXXXX")
    trap 'rm -rf -- "$build_dir"' EXIT INT TERM

    generator=
    if command -v ninja >/dev/null 2>&1; then
        generator="-GNinja"
    fi

    printf '==> Building\n'
    # shellcheck disable=SC2086 # the generator option is deliberately optional
    cmake -S "$SOURCE_DIR" -B "$build_dir" $generator \
        -DCMAKE_BUILD_TYPE=Release \
        -DCMAKE_INSTALL_PREFIX="$prefix"
    cmake --build "$build_dir" --parallel

    printf '==> Installing into %s\n' "$prefix"
    in_prefix cmake --install "$build_dir" --strip
    # Kept so that --uninstall knows exactly what was installed.
    in_prefix mkdir -p -- "$prefix/share/$PACKAGE"
    in_prefix cp -- "$build_dir/install_manifest.txt" "$manifest"
    refresh_caches

    printf '\nDroxid Afterimage is installed. Start it from the application menu or with:\n\n    droxid-afterimage\n\n'
    case ":$PATH:" in
        *":$prefix/bin:"*) ;;
        *) printf 'Note: %s/bin is not in your PATH; use the full path or add it.\n\n' "$prefix" ;;
    esac
    printf 'To remove it again: %s/install.sh --uninstall' "$SOURCE_DIR"
    [ "$prefix" = /usr/local ] || printf ' --prefix %s' "$prefix"
    printf '\n'
}

"do_$action"
