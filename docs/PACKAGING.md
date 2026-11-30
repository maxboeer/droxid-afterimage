# Packaging and releases

How Droxid Afterimage is packaged, how to build each package yourself, and how a
release is made. Everything lives under [`packaging/`](../packaging) and in
[`.github/workflows/`](../.github/workflows).

## Names

| What | Name |
|---|---|
| Package | `droxid-afterimage` |
| Executable | `droxid-afterimage` |
| Application ID (desktop entry, icon, AppStream, D-Bus, Flatpak) | `io.github.maxboeer.droxid_afterimage` |
| Settings | `~/.config/droxid-afterimage/droxid-afterimage.conf` |

The application ID is defined once, as `AFTERIMAGE_APP_ID` in `CMakeLists.txt`. The
files in `data/` carry it in their names and have to be renamed with it.

## What gets installed

`cmake --install` installs the executable, the desktop entry, the AppStream
metadata, the icon and the licence. There are no libraries, plugins or data
files; the QML and the injected script are compiled into the executable.

## Dependencies

`packaging/install-build-deps.sh` is the single list of build and runtime
dependencies per distribution. The CI workflows, `install.sh` and people use
it:

    packaging/install-build-deps.sh             # what is needed to build
    packaging/install-build-deps.sh --runtime   # also what is needed to run

Qt 6.8 is the minimum. Distributions with an older Qt are served by the
Flatpak.

## Flatpak

Manifest: `packaging/flatpak/io.github.maxboeer.droxid_afterimage.yml`. It
builds against the KDE runtime and builds LayerShellQt as a module, because the
runtime does not ship it.

Build and install for your user (needs `org.kde.Sdk` of the runtime version
named in the manifest, and `flatpak-builder` or `org.flatpak.Builder`):

    flatpak run org.flatpak.Builder --user --install --force-clean build-flatpak \
        packaging/flatpak/io.github.maxboeer.droxid_afterimage.yml

A single-file bundle, as attached to releases:

    flatpak run org.flatpak.Builder --force-clean --repo=build-flatpak-repo build-flatpak \
        packaging/flatpak/io.github.maxboeer.droxid_afterimage.yml
    flatpak build-bundle --runtime-repo=https://flathub.org/repo/flathub.flatpakrepo \
        build-flatpak-repo droxid-afterimage.flatpak io.github.maxboeer.droxid_afterimage

Run the builder from the repository root: `org.flatpak.Builder` is itself
sandboxed and cannot see `/tmp`, so the build and state directories have to be
somewhere under your home directory. `build-flatpak*` and `.flatpak-builder`
are ignored by git.

What the sandbox is allowed, and why, is commented in the manifest. Things that
behave differently inside the sandbox are handled in `afterimage::appinfo`
(`src/core/AppInfo.cpp`): the host's configuration directory, the command that
starts the program (`flatpak run …`, used for the autostart entry and in help
texts), and the detection of a Discord that is installed on the host.

When updating: `runtime-version` and the LayerShellQt version go together.
LayerShellQt uses private Qt Wayland API and names the minimum Qt version in
its `CMakeLists.txt`; pick the newest LayerShellQt release whose minimum is not
above the runtime's Qt, and update the `sha256`.

Flathub: the manifest builds from the checked-out tree (`type: dir`). A Flathub
submission needs a `type: git` source with a tag and commit instead, and
Flathub's reviewers decide whether an application that modifies another
application is acceptable there.

## Arch Linux

`packaging/arch/PKGBUILD` builds a tagged release and is published in the AUR
as [`droxid-afterimage`](https://aur.archlinux.org/packages/droxid-afterimage).
`PKGBUILD-git` builds the latest commit and is not in the AUR:

    cd packaging/arch && cp PKGBUILD-git PKGBUILD && makepkg -si

Both run the tests in `check()`. The AUR asks for package sources under the
0BSD licence, so the two PKGBUILDs are 0BSD (`packaging/arch/LICENSE`); the
program itself stays under the GPL.

The AUR repository holds `PKGBUILD`, `LICENSE` and the generated `.SRCINFO`.
To update it after a release, from an account that maintains the package:

    git clone ssh://aur@aur.archlinux.org/droxid-afterimage.git aur-droxid-afterimage
    cd aur-droxid-afterimage
    cp ../packaging/arch/PKGBUILD ../packaging/arch/LICENSE .
    # set pkgver, reset pkgrel to 1, then:
    updpkgsums
    makepkg -f                       # builds and runs the tests
    namcap PKGBUILD ./*.pkg.tar.zst
    makepkg --printsrcinfo > .SRCINFO
    git add PKGBUILD .SRCINFO LICENSE
    git commit -m "Update to <version>" && git push

Copy the updated `PKGBUILD` back to `packaging/arch/` so that both stay the
same. The checksum of a release tarball cannot be known before the tag exists,
which is why it is filled in afterwards. Read the
[AUR submission guidelines](https://wiki.archlinux.org/title/AUR_submission_guidelines)
before changing anything about how the package is published.

## Debian, Ubuntu, Fedora, openSUSE

The `.deb` and `.rpm` packages are made by CPack from the ordinary CMake build,
on the distribution they are for. The packaging block at the end of
`CMakeLists.txt` holds the metadata; `packaging/cpack/dependencies.cmake`
chooses the run-time dependencies for the distribution it is configured on
(read from `/etc/os-release`). Shared-library dependencies are detected
automatically; what is listed by hand are the things detection cannot see: the
QML modules, the SVG and Wayland plugins and the layer-shell integration
plugin.

Supported, each verified by building, running the tests, installing the
package in a fresh container and starting the program there:

| Distribution | Qt | LayerShellQt | Package |
|---|---|---|---|
| Debian 13 | 6.8 | 6.3 | `droxid-afterimage_<version>_debian13_amd64.deb` |
| Ubuntu 26.04 | 6.10 | 6.6 | `droxid-afterimage_<version>_ubuntu26.04_amd64.deb` |
| Fedora 43 | 6.10 | 6.7 | `droxid-afterimage-<version>-1.fedora43.x86_64.rpm` |
| Fedora 44 | 6.11 | 6.8 | `droxid-afterimage-<version>-1.fedora44.x86_64.rpm` |
| openSUSE Tumbleweed | 6.12 | 6.8 | `droxid-afterimage-<version>-1.tumbleweed.x86_64.rpm` |

Ubuntu 24.04 has Qt 6.4 and is not supported natively; the Flatpak covers it.

LayerShellQt before 6.6 lacks some setters. `CMakeLists.txt` checks for each
one and `LayerShellOverlayWindow.cpp` falls back to the equivalent `QWindow`
call. The fallbacks compile and the tests pass on those versions, but the
overlay has not been seen running on a real compositor with them.

To build a package the way the release workflow does, in a clean container
(Podman by default, `ENGINE=docker` for Docker); the result lands in `dist/`:

    packaging/containers/build-package.sh debian:13
    packaging/containers/build-package.sh fedora:44
    packaging/containers/build-package.sh opensuse/tumbleweed

By hand, on the target distribution:

    sh packaging/install-build-deps.sh --runtime
    cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release \
        -DCMAKE_INSTALL_PREFIX=/usr -DBUILD_TESTING=ON
    cmake --build build && ctest --test-dir build
    cd build && cpack -G DEB        # or: cpack -G RPM

Adding a distribution or release: add it to `install-build-deps.sh` and
`packaging/cpack/dependencies.cmake`, run `build-package.sh` for it, install
the result in a fresh container, and add the image to the matrices in both
workflows.

Known lint remarks that are intentional: lintian's
`initial-upload-closes-no-bugs` (only relevant for an upload to Debian itself)
and, on openSUSE, rpmlint's `explicit-lib-dependency libQt6Svg6` (the SVG image
plugin has no package of its own there).

## Any distribution: install.sh

[`install.sh`](../install.sh) builds from the source tree it is in and
installs into a prefix (`/usr/local`, or `~/.local` with `--user`). It installs
dependencies through `packaging/install-build-deps.sh` unless `--no-deps` is
given, asks for root rights only for the steps that need them, and records the
installed files in `<prefix>/share/droxid-afterimage/install_manifest.txt`
so that `--uninstall` removes exactly those.

## Continuous integration

- `ci.yml` runs on every push and pull request: it builds with tests and the
  manual test programs and runs `ctest`, in containers of Arch Linux, Debian
  13, Ubuntu 26.04, Fedora 43 and 44, and openSUSE Tumbleweed.
- `flatpak.yml` builds the Flatpak bundle when the manifest changes. It can
  also be started by hand from the Actions page and is called by the release
  workflow.
- `release.yml` runs for tags named `v*`: it builds the `.deb` and `.rpm`
  packages and the Flatpak bundle, writes `SHA256SUMS`, and attaches
  everything to a GitHub release. It refuses a tag that does not match the
  version in `CMakeLists.txt`.

## Making a release

1. Set the version in `project(… VERSION …)` in `CMakeLists.txt` and add a
   `<release>` entry to
   `data/io.github.maxboeer.droxid_afterimage.metainfo.xml`
   (`appstreamcli validate --no-net` checks it).
2. Commit, then tag and push: `git tag v0.2.0 && git push origin master v0.2.0`.
3. The release workflow builds the packages and attaches them to a GitHub
   release for the tag. Check the release notes it created.
4. Update the AUR package (see [Arch Linux](#arch-linux)).
