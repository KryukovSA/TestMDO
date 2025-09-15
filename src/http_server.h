//
// Created by sergeyk on 09.09.25.
//

#ifndef HTTP_SERVER_H
#define HTTP_SERVER_H

#include <stddef.h>
#include <stdint.h>
#include <stdbool.h>
#include "../platform/platform.h"

#define HTTP_PORT 8080
#define BUFFER_SIZE 1024
#define MAX_HEADERS 10
#define MAX_PATH_LENGTH 256

typedef enum {
    HTTP_GET,
    HTTP_POST,
    HTTP_PUT,
    HTTP_DELETE,
    HTTP_UNKNOWN
} http_method_t;

typedef struct {
    char *key;
    char *value;
} http_header_t;

typedef struct {
    http_method_t method;
    char path[MAX_PATH_LENGTH];
    char version[16];
    http_header_t headers[MAX_HEADERS];
    int header_count;
} http_request_t;

typedef struct {
    int status_code;
    const char *status_text;
    http_header_t headers[MAX_HEADERS];
    int header_count;
    const char *body;
    size_t body_length;
} http_response_t;

void http_server_init();
void http_server_start();
void http_server_stop();
bool http_server_is_running();

void handle_request(int client_fd, const http_request_t *request);
bool parse_request(const char *data, http_request_t *request);
void send_response(int client_fd, const http_response_t *response);

const char* get_content_type(const char *path);
bool read_file(const char *path, char **content, size_t *length);

#endif // HTTP_SERVER_H
