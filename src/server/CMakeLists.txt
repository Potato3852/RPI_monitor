# Server executable
add_executable(rpi_monitor_server
    main.c
    metrics.c
    logger.c
    network.c
)

# Include directories
target_include_directories(rpi_monitor_server PRIVATE
    ${CMAKE_SOURCE_DIR}/include
)

# Link libraries
target_link_libraries(rpi_monitor_server
    m  # math library for floor/ceil if needed
)

# Install target (optional)
install(TARGETS rpi_monitor_server
    DESTINATION /usr/local/bin
)