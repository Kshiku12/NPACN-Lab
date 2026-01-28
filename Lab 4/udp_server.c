#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <stdlib.h>

#define PORT 8080

int main() {
    int sock;
    struct sockaddr_in servaddr, cliaddr;
    socklen_t len = sizeof(cliaddr);
    int option;
    char buffer[1024];

    sock = socket(AF_INET, SOCK_DGRAM, 0);

    servaddr.sin_family = AF_INET;
    servaddr.sin_addr.s_addr = INADDR_ANY;
    servaddr.sin_port = htons(PORT);

    bind(sock, (struct sockaddr *)&servaddr, sizeof(servaddr));

    printf("UDP Server running on port %d...\n", PORT);

    while (1) {
        recvfrom(sock, &option, sizeof(option), 0,
                 (struct sockaddr *)&cliaddr, &len);

        if (option == 1) {
            sprintf(buffer,
                    "PID: %d\nName: Anjali\nAddress: Bangalore\n",
                    getpid());
        }
        else if (option == 2) {
            sprintf(buffer,
                    "PID: %d\nDept: ECE\nSemester: 6\nCourses: DSP, VLSI\n",
                    getpid());
        }
        else if (option == 3) {
            sprintf(buffer,
                    "PID: %d\nMarks Obtained: 92\n",
                    getpid());
        }
        else if (option == 4) {
            sprintf(buffer, "Server shutting down on client request...\n");

            sendto(sock, buffer, strlen(buffer), 0,
                   (struct sockaddr *)&cliaddr, len);

            printf("\nClient requested server shutdown.\n");
            printf("UDP Server terminated successfully.\n");

            close(sock);
            exit(0);   // 🔴 terminate server
        }
        else {
            sprintf(buffer, "Invalid Option\n");
        }

        sendto(sock, buffer, strlen(buffer), 0,
               (struct sockaddr *)&cliaddr, len);
    }
}
