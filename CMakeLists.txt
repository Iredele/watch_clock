cmake_minimum_required(VERSION 3.16)

include($ENV{IDF_PATH}/tools/cmake/project.cmake)

# Platform consumed as a sibling checkout (odi_stack/README.md). Only the
# odi_web_server component is needed here, so it's listed directly rather
# than the whole odi_stack/components/subsystem group — several of its
# siblings (e.g. odi_connectivity) require a "board" component that only
# exists inside odi_stack's own app, and pulling in their container
# directories fails the build even when nothing here uses them.
set(EXTRA_COMPONENT_DIRS
    "${CMAKE_SOURCE_DIR}/src"
    "${CMAKE_SOURCE_DIR}/../odi_stack/components/subsystem/odi_web_server"
    "${CMAKE_SOURCE_DIR}/../odi_stack/components/subsystem/odi_connectivity")


project(template)
