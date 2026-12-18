add_executable(app main.c)
# TARGET_NAME is the name that app links; run.sh sets it to sensro or fw::sensro.
target_link_libraries(app PRIVATE ${TARGET_NAME})
