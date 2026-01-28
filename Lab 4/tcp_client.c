#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>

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
    struct sockaddr_in serv_addr;
    char buffer[1024];

    while (1) {
        show_menu();
        scanf("%d", &option);

        if (option == 4) {
    sock = socket(AF_INET, SOCK_STREAM, 0);

    serv_addr.sin_family = AF_INET;
    serv_addr.sin_port = htons(PORT);
    inet_pton(AF_INET, "127.0.0.1", &serv_addr.sin_addr);

    connect(sock, (struct sockaddr *)&serv_addr, sizeof(serv_addr));

    send(sock, &option, sizeof(option), 0);

    read(sock, buffer, sizeof(buffer));
    printf("\n%s", buffer);

    close(sock);
    printf("Client terminated. Goodbye 👋\n");
    break;
}


        sock = socket(AF_INET, SOCK_STREAM, 0);

        serv_addr.sin_family = AF_INET;
        serv_addr.sin_port = htons(PORT);
        inet_pton(AF_INET, "127.0.0.1", &serv_addr.sin_addr);

        if (connect(sock, (struct sockaddr *)&serv_addr, sizeof(serv_addr)) < 0) {
            perror("Connection Failed");
            return 1;
        }

        send(sock, &option, sizeof(option), 0);

        memset(buffer, 0, sizeof(buffer));
        read(sock, buffer, sizeof(buffer));

        printf("\n----- Server Response -----\n");
        printf("%s", buffer);
        printf("---------------------------\n");

        close(sock);
    }

    return 0;
}
