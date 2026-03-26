#include <linux/limits.h>
#include <stdlib.h>
#include <netinet/ip.h>
#include <string.h>
#include <unistd.h>
#include <stdio.h>
#include <fcntl.h>
#include <sys/epoll.h>
#include <errno.h>


#define BUFFER_SIZE 4096
#define MAX_EVENTS 10
#define BACKLOG 10

typedef struct StorageItem{
    char key[PATH_MAX];
    char value[PATH_MAX];
    struct StorageItem* next;
} StorageItem;

typedef struct Storage{
    struct StorageItem* head;
} Storage;

StorageItem* find(Storage* storage, char* key) {
    StorageItem* current = storage->head;
    while (current != NULL) {
        if (strncmp(current->key, key, PATH_MAX) == 0) {
            return current;
        }
        current = current->next;
    }
    return NULL;
}

void set(Storage* storage, char* key, char* value) {
    StorageItem* element = find(storage, key);
    if (element == NULL) {
        element = malloc(sizeof(StorageItem));
        strncpy(element->key, key, PATH_MAX - 1);
        element->next = storage->head;
        storage->head = element;
    }
    strncpy(element->value, value, PATH_MAX - 1);
}

char* get(Storage* storage, char* key) {
    StorageItem* element = find(storage, key);
    if (element == NULL) {
        return "";
    } else {
        return element->value;
    }
}

int get_pos(const char* buffer) {
    int pos = 0;
    while (buffer[pos] != '\0') {
        if (buffer[pos] == ' ') {
            return pos;
        }
        ++pos;
    }
    return -1;
}

void make_non_block(int socket_fd) {
    int flags = fcntl(socket_fd, F_GETFL, 0);
    if (flags < 0) {
        perror("Couldn't get flags");
        exit(EXIT_FAILURE);
    }
    if (fcntl(socket_fd, F_SETFL, flags | O_NONBLOCK) == -1) {
        perror("Couldn't set flags");
        exit(EXIT_FAILURE);
    }
}

int main(int argc, char* argv[]) {
    Storage* storage = malloc(sizeof(Storage));
    storage->head = NULL;
    int server_port = atoi(argv[1]);

    int listen_sock, client_sock;
    char buffer[BUFFER_SIZE];
    struct sockaddr_in socket_addr;
    socklen_t addr_len = sizeof(socket_addr);

    if ((listen_sock = socket(AF_INET, SOCK_STREAM, 0)) < 0) {
        perror("Couldn't create listen_socket");
        exit(EXIT_FAILURE);
    }

    make_non_block(listen_sock);

    memset(&socket_addr, 0, addr_len);
    socket_addr.sin_family = AF_INET;
    socket_addr.sin_addr.s_addr = INADDR_ANY;
    socket_addr.sin_port = htons(server_port);

    int opt = 1;

    if (setsockopt(listen_sock, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt))) {
        perror("Setsockopt failed");
        close(listen_sock);
        exit(EXIT_FAILURE);
    }

    if (setsockopt(listen_sock, SOL_SOCKET, SO_REUSEPORT, &opt, sizeof(opt))) {
        perror("Setsockopt failed");
        close(listen_sock);
        exit(EXIT_FAILURE);
    }

    if (bind(listen_sock, (struct sockaddr *)&socket_addr, addr_len) < 0) {
        perror("Couldn't bind listen_socket");
        close(listen_sock);
        exit(EXIT_FAILURE);
    }

    if (listen(listen_sock, BACKLOG) < 0) {
        perror("listen");
        close(listen_sock);
        exit(EXIT_FAILURE);
    }

    struct epoll_event ev, events[MAX_EVENTS];
    ev.events = EPOLLIN;
    ev.data.fd = listen_sock;
    
    int queue_fd = epoll_create1(0);
    if (queue_fd < 0) {
        perror("Couldn't create epoll queue");
        close(listen_sock);
        exit(EXIT_FAILURE);
    }

    if (epoll_ctl(queue_fd, EPOLL_CTL_ADD, listen_sock, (struct epoll_event *)&ev) == -1) {
        perror("Couldn't add listen_socket to epoll queue");
        close(listen_sock);
        exit(EXIT_FAILURE);
    }
    printf("Server started on port %d. Waiting for connections...\n", server_port);
    fflush(stdout);
    while (1) {
        printf("Starting waiting for new tasks\n");
        int num_ev = epoll_wait(queue_fd, (struct epoll_event *)&events, MAX_EVENTS, -1);
        if (num_ev < 0) {
            perror("epoll_wait");
            close(listen_sock);
            exit(EXIT_FAILURE);
        }
        for (int i = 0; i < num_ev; ++i) {
            if (events[i].data.fd == listen_sock) {
                client_sock = accept(listen_sock, (struct sockaddr *)&socket_addr, &addr_len);
                if (client_sock < 0) {
                    perror("accept");
                    continue;
                }
                ev.data.fd = client_sock;
                ev.events = EPOLLIN;
                make_non_block(client_sock);
                if (epoll_ctl(queue_fd, EPOLL_CTL_ADD, client_sock, &ev) == -1) {
                    perror("epoll_ctl: conn_sock");
                    close(client_sock);
                    continue;
                }
            } else {
                client_sock = events[i].data.fd;
                memset(buffer, 0, BUFFER_SIZE);
                int n_bytes = read(client_sock, buffer, sizeof(buffer));
                if (n_bytes == -1) {
                    if (errno != EAGAIN) {
                        perror("Couldn't read data");
                        close(client_sock);
                        exit(EXIT_FAILURE);
                    }
                } else if (n_bytes == 0) {
                    perror("Closing connection");
                    close(client_sock);
                } else {
                    buffer[n_bytes] = '\0';
                    char *newline = strpbrk(buffer, "\r\n");
                    if (newline) { 
                        *newline = '\0';
                    }
                    if (strncmp(buffer, "get", 3) == 0) {
                        char* result = get(storage, buffer + 4);
                        int sz = snprintf(buffer, BUFFER_SIZE, "%s\n", result);
                        send(client_sock, buffer, sz, 0);
                    } else {
                        int pos = get_pos(buffer + 4);
                        char key[pos + 1];
                        snprintf(key, pos + 1, "%s", buffer + 4);    
                        set(storage, key, buffer + 5 + pos);
                    }
                }
            }
        }
    }
    close(listen_sock);
    return 0;
}
