//
// Created by sergeyk on 10.09.25.
//

#include "http_server.h"
#include <stdio.h>
#include <signal.h>
#include <stdlib.h>

#ifdef _WIN32
#include <windows.h>
BOOL WINAPI console_handler(DWORD signal) {
    if (signal == CTRL_C_EVENT) {
        printf("\nShutting down server...\n");
        http_server_stop();
        return TRUE;
    }
    return FALSE;
}
#else
#include <unistd.h>
#include <signal.h>
void signal_handler(int sig) {
    printf("\nShutting down server...\n");
    http_server_stop();
    //exit(0);
}
#endif

int main() {
    printf("Starting HTTP server...\n");

#ifdef _WIN32
    SetConsoleCtrlHandler(console_handler, TRUE);
#else
    signal(SIGINT, signal_handler);
    signal(SIGTERM, signal_handler);
#endif

    http_server_init();
    http_server_start();

    return 0;
}
