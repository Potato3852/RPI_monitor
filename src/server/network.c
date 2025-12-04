#include "network.h"
#include "monitor_types.h"
#include "metrics.h"
#include "logger.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <errno.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <signal.h>
#include <sys/select.h>
#include <time.h>

static volatile sig_atomic_t g_running = 1;

static void handle_signal(int sig) {
    LOG_INFO("Received signal %d, shutting down...", sig);
    g_running = 0;
}

static int send_metrics_to_client(int client_fd) {
    MetricData metrics[METRIC_COUNT];
    int metric_count = metrics_collect_all(metrics, METRIC_COUNT);
    
    if(metric_count <= 0) {
        LOG_ERROR("Failed to collect metrics");
        return -1;
    }

    PacketHeader header = {
        .magic = 0x4D4F4E49,
        .version = 0x01000000,
        .metric_count = metric_count
    };

    ssize_t sent = send(client_fd, &header, sizeof(header), 0);
    if(sent != sizeof(header)) {
        LOG_ERROR("Failed to send header: %s", strerror(errno));
        return -1;
    }

    sent = send(client_fd, metrics, sizeof(MetricData) * metric_count, 0);
    if(sent != sizeof(MetricData) * metric_count) {
        LOG_ERROR("Failed to send metrics: %s", strerror(errno));
        return -1;
    }

    LOG_DEBUG("Sent %d metrics to client", metric_count);
    return 0;
}

static void handle_client(int client_fd, struct sockaddr_in* client_addr) {
    char client_ip[INET_ADDRSTRLEN];
    inet_ntop(AF_INET, &client_addr->sin_addr, client_ip, sizeof(client_ip));

    LOG_INFO("New client connected: %s:%d", client_ip, ntohs(client_addr->sin_port));

    struct timeval timeout = {5, 0};
    setsockopt(client_fd, SOL_SOCKET, SO_RCVTIMEO, &timeout, sizeof(timeout));
    setsockopt(client_fd, SOL_SOCKET, SO_SNDTIMEO, &timeout, sizeof(timeout));

    while(g_running) {
        char buffer[16];
        ssize_t received = recv(client_fd, buffer, sizeof(buffer), MSG_DONTWAIT);

        if(received < 0) {
            if(errno == EAGAIN || errno == EWOULDBLOCK) {
                if(send_metrics_to_client(client_fd) < 0) {
                    break;
                }
                sleep(2);
                continue;
            } else {
                LOG_ERROR("Receive error: %s", strerror(errno));
                break;
            }
        } else if(received == 0) {
            LOG_INFO("Client disconnected");
            break;
        } else {
            if(send_metrics_to_client(client_ip) < 0) {
                break;
            }
        }
    }

    close(client_fd);
    LOG_INFO("Client %s disconnected", client_ip);
}

int server_init(const ServerConfig* config) {
    signal(SIGINT, handle_signal);
    signal(SIGTERM, handle_signal);
    
    // Create socket
    int server_fd = socket(AF_INET, SOCK_STREAM, 0);
    if(server_fd < 0) {
        LOG_ERROR("Failed to create socket: %s", strerror(errno));
        return -1;
    }
    
    // Allow socket reuse
    int opt = 1;
    if(setsockopt(server_fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt)) < 0) {
        LOG_ERROR("Failed to set socket options: %s", strerror(errno));
        close(server_fd);
        return -1;
    }
    
    // Configure server address
    struct sockaddr_in address = {
        .sin_family = AF_INET,
        .sin_addr.s_addr = INADDR_ANY,
        .sin_port = htons(config->port)
    };
    
    // Bind socket
    if(bind(server_fd, (struct sockaddr*)&address, sizeof(address)) < 0) {
        LOG_ERROR("Failed to bind socket: %s", strerror(errno));
        close(server_fd);
        return -1;
    }
    
    // Start listening
    if(listen(server_fd, config->max_clients) < 0) {
        LOG_ERROR("Failed to listen: %s", strerror(errno));
        close(server_fd);
        return -1;
    }
    
    LOG_INFO("Server initialized on port %d", config->port);
    return server_fd;
}

void server_run(int server_fd) {
    LOG_INFO("Server started, waiting for connections...");
    
    fd_set read_fds;
    int max_fd = server_fd;
    
    while(g_running) {
        // Clear and set file descriptors
        FD_ZERO(&read_fds);
        FD_SET(server_fd, &read_fds);
        
        // Set timeout for select
        struct timeval timeout = {1, 0};
        
        int activity = select(max_fd + 1, &read_fds, NULL, NULL, &timeout);
        
        if(activity < 0 && errno != EINTR) {
            LOG_ERROR("Select error: %s", strerror(errno));
            break;
        }
        
        // Check if server socket has incoming connection
        if(FD_ISSET(server_fd, &read_fds)) {
            struct sockaddr_in client_addr;
            socklen_t addr_len = sizeof(client_addr);
            
            int client_fd = accept(server_fd, (struct sockaddr*)&client_addr, &addr_len);
            
            if(client_fd < 0) {
                LOG_ERROR("Accept failed: %s", strerror(errno));
                continue;
            }
            
            // Handle client in a separate function
            handle_client(client_fd, &client_addr);
        }
    }
}

void server_cleanup(int server_fd) {
    if(server_fd >= 0) {
        close(server_fd);
        LOG_INFO("Server socket closed");
    }
}