#include <stdio.h>
#include <stdlib.h>
#include "network.h"
#include "metrics.h"
#include "logger.h"

int main(int argc, char* argv[]) {
    ServerConfig config = {
        .port = 9090,
        .max_clients = 10,
        .update_interval_sec = 2,
        .verbose = (argc > 1 && strcmp(argv[1], "-v") == 0)
    };

    logger_init("/var/log/rpi_monitor.log", config.verbose ? LOG_DEBUG : LOG_INFO);
    
    LOG_INFO("=== RPi Health Monitor Server Starting ===");
    LOG_INFO("Version: 1.0.0");
    LOG_INFO("Port: %d", config.port);
    
    metrics_init();
    
    int server_fd = server_init(&config);
    if(server_fd < 0) {
        LOG_CRITICAL("Failed to initialize server");
        return 1;
    }
    
    server_run(server_fd);
    
    server_cleanup(server_fd);
    
    LOG_INFO("=== RPi Health Monitor Server Shutdown ===");
    return 0;
}