#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/wait.h>
#include <signal.h>

#define PORT 8080
#define BUFFER_SIZE 1024

int client_count = 0;

// ===== TRIM =====
void trim(char *str) {
    str[strcspn(str, "\r\n")] = 0;

    int len = strlen(str);
    while (len > 0 && str[len - 1] == ' ') {
        str[len - 1] = 0;
        len--;
    }
}

// ===== ENCRYPT =====
void encrypt(char *input, char *output) {
    for (int i = 0; input[i]; i++) {
        char c = input[i];

        if (c >= 'a' && c <= 'y') output[i] = c + 1;
        else if (c == 'z') output[i] = 'a';
        else if (c >= 'A' && c <= 'Y') output[i] = c + 1;
        else if (c == 'Z') output[i] = 'A';
        else if (c >= '0' && c <= '9') output[i] = '9' - c + '0';
        else output[i] = c;
    }
}

// ===== HANDLE CLIENT =====
void handle_client(int client_socket) {
    char buf[BUFFER_SIZE];
    char result[BUFFER_SIZE];

    char welcome[200];
    snprintf(welcome, sizeof(welcome),
             "Xin chao. Hien co %d clients dang ket noi.\n",
             client_count);

    send(client_socket, welcome, strlen(welcome), 0);

    while (1) {
        int len = recv(client_socket, buf, sizeof(buf) - 1, 0);
        if (len <= 0) break;

        buf[len] = 0;
        trim(buf);

        if (strcmp(buf, "exit") == 0) {
            char *bye = "Tam biet!\n";
            send(client_socket, bye, strlen(bye), 0);
            break;
        }

        encrypt(buf, result);
        result[strlen(buf)] = 0;

        send(client_socket, result, strlen(result), 0);
    }

    close(client_socket);
    exit(0); // 🔥 QUAN TRỌNG: báo cho cha biết
}

// ===== SIGNAL HANDLER =====
void handle_sigchld(int sig) {
    int status;
    while (waitpid(-1, &status, WNOHANG) > 0) {
        client_count--;
        printf("Client disconnected. Current: %d\n", client_count);
    }
}

int main() {
    signal(SIGCHLD, handle_sigchld);

    int listener = socket(AF_INET, SOCK_STREAM, 0);

    struct sockaddr_in addr = {0};
    addr.sin_family = AF_INET;
    addr.sin_port = htons(PORT);
    addr.sin_addr.s_addr = INADDR_ANY;

    bind(listener, (struct sockaddr*)&addr, sizeof(addr));
    listen(listener, 5);

    printf("Server running on port %d...\n", PORT);

    while (1) {
        int client = accept(listener, NULL, NULL);
        if (client < 0) continue;

        client_count++;
        printf("New client connected. Current: %d\n", client_count);

        if (fork() == 0) {
            close(listener);
            handle_client(client);
        }

        close(client);
    }

    return 0;
}