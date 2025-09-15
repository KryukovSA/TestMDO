//
// Created by sergeyk on 09.09.25.
//

#include "platform.h"
#include <sys/socket.h>
#include <netinet/in.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <stdio.h>

void platform_net_init() {}
void platform_net_cleanup() {}

int platform_socket_create() {
    return socket(AF_INET, SOCK_STREAM, 0);
}

int platform_socket_bind(int socket_fd, int port) {
    struct sockaddr_in server_addr;
    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(port);
    server_addr.sin_addr.s_addr = INADDR_ANY;

    return bind(socket_fd, (struct sockaddr*)&server_addr, sizeof(server_addr));
}

int platform_socket_listen(int socket_fd, int backlog) {
    return listen(socket_fd, backlog);
}

int platform_socket_accept(int socket_fd) {
    struct sockaddr_in client_addr;
    socklen_t client_len = sizeof(client_addr);
    return accept(socket_fd, (struct sockaddr*)&client_addr, &client_len);
}

int platform_socket_recv(int client_fd, char *buffer, size_t buffer_size) {
    return recv(client_fd, buffer, buffer_size, 0);
}

int platform_socket_send(int client_fd, const char *data, size_t length) {
    return send(client_fd, data, length, 0);
}

void platform_socket_close(int socket_fd) {
    close(socket_fd);
}

void platform_delay(unsigned long ms) {
    usleep(ms * 1000);
}
