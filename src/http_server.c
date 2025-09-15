//
// Created by sergeyk on 09.09.25.
//
#include "http_server.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

static int server_socket = -1;
static volatile bool running = false;

static const char *ERROR_405 = "Only GET method is supported";
static const char *ERROR_404 = "File not found";

void http_server_init() {
    platform_net_init();
    server_socket = platform_socket_create();
    if (server_socket < 0) {
        fprintf(stderr, "Failed to create socket\n");
        exit(1);
    }
}

void http_server_start() {
    if (platform_socket_bind(server_socket, HTTP_PORT) < 0) {
        fprintf(stderr, "Failed to bind socket to port %d\n", HTTP_PORT);
        platform_socket_close(server_socket);
        exit(1);
    }

    if (platform_socket_listen(server_socket, 5) < 0) {
        fprintf(stderr, "Failed to listen on socket\n");
        platform_socket_close(server_socket);
        exit(1);
    }

    printf("HTTP server started on port %d\n", HTTP_PORT);
    running = true;

    while (running) {
        int client_fd = platform_socket_accept(server_socket);
        if (client_fd < 0) {
            platform_delay(10);
            continue;
        }

        char buffer[BUFFER_SIZE];
        int bytes_received = platform_socket_recv(client_fd, buffer, BUFFER_SIZE - 1);

        if (bytes_received > 0) {
            buffer[bytes_received] = '\0';

            http_request_t request;
            if (parse_request(buffer, &request)) {
                handle_request(client_fd, &request);

                for (int i = 0; i < request.header_count; i++) {
                    free(request.headers[i].key);
                    free(request.headers[i].value);
                }
            } else {
                http_response_t response = {
                    .status_code = 400,
                    .status_text = "Bad Request",
                    .body = "Invalid request",
                    .body_length = 14
                };
                send_response(client_fd, &response);
            }
        }

        platform_socket_close(client_fd);
        platform_delay(10);
    }
}

void http_server_stop() {
    running = false;
    if (server_socket >= 0) {
        platform_socket_close(server_socket);
    }
    platform_net_cleanup();
}

bool http_server_is_running() {
    return running;
}

bool parse_request(const char *data, http_request_t *request) {
    memset(request, 0, sizeof(http_request_t));

    char method[16], path[MAX_PATH_LENGTH], version[16];
    if (sscanf(data, "%15s %255s %15s", method, path, version) != 3) {
        return false;
    }

    if (strcmp(method, "GET") == 0) request->method = HTTP_GET;
    else if (strcmp(method, "POST") == 0) request->method = HTTP_POST;
    else if (strcmp(method, "PUT") == 0) request->method = HTTP_PUT;
    else if (strcmp(method, "DELETE") == 0) request->method = HTTP_DELETE;
    else request->method = HTTP_UNKNOWN;

    strncpy(request->path, path, MAX_PATH_LENGTH - 1);
    strncpy(request->version, version, sizeof(request->version) - 1);

    const char *ptr = strstr(data, "\r\n");
    if (ptr) ptr += 2;

    while (ptr && *ptr != '\r' && *ptr != '\n' && request->header_count < MAX_HEADERS) {
        const char *line_end = strstr(ptr, "\r\n");
        if (!line_end) break;

        char line[BUFFER_SIZE];
        size_t line_len = line_end - ptr;
        strncpy(line, ptr, line_len);
        line[line_len] = '\0';

        char *colon = strchr(line, ':');
        if (colon) {
            *colon = '\0';
            char *value = colon + 1;
            while (*value == ' ') value++;

            request->headers[request->header_count].key = strdup(line);
            request->headers[request->header_count].value = strdup(value);
            request->header_count++;
        }

        ptr = line_end + 2;
    }

    return true;
}

void handle_request(int client_fd, const http_request_t *request) {
    http_response_t response = {0};
    char *dynamic_content = NULL;

    if (request->method != HTTP_GET) {
        response.status_code = 405;
        response.status_text = "Method Not Allowed";
        response.body = ERROR_405;
        response.body_length = strlen(ERROR_405);
    } else {
        char file_path[MAX_PATH_LENGTH];
        if (strcmp(request->path, "/") == 0) {
            snprintf(file_path, sizeof(file_path), "static/index.html");
        } else {

            const char *path = request->path;
            if (path[0] == '/') path++;
            snprintf(file_path, sizeof(file_path), "static/%s", path);
        }

        size_t length = 0;

        if (read_file(file_path, &dynamic_content, &length)) {
            response.status_code = 200;
            response.status_text = "OK";
            response.body = dynamic_content;
            response.body_length = length;

            response.headers[response.header_count].key = "Content-Type";
            response.headers[response.header_count].value = (char*)get_content_type(file_path);
            response.header_count++;
        } else {
            response.status_code = 404;
            response.status_text = "Not Found";
            response.body = ERROR_404;
            response.body_length = strlen(ERROR_404);
        }
    }

    response.headers[response.header_count].key = "Content-Length";
    char *content_length = malloc(16);
    snprintf(content_length, 16, "%zu", response.body_length);
    response.headers[response.header_count].value = content_length;
    response.header_count++;

    response.headers[response.header_count].key = "Connection";
    response.headers[response.header_count].value = "close";
    response.header_count++;

    send_response(client_fd, &response);

    for (int i = 0; i < response.header_count; i++) {
        if (strcmp(response.headers[i].key, "Content-Length") == 0) {
            free(response.headers[i].value);
        }
    }

    if (dynamic_content) {
        free(dynamic_content);
    }
}

void send_response(int client_fd, const http_response_t *response) {
    char header_buffer[BUFFER_SIZE];
    int header_len = snprintf(header_buffer, sizeof(header_buffer),
        "HTTP/1.1 %d %s\r\n",
        response->status_code, response->status_text);

    for (int i = 0; i < response->header_count; i++) {
        header_len += snprintf(header_buffer + header_len, sizeof(header_buffer) - header_len,
            "%s: %s\r\n", response->headers[i].key, response->headers[i].value);
    }

    header_len += snprintf(header_buffer + header_len, sizeof(header_buffer) - header_len, "\r\n");

    platform_socket_send(client_fd, header_buffer, header_len);
    if (response->body && response->body_length > 0) {
        platform_socket_send(client_fd, response->body, response->body_length);
    }
}

const char* get_content_type(const char *path) {
    const char *ext = strrchr(path, '.');
    if (!ext) return "text/plain";

    if (strcmp(ext, ".html") == 0) return "text/html";
    if (strcmp(ext, ".css") == 0) return "text/css";
    if (strcmp(ext, ".js") == 0) return "application/javascript";
    if (strcmp(ext, ".jpg") == 0 || strcmp(ext, ".jpeg") == 0) return "image/jpeg";
    if (strcmp(ext, ".png") == 0) return "image/png";
    if (strcmp(ext, ".gif") == 0) return "image/gif";
    if (strcmp(ext, ".ico") == 0) return "image/x-icon";
    if (strcmp(ext, ".txt") == 0) return "text/plain";

    return "application/octet-stream";
}

bool read_file(const char *path, char **content, size_t *length) {
    FILE *file = fopen(path, "rb");
    if (!file) return false;

    fseek(file, 0, SEEK_END);
    *length = ftell(file);
    fseek(file, 0, SEEK_SET);

    *content = malloc(*length);
    if (!*content) {
        fclose(file);
        return false;
    }

    size_t read = fread(*content, 1, *length, file);
    fclose(file);

    return read == *length;
}
