#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>

#define PORT 1080
#define BUFFER_SIZE 512

void display_help();
void connect_to_server(char *ip);
void put_file(char *filename);
void get_file(char *filename);

int sockfd;
struct sockaddr_in server_addr;
int connected = 0; 
char mode[10] = "octet"; 

int main() {
    char command[100];

    printf("TFTP Client\n");
    printf("Type 'help' to get usage\n");

    while (1) {
        printf("tftp> ");
        fgets(command, sizeof(command), stdin);
        command[strcspn(command, "\n")] = 0; 

        if (strncmp(command, "help", 4) == 0) {
            display_help();
        } else if (strncmp(command, "connect ", 8) == 0) {
            char ip[100];
            sscanf(command, "connect %s", ip);
            connect_to_server(ip);
        } else if (strncmp(command, "put ", 4) == 0) {
            if (!connected) {
                printf("Error: Not connected to server\n");
                continue;
            }
            char filename[100];
            sscanf(command, "put %s", filename);
            put_file(filename);
        } else if (strncmp(command, "get ", 4) == 0) {
            if (!connected) {
                printf("Error: Not connected to server\n");
                continue;
            }
            char filename[100];
            sscanf(command, "get %s", filename);
            get_file(filename);
        } else if (strncmp(command, "mode ", 5) == 0) {
            sscanf(command, "mode %s", mode);
            if (strcmp(mode, "octet") == 0 || strcmp(mode, "netascii") == 0) {
                printf("Transfer mode set to %s\n", mode);
            } else {
                printf("Error: Invalid mode. Use 'octet' or 'netascii'.\n");
            }
        } else if (strcmp(command, "bye") == 0 || strcmp(command, "quit") == 0) {
            printf("Exiting TFTP client.\n");
            if (connected) close(sockfd);
            exit(0);
        } else {
            printf("Unknown command. Type 'help' for usage.\n");
        }
    }
    return 0;
}

void display_help() {
    printf("Usage:\n");
    printf("  connect <ip-address>  - Connect to TFTP server\n");
    printf("  put <filename>        - Upload a file to the server\n");
    printf("  get <filename>        - Download a file from the server\n");
    printf("  mode <octet/netascii> - Set transfer mode\n");
    printf("  bye / quit            - Exit the client\n");
}

void connect_to_server(char *ip) {
    if (connected) {
        printf("Already connected to a server.\n");
        return;
    }

    sockfd = socket(AF_INET, SOCK_DGRAM, 0);
    if (sockfd < 0) {
        perror("Socket creation failed");
        exit(EXIT_FAILURE);
    }

    memset(&server_addr, 0, sizeof(server_addr));
    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(PORT);
    inet_pton(AF_INET, ip, &server_addr.sin_addr);

    connected = 1;
    printf("Connected to %s\n", ip);
}

void put_file(char *filename) {
    char buffer[BUFFER_SIZE];
    socklen_t addr_len = sizeof(server_addr);

    FILE *file = fopen(filename, "rb");
    if (!file) {
        printf("Error: File not found\n");
        return;
    }

    snprintf(buffer, sizeof(buffer), "put %s", filename);
    sendto(sockfd, buffer, strlen(buffer), 0, (struct sockaddr *)&server_addr, addr_len);

    while (!feof(file)) {
        int bytes_read = fread(buffer, 1, BUFFER_SIZE, file);
        sendto(sockfd, buffer, bytes_read, 0, (struct sockaddr *)&server_addr, addr_len);
    }

    fclose(file);
    sendto(sockfd, "EOF", 3, 0, (struct sockaddr *)&server_addr, addr_len);
    printf("File uploaded successfully: %s\n", filename);
}

void get_file(char *filename) {
    char buffer[BUFFER_SIZE];
    socklen_t addr_len = sizeof(server_addr);

    snprintf(buffer, sizeof(buffer), "get %s", filename);
    sendto(sockfd, buffer, strlen(buffer), 0, (struct sockaddr *)&server_addr, addr_len);

    FILE *file = fopen(filename, "wb");
    if (!file) {
        printf("Error: Cannot create file\n");
        return;
    }

    while (1) {
        int bytes_received = recvfrom(sockfd, buffer, BUFFER_SIZE, 0, (struct sockaddr *)&server_addr, &addr_len);
        if (bytes_received <= 0 || strcmp(buffer, "EOF") == 0) break;
        fwrite(buffer, 1, bytes_received, file);
    }

    fclose(file);
    printf("File downloaded successfully: %s\n", filename);
    system("ls");
}

