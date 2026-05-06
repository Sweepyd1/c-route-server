#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <sys/select.h>
#include <errno.h>

#define PORT 8080
#define BUFFER_SIZE 4096

typedef void (*route_handler_t)(int);
typedef struct
{
    const char *path;
    route_handler_t handler;
} Route;

Route routes[10];
int route_count = 0;

void register_route(const char *path, route_handler_t handler)
{
    if (route_count < 10)
    {
        routes[route_count].path = path;
        routes[route_count].handler = handler;
        route_count++;
    }
    else
    {
        fprintf(stderr, "Too many routes\n");
    }
}

void send_response(int client_fd, const char *content_type, const char *body)
{
    char response[BUFFER_SIZE];
    int body_len = strlen(body);
    snprintf(response, sizeof(response),
             "HTTP/1.1 200 OK\r\n"
             "Content-Type: %s\r\n"
             "Content-Length: %d\r\n"
             "Connection: close\r\n"
             "\r\n"
             "%s",
             content_type, body_len, body);
    send(client_fd, response, strlen(response), 0);
}

void send_error(int client_fd, int code, const char *message)
{
    char response[512];
    snprintf(response, sizeof(response),
             "HTTP/1.1 %d %s\r\n"
             "Content-Type: text/plain\r\n"
             "Content-Length: %lu\r\n"
             "Connection: close\r\n"
             "\r\n"
             "%s",
             code, message, strlen(message), message);
    send(client_fd, response, strlen(response), 0);
}

void dispatch(int client_fd, const char *path)
{
    for (int i = 0; i < route_count; i++)
    {
        if (strcmp(path, routes[i].path) == 0)
        {
            routes[i].handler(client_fd);
            return;
        }
    }
    send_error(client_fd, 404, "Not Found");
}

void hello_handler(int client_fd)
{
    send_response(client_fd, "text/plain", "Hello, world!");
}

void users_all_handler(int client_fd)
{
    const char *json =
        "{\n"
        "  \"users\": [\n"
        "    {\"id\": 1, \"name\": \"Alice\", \"email\": \"alice@example.com\"},\n"
        "    {\"id\": 2, \"name\": \"Bob\", \"email\": \"bob@example.com\"},\n"
        "    {\"id\": 3, \"name\": \"Charlie\", \"email\": \"charlie@example.com\"}\n"
        "  ]\n"
        "}\n";
    send_response(client_fd, "application/json", json);
}

void about_handler(int client_fd)
{
    send_response(client_fd, "text/html",
                  "<html><body><h1>Simple C Web Server</h1>"
                  "<p>Define your own routes with register_route().</p></body></html>");
}
void handle_client(int client_fd, fd_set *master_fds)
{
    char buffer[BUFFER_SIZE];
    memset(buffer, 0, BUFFER_SIZE);

    ssize_t bytes_read = read(client_fd, buffer, BUFFER_SIZE - 1);
    if (bytes_read <= 0)
    {
        close(client_fd);
        FD_CLR(client_fd, master_fds);
        return;
    }

    buffer[bytes_read] = '\0';
    printf("Request:\n%s\n", buffer);

    // Извлекаем первую строку запроса
    char *request_line_end = strstr(buffer, "\r\n");
    if (!request_line_end)
    {
        send_error(client_fd, 400, "Bad Request");
        close(client_fd);
        FD_CLR(client_fd, master_fds);
        return;
    }
    *request_line_end = '\0';

    char method[16], path[256], version[16];
    memset(method, 0, sizeof(method));
    memset(path, 0, sizeof(path));
    memset(version, 0, sizeof(version));

    if (sscanf(buffer, "%15s %255s %15s", method, path, version) != 3)
    {
        send_error(client_fd, 400, "Bad Request");
        close(client_fd);
        FD_CLR(client_fd, master_fds);
        return;
    }

    printf("Method: %s, Path: %s\n", method, path);

    if (strcmp(method, "GET") != 0)
    {
        send_error(client_fd, 405, "Method Not Allowed");
    }
    else
    {
        dispatch(client_fd, path);
    }

    close(client_fd);
    FD_CLR(client_fd, master_fds);
}

int main()
{
    int server_fd, client_fd;
    struct sockaddr_in address;
    int opt = 1;
    socklen_t addrlen = sizeof(address);

    server_fd = socket(AF_INET, SOCK_STREAM, 0);
    if (server_fd < 0)
    {
        perror("socket failed");
        exit(1);
    }

    setsockopt(server_fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));

    memset(&address, 0, sizeof(address));
    address.sin_family = AF_INET;
    address.sin_addr.s_addr = INADDR_ANY;
    address.sin_port = htons(PORT);

    if (bind(server_fd, (struct sockaddr *)&address, sizeof(address)) < 0)
    {
        perror("bind failed");
        exit(1);
    }

    if (listen(server_fd, 10) < 0)
    {
        perror("listen failed");
        exit(1);
    }

    register_route("/hello", hello_handler);
    register_route("/users/all", users_all_handler);
    register_route("/about", about_handler);

    fd_set master_fds, read_fds;
    FD_ZERO(&master_fds);
    FD_SET(server_fd, &master_fds);
    int max_fd = server_fd;

    printf("HTTP server listening on port %d\n", PORT);
    printf("Available routes:\n");
    for (int i = 0; i < route_count; i++)
    {
        printf("  http://localhost:%d%s\n", PORT, routes[i].path);
    }

    while (1)
    {
        read_fds = master_fds;
        if (select(max_fd + 1, &read_fds, NULL, NULL, NULL) < 0)
        {
            perror("select");
            exit(1);
        }

        for (int i = 0; i <= max_fd; i++)
        {
            if (!FD_ISSET(i, &read_fds))
                continue;

            if (i == server_fd)
            {
                client_fd = accept(server_fd, (struct sockaddr *)&address, &addrlen);
                if (client_fd < 0)
                {
                    perror("accept failed");
                    continue;
                }
                FD_SET(client_fd, &master_fds);
                if (client_fd > max_fd)
                    max_fd = client_fd;
                printf("New connection: fd %d\n", client_fd);
            }
            else
            {
                handle_client(i, &master_fds);
            }
        }
    }

    close(server_fd);
    return 0;
}