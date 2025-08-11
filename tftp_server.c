#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>

#define PORT 1080
#define BUFFER_SIZE 512

void handle_request(int sockfd, struct sockaddr_in *client_addr);
void send_file(int sockfd, struct sockaddr_in *client_addr, char *filename);
void receive_file(int sockfd, struct sockaddr_in *client_addr, char *filename);

int main() {
    int sockfd;
    struct sockaddr_in server_addr, client_addr;
    socklen_t client_len = sizeof(client_addr);

    sockfd = socket(AF_INET, SOCK_DGRAM, 0);
    if (sockfd < 0) {
        perror("Socket creation failed");
        exit(EXIT_FAILURE);
    }

    memset(&server_addr, 0, sizeof(server_addr));
    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(PORT);
    server_addr.sin_addr.s_addr = INADDR_ANY;

    if (bind(sockfd, (struct sockaddr *)&server_addr, sizeof(server_addr)) < 0) {
        perror("Bind failed");
        close(sockfd);
        exit(EXIT_FAILURE);
    }

    printf("TFTP Server running...\n");

    while (1) {
        handle_request(sockfd, &client_addr);
    }

    close(sockfd);
    return 0;
}

void handle_request(int sockfd, struct sockaddr_in *client_addr) {
    char buffer[BUFFER_SIZE];
    socklen_t client_len = sizeof(*client_addr);

    int bytes_received = recvfrom(sockfd, buffer, sizeof(buffer), 0, (struct sockaddr *)client_addr, &client_len);
    if (bytes_received <= 0) {
        perror("Failed to receive data");
        return;
    }

    buffer[bytes_received] = '\0';  // Null-terminate the received string

    printf("Request received: %s\n", buffer);

    if (strncmp(buffer, "get ", 4) == 0) {
        char filename[100];
        sscanf(buffer, "get %s", filename);
        send_file(sockfd, client_addr, filename);
    } else if (strncmp(buffer, "put ", 4) == 0) {
        char filename[100];
        sscanf(buffer, "put %s", filename);
        receive_file(sockfd, client_addr, filename);
    } else {
        printf("Unknown command: %s\n", buffer);
    }
}

void send_file(int sockfd, struct sockaddr_in *client_addr, char *filename) {
    char buffer[BUFFER_SIZE];
    FILE *file = fopen(filename, "rb");
    if (!file) {
        printf("Error: File not found\n");
        return;
    }

    printf("Sending file: %s\n", filename);

    while (1) {
        size_t bytes_read = fread(buffer, 1, BUFFER_SIZE, file);
        if (bytes_read == 0) {
            break;
        }
        sendto(sockfd, buffer, bytes_read, 0, (struct sockaddr *)client_addr, sizeof(*client_addr));
    }

    fclose(file);
    sendto(sockfd, "EOF", 3, 0, (struct sockaddr *)client_addr, sizeof(*client_addr)); // Send EOF signal
    printf("File sent: %s\n", filename);
}

void receive_file(int sockfd, struct sockaddr_in *client_addr, char *filename) {
    char buffer[BUFFER_SIZE];
    FILE *file = fopen(filename, "wb");
    if (!file) {
        printf("Error: Could not create file\n");
        return;
    }

    while (1) {
        int bytes_received = recvfrom(sockfd, buffer, sizeof(buffer), 0, (struct sockaddr *)client_addr, NULL);
        if (bytes_received <= 0) {
            break;
        }
        if (strncmp(buffer, "EOF", 3) == 0) {
            break; // End of file transfer
        }
        fwrite(buffer, 1, bytes_received, file);
    }

    fclose(file);
    printf("File received and saved as %s\n", filename);
}

