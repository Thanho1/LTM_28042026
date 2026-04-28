#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/socket.h>
#include <sys/select.h>

#define BUF_SIZE 256

int main(int argc, char *argv[])
{
    if (argc != 4)
    {
        printf("Usage: %s <port> <remote_ip> <remote_port>\n", argv[0]);
        return 1;
    }

    int port = atoi(argv[1]);
    char *remote_ip = argv[2];
    int remote_port = atoi(argv[3]);

    int sock = socket(AF_INET, SOCK_DGRAM, 0);
    if (sock < 0)
    {
        perror("socket failed");
        return 1;
    }

    // Bind
    struct sockaddr_in local, remote;
    local.sin_family = AF_INET;
    local.sin_addr.s_addr = INADDR_ANY;
    local.sin_port = htons(port);

    if (bind(sock, (struct sockaddr *)&local, sizeof(local)) < 0)
    {
        perror("bind failed");
        return 1;
    }

    // Remote
    remote.sin_family = AF_INET;
    remote.sin_port = htons(remote_port);
    inet_pton(AF_INET, remote_ip, &remote.sin_addr);

    char buf[BUF_SIZE];

    printf("=== UDP CHAT ===\n");

    while (1)
    {
        fd_set readfds;
        FD_ZERO(&readfds);

        FD_SET(sock, &readfds);
        FD_SET(STDIN_FILENO, &readfds);

        int maxfd = sock > STDIN_FILENO ? sock : STDIN_FILENO;

        select(maxfd + 1, &readfds, NULL, NULL, NULL);

        // ===== RECEIVE =====
        if (FD_ISSET(sock, &readfds))
        {
            struct sockaddr_in from;
            socklen_t len = sizeof(from);

            int n = recvfrom(sock, buf, BUF_SIZE - 1, 0,
                             (struct sockaddr *)&from, &len);

            if (n > 0)
            {
                buf[n] = 0;

                // In tin nhắn kiểu Messenger
                printf("\nFriend: %s", buf);
                
                fflush(stdout);
            }
        }

        // ===== SEND =====
        if (FD_ISSET(STDIN_FILENO, &readfds))
        {
            if (fgets(buf, BUF_SIZE, stdin) != NULL)
            {
                sendto(sock, buf, strlen(buf), 0,
                       (struct sockaddr *)&remote, sizeof(remote));

                
                fflush(stdout);
            }
        }
    }

    close(sock);
    return 0;
}