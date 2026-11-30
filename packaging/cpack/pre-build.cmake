# SPDX-License-Identifier: GPL-3.0-or-later
#
# Run by CPack on the staging tree before a package is made. The CMake install
# rules produce the Arch layout (share/licenses/droxid-afterimage/LICENSE); this
# adapts the tree to what Debian's policy and lintian expect.
if(CPACK_GENERATOR STREQUAL "DEB")
    set(_doc "${CPACK_TEMPORARY_DIRECTORY}/usr/share/doc/${CPACK_PACKAGE_NAME}")
    file(MAKE_DIRECTORY "${_doc}")
    file(COPY_FILE "${CPACK_AFTERIMAGE_DEB_COPYRIGHT}" "${_doc}/copyright")
    file(REMOVE_RECURSE "${CPACK_TEMPORARY_DIRECTORY}/usr/share/licenses")

    # A package must carry a changelog. Upstream keeps its history in Git and
    # in the metainfo release list, so this one only names the version.
    string(TIMESTAMP _date "%a, %d %b %Y %H:%M:%S +0000" UTC)
    file(WRITE "${_doc}/changelog.Debian"
"${CPACK_PACKAGE_NAME} (${CPACK_PACKAGE_VERSION}-${CPACK_DEBIAN_PACKAGE_RELEASE}) unstable; urgency=medium

  * Upstream release ${CPACK_PACKAGE_VERSION}, packaged from the upstream
    source tree. See https://github.com/maxboeer/droxid-afterimage/releases

 -- ${CPACK_PACKAGE_CONTACT}  ${_date}
")
    execute_process(COMMAND gzip -9n "${_doc}/changelog.Debian" COMMAND_ERROR_IS_FATAL ANY)

    execute_process(COMMAND gzip -9n "${CPACK_TEMPORARY_DIRECTORY}/usr/share/man/man1/droxid-afterimage.1"
                    COMMAND_ERROR_IS_FATAL ANY)

    # CPACK_STRIP_FILES keeps the .comment and .note sections, which Debian's
    # own tooling removes.
    execute_process(COMMAND strip --remove-section=.comment --remove-section=.note
                            "${CPACK_TEMPORARY_DIRECTORY}/usr/bin/droxid-afterimage"
                    COMMAND_ERROR_IS_FATAL ANY)
endif()
