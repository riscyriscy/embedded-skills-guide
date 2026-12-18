get_target_property(LD_SCRIPT startup LINKER_SCRIPT_FILE)
message(STATUS "linker script: ${LD_SCRIPT}")
add_executable(app main.c)
target_link_options(app PRIVATE -T${LD_SCRIPT})
