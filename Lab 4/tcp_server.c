#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>

#define PORT 8080

void handle_reg(int sock) {
    char msg[1024];
    sprintf(msg,
            "PID: %d\nName: Rahul Sharma\nAddress: Chennai\n",
            getpid());
    send(sock, msg, strlen(msg), 0);
}

void handle_name(int sock) {
    char msg[1024];
    sprintf(msg,
            "PID: %d\nDept: CSE\nSemester: 5\nSection: A\nCourses: CN, OS, DBMS\n",
            getpid());
    send(sock, msg, strlen(msg), 0);
}

void handle_subject(int sock) {
    char msg[1024];
    sprintf(msg,
            "PID: %d\nMarks Obtained: 87\n",
            getpid());
    send(sock, msg, strlen(msg), 0);
}

int main() {
    int server_fd, new_socket, option;
    struct sockaddr_in address;
    int addrlen = sizeof(address);

    server_fd = socket(AF_INET, SOCK_STREAM, 0);

    address.sin_family = AF_INET;
    address.sin_addr.s_addr = INADDR_ANY;
    address.sin_port = htons(PORT);

    bind(server_fd, (struct sockaddr *)&address, sizeof(address));
    listen(server_fd, 5);

    printf("TCP Server running on port %d...\n", PORT);

    while (1) {
        new_socket = accept(server_fd, (struct sockaddr *)&address,
                            (socklen_t *)&addrlen);

        read(new_socket, &option, sizeof(option));

        /* 🔴 EXIT OPTION HANDLED BY PARENT */
        if (option == 4) {
            printf("\nClient requested server shutdown.\n");
            send(new_socket, "Server shutting down...\n", 24, 0);

            close(new_socket);
            close(server_fd);

            printf("Server terminated successfully.\n");
            exit(0);   // Terminates server
        }

        if (fork() == 0) {
            if (option == 1)
                handle_reg(new_socket);
            else if (option == 2)
                handle_name(new_socket);
            else if (option == 3)
                handle_subject(new_socket);
            else
                send(new_socket, "Invalid Option\n", 15, 0);

            close(new_socket);
            exit(0);
        }

        close(new_socket);
    }
}
