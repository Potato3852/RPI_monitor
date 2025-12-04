#ifndef NETWORK_H
#define NETWORK_H

#include <stdio.h>
#include <stdbool.h>

typedef struct {
    int port;
    int max_clients;
    int update_interval_sec;
    bool verbose;
} ServerConfig;

int server_init(const ServerConfig* config);
int server_run(int server_fd);
void server_cleanup(int server_fd);

#endif