#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <pthread.h>
#include <signal.h>

#define PORT 8080
#define BUFFER_SIZE 1024
#define MAX_CLIENTS 10
#define NAME_LEN 64

typedef struct {
    int fd;
    char username[NAME_LEN];
} client_t;

client_t clients[MAX_CLIENTS];
int client_count = 0;
pthread_mutex_t clients_mutex = PTHREAD_MUTEX_INITIALIZER;
int server_fd;

// Send a message to every connected client except the sender
void broadcast_message(char *message, int sender_fd) {
    pthread_mutex_lock(&clients_mutex);
    for (int i = 0; i < client_count; i++) {
        if (clients[i].fd != sender_fd) {
            send(clients[i].fd, message, strlen(message), 0);
        }
    }
    pthread_mutex_unlock(&clients_mutex);
}

// Remove a disconnected client from the list
void remove_client(int fd) {
    pthread_mutex_lock(&clients_mutex);
    for (int i = 0; i < client_count; i++) {
        if (clients[i].fd == fd) {
            clients[i] = clients[client_count - 1];
            client_count--;
            break;
        }
    }
    pthread_mutex_unlock(&clients_mutex);
}

void *handle_client(void *arg) {
    int client_fd = *(int *)arg;
    free(arg);
    char buffer[BUFFER_SIZE];
    char username[NAME_LEN];

    // First message received is treated as the username
    int name_bytes = read(client_fd, username, NAME_LEN - 1);
    if (name_bytes <= 0) {
        close(client_fd);
        return NULL;
    }
    username[name_bytes] = '\0';

    pthread_mutex_lock(&clients_mutex);
    clients[client_count].fd = client_fd;
    strcpy(clients[client_count].username, username);
    client_count++;
    pthread_mutex_unlock(&clients_mutex);

    printf("%s connected. Total clients: %d\n", username, client_count);

    char join_msg[BUFFER_SIZE];
    snprintf(join_msg, BUFFER_SIZE, "*** %s joined the chat ***\n", username);
    broadcast_message(join_msg, client_fd);

    while (1) {
        int bytes_read = read(client_fd, buffer, BUFFER_SIZE - 1);
        if (bytes_read <= 0) {
            printf("%s disconnected.\n", username);
            remove_client(client_fd);

            char leave_msg[BUFFER_SIZE];
            snprintf(leave_msg, BUFFER_SIZE, "*** %s left the chat ***\n", username);
            broadcast_message(leave_msg, client_fd);

            close(client_fd);
            break;
        }

        buffer[bytes_read] = '\0';
        printf("%s: %s", username, buffer);

        char formatted_msg[BUFFER_SIZE + NAME_LEN];
        snprintf(formatted_msg, sizeof(formatted_msg), "%s: %s", username, buffer);
        broadcast_message(formatted_msg, client_fd);
    }

    return NULL;
}

// Graceful shutdown when Ctrl+C is pressed
void handle_shutdown(int sig) {
    printf("\nShutting down server...\n");
    close(server_fd);
    exit(0);
}

int main() {
    struct sockaddr_in server_addr, client_addr;
    socklen_t client_len = sizeof(client_addr);

    // Register Ctrl+C handler for clean shutdown
    signal(SIGINT, handle_shutdown);

    server_fd = socket(AF_INET, SOCK_STREAM, 0);
    if (server_fd < 0) {
        perror("Socket creation failed");
        exit(1);
    }

    int opt = 1;
    setsockopt(server_fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));

    server_addr.sin_family = AF_INET;
    server_addr.sin_addr.s_addr = INADDR_ANY;
    server_addr.sin_port = htons(PORT);

    if (bind(server_fd, (struct sockaddr *)&server_addr, sizeof(server_addr)) < 0) {
        perror("Bind failed");
        close(server_fd);
        exit(1);
    }

    if (listen(server_fd, MAX_CLIENTS) < 0) {
        perror("Listen failed");
        close(server_fd);
        exit(1);
    }

    printf("Chat server listening on port %d...\n", PORT);

    while (1) {
        int *client_fd = malloc(sizeof(int));
        *client_fd = accept(server_fd, (struct sockaddr *)&client_addr, &client_len);

        if (*client_fd < 0) {
            perror("Accept failed");
            free(client_fd);
            continue;
        }

        pthread_t thread_id;
        pthread_create(&thread_id, NULL, handle_client, client_fd);
        pthread_detach(thread_id);
    }

    close(server_fd);
    return 0;
}
