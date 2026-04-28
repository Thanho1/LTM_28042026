#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <poll.h>

#define PORT 9000
#define BUFFER_SIZE 1024

int main() {
    int sock = socket(AF_INET, SOCK_STREAM, 0);

    struct sockaddr_in server = {0};
    server.sin_family = AF_INET;
    server.sin_port = htons(PORT);
    server.sin_addr.s_addr = inet_addr("127.0.0.1");

    connect(sock, (struct sockaddr*)&server, sizeof(server));

    printf("Connected to server...\n");

    struct pollfd fds[2];
    fds[0].fd = STDIN_FILENO;
    fds[0].events = POLLIN;
    fds[1].fd = sock;
    fds[1].events = POLLIN;

    char buf[BUFFER_SIZE];

    while (1) {
        poll(fds, 2, -1);

        if (fds[0].revents & POLLIN) {
            fgets(buf, sizeof(buf), stdin);
            send(sock, buf, strlen(buf), 0);
        }

        if (fds[1].revents & POLLIN) {
            int len = recv(sock, buf, sizeof(buf) - 1, 0);
            if (len <= 0) break;

            buf[len] = 0;
            printf("%s", buf);
        }
    }

    close(sock);
    return 0;
}