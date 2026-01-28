#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>

#define PORT 8080
#define MAX 1024

// ANSI colors
#define GREEN "\033[1;32m"
#define RED "\033[1;31m"
#define CYAN "\033[1;36m"
#define YELLOW "\033[1;33m"
#define RESET "\033[0m"

void loading() {
    printf(YELLOW "Resolving");
    for (int i = 0; i < 3; i++) {
        printf(".");
        fflush(stdout);
        sleep(1);
    }
    printf("\n" RESET);
}

void menu() {
    printf(CYAN "\n========== DNS CLIENT ==========\n");
    printf("1. Resolve Domain\n");
    printf("2. Exit\n");
    printf("================================\n" RESET);
    printf("Choice: ");
}

int main() {
    while (1) {
        int choice;
        menu();
        scanf("%d", &choice);

        int sock = socket(AF_INET, SOCK_STREAM, 0);
        struct sockaddr_in serv_addr;

        serv_addr.sin_family = AF_INET;
        serv_addr.sin_port = htons(PORT);
        inet_pton(AF_INET, "127.0.0.1", &serv_addr.sin_addr);

        connect(sock, (struct sockaddr *)&serv_addr, sizeof(serv_addr));

        if (choice == 1) {
            char domain[100], buffer[MAX];
            printf("Enter domain: ");
            scanf("%s", domain);

            char request[MAX];
            sprintf(request, "RESOLVE %s", domain);
            send(sock, request, strlen(request), 0);

            loading();
            read(sock, buffer, MAX);

            printf(GREEN "\nResult\n");
            printf("-------------------------------\n");
            printf("Domain : %s\n", domain);
            printf("IP     : %s\n", buffer);
            printf("-------------------------------\n" RESET);
        }

        else if (choice == 2) {
            send(sock, "EXIT", 4, 0);
            char buffer[MAX];
            read(sock, buffer, MAX);
            printf(RED "\nServer Response: %s\n" RESET, buffer);
            close(sock);
            printf(GREEN "Client terminated.\n" RESET);
            exit(0);
        }

        else {
            printf(RED "Invalid choice!\n" RESET);
        }

        close(sock);
    }
}
