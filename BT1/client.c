#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>

#define PORT 8080
#define BUFFER_SIZE 1024

int main() {
    int sock = socket(AF_INET, SOCK_STREAM, 0);

    struct sockaddr_in server_addr = {0};
    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(PORT);
    server_addr.sin_addr.s_addr = inet_addr("127.0.0.1");

    connect(sock, (struct sockaddr*)&server_addr, sizeof(server_addr));

    printf("Connected to server...\n");

    char buf[BUFFER_SIZE];

    int len = recv(sock, buf, sizeof(buf) - 1, 0);
    buf[len] = 0;
    printf("%s", buf);

    while (1) {
        printf("Nhap chuoi: ");
        fgets(buf, sizeof(buf), stdin);
        buf[strcspn(buf, "\r\n")] = 0;

        send(sock, buf, strlen(buf), 0);

        if (strcmp(buf, "exit") == 0) {
            len = recv(sock, buf, sizeof(buf) - 1, 0);
            if (len > 0) {
                buf[len] = 0;
                printf("%s", buf);
            }
            break;
        }

        len = recv(sock, buf, sizeof(buf) - 1, 0);
        buf[len] = 0;
        printf("Server: %s\n", buf);
    }

    close(sock);
    return 0;
}