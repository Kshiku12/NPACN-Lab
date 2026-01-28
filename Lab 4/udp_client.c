#include <stdio.h>
#include <string.h>
#include <arpa/inet.h>
#include <unistd.h>

#define PORT 8080

void show_menu() {
    printf("\n==============================\n");
    printf("     STUDENT INFORMATION      \n");
    printf("==============================\n");
    printf("1. Registration Number\n");
    printf("2. Name of Student\n");
    printf("3. Subject Code\n");
    printf("4. Exit\n");
    printf("==============================\n");
    printf("Enter your choice: ");
}

int main() {
    int sock, option;
    struct sockaddr_in servaddr;
    char buffer[1024];
    socklen_t len = sizeof(servaddr);

    sock = socket(AF_INET, SOCK_DGRAM, 0);

    servaddr.sin_family = AF_INET;
    servaddr.sin_port = htons(PORT);
    inet_pton(AF_INET, "127.0.0.1", &servaddr.sin_addr);

    while (1) {
        show_menu();
        scanf("%d", &option);

        sendto(sock, &option, sizeof(option), 0,
               (struct sockaddr *)&servaddr, len);

        memset(buffer, 0, sizeof(buffer));
        recvfrom(sock, buffer, sizeof(buffer), 0,
                 (struct sockaddr *)&servaddr, &len);

        printf("\n----- Server Response -----\n");
        printf("%s", buffer);
        printf("---------------------------\n");

        if (option == 4) {
            printf("Client terminated. Goodbye 👋\n");
            close(sock);
            break;
        }
    }

    return 0;
}
