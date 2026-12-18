cmake_minimum_required(VERSION 3.25)
project(order LANGUAGES C)

# app reads a property of a target that lib defines. With LIB_FIRST=OFF app is added first.
option(LIB_FIRST "Add lib before app" OFF)
if(LIB_FIRST)
    add_subdirectory(lib)
    add_subdirectory(app)
else()
    add_subdirectory(app)
    add_subdirectory(lib)
endif()
