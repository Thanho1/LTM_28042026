#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/select.h>

#define PORT 9000
#define MAX_CLIENTS 100
#define BUFFER_SIZE 1024
#define MAX_TOPICS 20

int clients[MAX_CLIENTS];
char topics[MAX_CLIENTS][MAX_TOPICS][50];
int topic_count[MAX_CLIENTS];
int nClients = 0;

// kiểm tra đã SUB 
int is_subscribed(int i, char *topic) {
    for (int j = 0; j < topic_count[i]; j++) {
        if (strcmp(topics[i][j], topic) == 0)
            return 1;
    }
    return 0;
}

// thêm topic 
void add_topic(int i, char *topic) {
    if (!is_subscribed(i, topic) && topic_count[i] < MAX_TOPICS) {
        strcpy(topics[i][topic_count[i]++], topic);
    }
}

// xóa topic 
void remove_topic(int i, char *topic) {
    for (int j = 0; j < topic_count[i]; j++) {
        if (strcmp(topics[i][j], topic) == 0) {
            // dồn mảng
            for (int k = j; k < topic_count[i] - 1; k++) {
                strcpy(topics[i][k], topics[i][k + 1]);
            }
            topic_count[i]--;
            return;
        }
    }
}

// xóa client
void removeClient(int i) {
    close(clients[i]);

    if (i < nClients - 1) {
        clients[i] = clients[nClients - 1];
        topic_count[i] = topic_count[nClients - 1];
        memcpy(topics[i], topics[nClients - 1], sizeof(topics[i]));
    }
    nClients--;
}

int main() {
    int listener = socket(AF_INET, SOCK_STREAM, 0);

    struct sockaddr_in addr = {0};
    addr.sin_family = AF_INET;
    addr.sin_port = htons(PORT);
    addr.sin_addr.s_addr = INADDR_ANY;

    bind(listener, (struct sockaddr*)&addr, sizeof(addr));
    listen(listener, 5);

    printf("Server running on port %d...\n", PORT);

    fd_set readfds;
    char buf[BUFFER_SIZE];

    while (1) {
        FD_ZERO(&readfds);
        FD_SET(listener, &readfds);
        int maxfd = listener;

        for (int i = 0; i < nClients; i++) {
            FD_SET(clients[i], &readfds);
            if (clients[i] > maxfd) maxfd = clients[i];
        }

        select(maxfd + 1, &readfds, NULL, NULL, NULL);

        //  client mới 
        if (FD_ISSET(listener, &readfds)) {
            int client = accept(listener, NULL, NULL);

            if (nClients < MAX_CLIENTS) {
                clients[nClients] = client;
                topic_count[nClients] = 0;
                nClients++;
                printf("New client connected\n");
            } else {
                close(client);
            }
        }

        // xử lý client 
        for (int i = 0; i < nClients; i++) {
            if (FD_ISSET(clients[i], &readfds)) {

                int ret = recv(clients[i], buf, BUFFER_SIZE - 1, 0);
                if (ret <= 0) {
                    printf("Client disconnected\n");
                    removeClient(i);
                    i--;
                    continue;
                }

                buf[ret] = 0;
                buf[strcspn(buf, "\r\n")] = 0;

                printf("Received: %s\n", buf);

                // SUB 
                if (strncmp(buf, "SUB ", 4) == 0) {
                    char topic[50];
                    sscanf(buf + 4, "%49s", topic);

                    add_topic(i, topic);

                    char msg[100];
                    snprintf(msg, sizeof(msg),
                             "Subscribed to %s\n", topic);

                    send(clients[i], msg, strlen(msg), 0);
                }

                //  UNSUB 
                else if (strncmp(buf, "UNSUB ", 6) == 0) {
                    char topic[50];
                    sscanf(buf + 6, "%49s", topic);

                    remove_topic(i, topic);

                    char msg[100];
                    snprintf(msg, sizeof(msg),
                             "Unsubscribed from %s\n", topic);

                    send(clients[i], msg, strlen(msg), 0);
                }

                // PUB 
                else if (strncmp(buf, "PUB ", 4) == 0) {
                    char topic[50];
                    char message[BUFFER_SIZE];

                    sscanf(buf + 4, "%49s %1023[^\n]", topic, message);

                    char sendbuf[BUFFER_SIZE];

                    int max_msg_len = sizeof(sendbuf) - strlen(topic) - 5;

                    snprintf(sendbuf, sizeof(sendbuf),
                             "[%s] %.*s\n", topic, max_msg_len, message);

                    for (int j = 0; j < nClients; j++) {
                        if (is_subscribed(j, topic)) {
                            send(clients[j], sendbuf,
                                 strlen(sendbuf), 0);
                        }
                    }
                }

                else {
                    char *err = "Lenh khong hop le!\n";
                    send(clients[i], err, strlen(err), 0);
                }
            }
        }
    }

    return 0;
}