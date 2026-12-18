add_library(sensor STATIC sensor.c)
add_library(fw::sensor ALIAS sensor)
target_include_directories(sensor PUBLIC .)
