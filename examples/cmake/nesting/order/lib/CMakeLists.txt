add_library(startup OBJECT startup.c)
set_target_properties(startup PROPERTIES LINKER_SCRIPT_FILE ${CMAKE_CURRENT_SOURCE_DIR}/link.ld)
