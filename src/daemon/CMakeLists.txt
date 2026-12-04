# muslimtifyd, the Linux daemon: the loop that runs the check cycle once a
# minute. Windows runs muslimtify-service.exe from a scheduled task instead.

add_executable(muslimtifyd main.c daemon_loop.c)
muslimtify_set_target_defaults(muslimtifyd)
target_include_directories(muslimtifyd PRIVATE ${LIBNOTIFY_INCLUDE_DIRS} ${LIBCURL_INCLUDE_DIRS})
target_link_libraries(muslimtifyd
    muslimtify_core ${LIBNOTIFY_LIBRARIES} ${LIBCURL_LIBRARIES} m)
install(TARGETS muslimtifyd DESTINATION ${CMAKE_INSTALL_BINDIR} COMPONENT daemon)
