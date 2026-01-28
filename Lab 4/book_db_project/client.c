#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <termios.h>
#include <arpa/inet.h>

#define PORT 9090
#define MAX 4096

// Terminal colors
#define CYAN   "\033[1;36m"
#define GREEN  "\033[1;32m"
#define YELLOW "\033[1;33m"
#define RED    "\033[1;31m"
#define RESET  "\033[0m"

void trim(char *s) {
    int n = strlen(s);
    while (n > 0 && (s[n-1] == '\n' || s[n-1] == '\r'))
        s[--n] = '\0';
}

void clear_screen() {
    printf("\033[2J\033[H");
}

void header() {
    clear_screen();
    printf(CYAN);
    printf("==============================================\n");
    printf("             BOOK DATABASE CLIENT             \n");
    printf("==============================================\n");
    printf(RESET);
}

void menu() {
    printf(CYAN "\n================== MENU ==================\n");
    printf("1. Insert New Book\n");
    printf("2. Delete Book\n");
    printf("3. Display All Books\n");
    printf("4. Search Book\n");
    printf("5. Exit\n");
    printf("==========================================\n" RESET);
    printf("Choice: ");
}

void loading() {
    printf(YELLOW "Processing");
    for (int i = 0; i < 3; i++) {
        printf(".");
        fflush(stdout);
        sleep(1);
    }
    printf("\n" RESET);
}

void get_password(char *password) {
    struct termios oldt, newt;
    tcgetattr(STDIN_FILENO, &oldt);
    newt = oldt;
    newt.c_lflag &= ~(ECHO);
    tcsetattr(STDIN_FILENO, TCSANOW, &newt);

    scanf("%s", password);

    tcsetattr(STDIN_FILENO, TCSANOW, &oldt);
    printf("\n");
}

void print_table(char *data) {
    printf(GREEN "\n=================================================================================================================\n");
    printf("| %-20s | %-20s | %-10s | %-10s | %-20s |\n",
           "Title", "Author", "Accession", "Pages", "Publisher");
    printf("=================================================================================================================\n" RESET);

    char *line = strtok(data, "\n");
    while (line) {
        char title[50], author[50], acc[10], pages[10], publisher[50];

        sscanf(line, "%[^|]|%[^|]|%[^|]|%[^|]|%[^\n]",
               title, author, acc, pages, publisher);

        printf("| %-20s | %-20s | %-10s | %-10s | %-20s |\n",
               title, author, acc, pages, publisher);

        line = strtok(NULL, "\n");
    }

    printf(GREEN "=================================================================================================================\n" RESET);
}

int main() {
    header();

    int sock;
    struct sockaddr_in serv;
    char buffer[MAX];

    sock = socket(AF_INET, SOCK_STREAM, 0);
    serv.sin_family = AF_INET;
    serv.sin_port = htons(PORT);
    inet_pton(AF_INET, "127.0.0.1", &serv.sin_addr);

    connect(sock, (struct sockaddr*)&serv, sizeof(serv));

    // Login
    char user[50], pass[50];
    printf("Username: ");
    scanf("%s", user);

    printf("Password: ");
    get_password(pass);

    sprintf(buffer, "LOGIN %s|%s\n", user, pass);
    send(sock, buffer, strlen(buffer), 0);
    memset(buffer, 0, MAX);
    recv(sock, buffer, MAX, 0);

    trim(buffer);
    if (strcmp(buffer, "LOGIN_SUCCESS") != 0) {
        printf(RED "\n❌ Authentication failed.\n" RESET);
        close(sock);
        return 0;
    }

    printf(GREEN "\n✅ Login successful!\n" RESET);

    while (1) {
        menu();
        int choice;
        scanf("%d", &choice);
        getchar();

        if (choice == 5) {
            send(sock, "EXIT\n", 5, 0);
            recv(sock, buffer, MAX, 0);
            trim(buffer);
            printf(RED "\n%s\n" RESET, buffer);
            close(sock);
            break;
        }

        if (choice == 1) {
            char title[100], author[100], publisher[100];
            int acc, pages;

            printf("Title: ");
            fgets(title, 100, stdin);
            printf("Author: ");
            fgets(author, 100, stdin);
            printf("Accession#: ");
            scanf("%d", &acc);
            printf("Pages: ");
            scanf("%d", &pages);
            getchar();
            printf("Publisher: ");
            fgets(publisher, 100, stdin);

            trim(title);
            trim(author);
            trim(publisher);

            sprintf(buffer, "INSERT %s|%s|%d|%d|%s\n",
                    title, author, acc, pages, publisher);
        }
        else if (choice == 2) {
            int acc;
            printf("Accession#: ");
            scanf("%d", &acc);
            sprintf(buffer, "DELETE %d\n", acc);
        }
        else if (choice == 3) {
            strcpy(buffer, "DISPLAY\n");
        }
        else if (choice == 4) {
            int opt;
            char key[100];
            printf("1. Search by Title\n2. Search by Author\nChoice: ");
            scanf("%d", &opt);
            getchar();
            printf("Search: ");
            fgets(key, 100, stdin);
            trim(key);

            sprintf(buffer, opt == 1 ? "SEARCH_TITLE %s\n" : "SEARCH_AUTHOR %s\n", key);
        }
        else {
            printf(RED "Invalid choice!\n" RESET);
            continue;
        }

        send(sock, buffer, strlen(buffer), 0);
        loading();
        memset(buffer, 0, MAX);
        recv(sock, buffer, MAX, 0);

        if (choice == 3 || choice == 4) {
            print_table(buffer);
        } else {
            printf(GREEN "\n%s\n" RESET, buffer);
        }
    }

    return 0;
}
