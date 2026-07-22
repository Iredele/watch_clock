# Board selection: -DBOARD=<name> (default v1). A respin adds a
# board_<name>.c beside this file and nothing above the board layer changes.
if(NOT DEFINED BOARD)
    set(BOARD "v1")
endif()
message(STATUS "board: ${BOARD}")

idf_component_register(
    SRCS "board_${BOARD}.c"
    INCLUDE_DIRS "include"
)
