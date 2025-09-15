//
// Created by sergeyk on 09.09.25.
//

#ifndef PLATFORM_H
#define PLATFORM_H

#include <stddef.h>

// Автоматическое определение платформы, если не задано через CMake
#if !defined(PLATFORM_LINUX) && !defined(PLATFORM_WINDOWS) && !defined(PLATFORM_ESP32)
    #ifdef _WIN32
        #define PLATFORM_WINDOWS
    #elif defined(__linux__)
        #define PLATFORM_LINUX
    #elif defined(ESP_PLATFORM)
        #define PLATFORM_ESP32
    #endif
#endif

int platform_socket_create();
int platform_socket_bind(int socket_fd, int port);
int platform_socket_listen(int socket_fd, int backlog);
int platform_socket_accept(int socket_fd);
int platform_socket_recv(int client_fd, char *buffer, size_t buffer_size);
int platform_socket_send(int client_fd, const char *data, size_t length);
void platform_socket_close(int socket_fd);
void platform_delay(unsigned long ms);
void platform_net_init();
void platform_net_cleanup();

#endif // PLATFORM_H
