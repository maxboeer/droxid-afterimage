# SPDX-License-Identifier: GPL-3.0-or-later
#
# Distribution-specific parts of the DEB and RPM packages, chosen at configure
# time from /etc/os-release, so the package built on a system is the one that
# installs on it. Included from the packaging section of CMakeLists.txt.
#
# Shared libraries are found automatically (dpkg-shlibdeps, rpm's autoreq).
# What is listed here is what that detection cannot see: QML modules and
# plugins that Qt loads by name at run time.

set(_afterimage_id "")
set(_afterimage_version_id "")
if(EXISTS /etc/os-release)
    file(STRINGS /etc/os-release _afterimage_os_release)
    foreach(_line IN LISTS _afterimage_os_release)
        if(_line MATCHES "^ID=\"?([^\"]*)\"?$")
            set(_afterimage_id "${CMAKE_MATCH_1}")
        elseif(_line MATCHES "^VERSION_ID=\"?([^\"]*)\"?$")
            set(_afterimage_version_id "${CMAKE_MATCH_1}")
        endif()
    endforeach()
endif()

# A rolling release has no useful VERSION_ID (Tumbleweed uses the snapshot date).
if(_afterimage_id MATCHES "tumbleweed|arch")
    set(_afterimage_version_id "")
endif()
string(REGEX REPLACE "^opensuse-" "" _afterimage_name "${_afterimage_id}")
# Release tag in file names: debian13, ubuntu26.04, fedora44, tumbleweed.
set(AFTERIMAGE_PACKAGE_DIST "${_afterimage_name}${_afterimage_version_id}")
if(AFTERIMAGE_PACKAGE_DIST STREQUAL "")
    set(AFTERIMAGE_PACKAGE_DIST "linux")
endif()

if(CMAKE_SYSTEM_PROCESSOR MATCHES "^(x86_64|amd64)$")
    set(_afterimage_deb_arch amd64)
elseif(CMAKE_SYSTEM_PROCESSOR MATCHES "^(aarch64|arm64)$")
    set(_afterimage_deb_arch arm64)
else()
    set(_afterimage_deb_arch "${CMAKE_SYSTEM_PROCESSOR}")
endif()

# --- DEB (Debian 13, Ubuntu 25.04 and newer) -------------------------------
set(CPACK_DEBIAN_PACKAGE_RELEASE 1)
set(CPACK_DEBIAN_FILE_NAME
    "${CPACK_PACKAGE_NAME}_${PROJECT_VERSION}_${AFTERIMAGE_PACKAGE_DIST}_${_afterimage_deb_arch}.deb")
set(CPACK_DEBIAN_PACKAGE_SECTION net)
set(CPACK_DEBIAN_PACKAGE_PRIORITY optional)
set(CPACK_DEBIAN_PACKAGE_SHLIBDEPS ON)
set(CPACK_DEBIAN_PACKAGE_DEPENDS
    "qml6-module-qtquick, qml6-module-qtquick-controls, qml6-module-qtquick-layouts, \
qml6-module-qtquick-dialogs, qml6-module-qtquick-effects, qml6-module-qtquick-shapes, \
qml6-module-qtquick-templates, qml6-module-qtquick-window, qml6-module-qtmultimedia, \
qt6-svg-plugins, qt6-wayland, layer-shell-qt")
# The KDE look of the settings window, and the global shortcuts on Plasma.
set(CPACK_DEBIAN_PACKAGE_RECOMMENDS "qml6-module-org-kde-desktop")
set(CPACK_DEBIAN_PACKAGE_SUGGESTS "kglobalacceld")

# --- RPM (Fedora, openSUSE Tumbleweed) --------------------------------------
# The release carries the distribution so that packages built on different
# systems never share a file name.
string(REPLACE "-" "" _afterimage_rpm_dist "${AFTERIMAGE_PACKAGE_DIST}")
set(CPACK_RPM_PACKAGE_RELEASE "1.${_afterimage_rpm_dist}")
set(CPACK_RPM_FILE_NAME RPM-DEFAULT)
set(CPACK_RPM_PACKAGE_LICENSE "GPL-3.0-or-later")
set(CPACK_RPM_PACKAGE_URL "${CPACK_PACKAGE_HOMEPAGE_URL}")
set(CPACK_RPM_PACKAGE_DESCRIPTION "${CPACK_PACKAGE_DESCRIPTION}")
set(CPACK_RPM_PACKAGE_AUTOREQ YES)
# Directories that belong to the system, not to this package.
set(CPACK_RPM_EXCLUDE_FROM_AUTO_FILELIST_ADDITION
    /usr/share/applications /usr/share/icons /usr/share/icons/hicolor
    /usr/share/icons/hicolor/scalable /usr/share/icons/hicolor/scalable/apps
    /usr/share/metainfo /usr/share/man /usr/share/man/man1 /usr/share/licenses)
# No debuginfo package and no /usr/lib/.build-id links in the file list.
set(CPACK_RPM_DEBUGINFO_PACKAGE OFF)
set(CPACK_RPM_SPEC_MORE_DEFINE "%define _build_id_links none")

if(_afterimage_id STREQUAL "fedora")
    set(CPACK_RPM_PACKAGE_REQUIRES
        "qt6-qtdeclarative, qt6-qtmultimedia, qt6-qtsvg, qt6-qtwayland, layer-shell-qt")
    set(CPACK_RPM_PACKAGE_SUGGESTS "kf6-qqc2-desktop-style, kf6-kglobalacceld")
elseif(_afterimage_id MATCHES "suse")
    set(CPACK_RPM_PACKAGE_REQUIRES
        "qt6-declarative-imports, qt6-multimedia-imports, libQt6Svg6, qt6-wayland, layer-shell-qt6")
    set(CPACK_RPM_PACKAGE_SUGGESTS "kf6-qqc2-desktop-style, kf6-kglobalacceld")
endif()

# DEB: a Debian copyright file in place of the licence file that the other
# formats install (see pre-build.cmake).
set(CPACK_AFTERIMAGE_DEB_COPYRIGHT "${CMAKE_CURRENT_LIST_DIR}/copyright")
set(CPACK_PRE_BUILD_SCRIPTS "${CMAKE_CURRENT_LIST_DIR}/pre-build.cmake")
