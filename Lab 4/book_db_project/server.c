#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>

#define PORT 9090
#define MAX 4096

// ANSI colors
#define GREEN  "\033[1;32m"
#define RED    "\033[1;31m"
#define CYAN   "\033[1;36m"
#define YELLOW "\033[1;33m"
#define RESET  "\033[0m"

// Utility functions
void trim(char *s) {
    int n = strlen(s);
    while (n > 0 && (s[n-1] == '\n' || s[n-1] == '\r' || s[n-1] == ' '))
        s[--n] = '\0';
}

int recv_line(int sock, char *buf) {
    int i = 0;
    char c;
    while (1) {
        int n = recv(sock, &c, 1, 0);
        if (n <= 0) return 0;
        if (c == '\n') break;
        buf[i++] = c;
    }
    buf[i] = '\0';
    return 1;
}

int authenticate(const char *user, const char *pass) {
    FILE *fp = fopen("users.txt", "r");
    if (!fp) return 0;

    char line[200];
    while (fgets(line, sizeof(line), fp)) {
        trim(line);
        char u[50], p[50];
        sscanf(line, "%[^|]|%s", u, p);
        if (strcmp(u, user) == 0 && strcmp(p, pass) == 0) {
            fclose(fp);
            return 1;
        }
    }
    fclose(fp);
    return 0;
}

typedef struct {
    char title[100];
    char author[100];
    int accession;
    int pages;
    char publisher[100];
} Book;

void insert_book(Book b) {
    FILE *fp = fopen("books.txt", "a");
    fprintf(fp, "%s|%s|%d|%d|%s\n",
            b.title, b.author, b.accession, b.pages, b.publisher);
    fclose(fp);
}

int delete_book(int acc) {
    FILE *fp = fopen("books.txt", "r");
    FILE *tmp = fopen("temp.txt", "w");
    Book b;
    int found = 0;

    if (!fp) return 0;

    while (fscanf(fp, "%[^|]|%[^|]|%d|%d|%[^\n]\n",
                  b.title, b.author, &b.accession, &b.pages, b.publisher) != EOF) {
        if (b.accession != acc)
            fprintf(tmp, "%s|%s|%d|%d|%s\n",
                    b.title, b.author, b.accession, b.pages, b.publisher);
        else found = 1;
    }

    fclose(fp);
    fclose(tmp);
    remove("books.txt");
    rename("temp.txt", "books.txt");
    return found;
}

void display_all(int sock) {
    FILE *fp = fopen("books.txt", "r");
    if (!fp) {
        send(sock, "No books found.\n", 16, 0);
        return;
    }

    char buffer[MAX];
    buffer[0] = '\0';

    char line[256];
    while (fgets(line, sizeof(line), fp)) {
        strcat(buffer, line);
    }

    send(sock, buffer, strlen(buffer), 0);
    fclose(fp);
}

void search_books(int sock, const char *key, int by_author) {
    FILE *fp = fopen("books.txt", "r");
    Book b;
    char buffer[MAX];
    buffer[0] = '\0';
    int found = 0;

    if (!fp) {
        send(sock, "No books found.\n", 16, 0);
        return;
    }

    while (fscanf(fp, "%[^|]|%[^|]|%d|%d|%[^\n]\n",
                  b.title, b.author, &b.accession, &b.pages, b.publisher) != EOF) {
        if ((by_author && strcasecmp(b.author, key) == 0) ||
            (!by_author && strcasecmp(b.title, key) == 0)) {

            strcat(buffer, b.title);
            strcat(buffer, "|");
            strcat(buffer, b.author);
            strcat(buffer, "|");

            char tmp[50];
            sprintf(tmp, "%d|%d|%s\n", b.accession, b.pages, b.publisher);
            strcat(buffer, tmp);
            found = 1;
        }
    }

    if (!found)
        send(sock, "No matching records found.\n", 27, 0);
    else
        send(sock, buffer, strlen(buffer), 0);

    fclose(fp);
}

// -------------------
// Server UI
// -------------------
void banner() {
    printf(CYAN);
    printf("========================================\n");
    printf("        BOOK DATABASE SERVER ONLINE      \n");
    printf("========================================\n");
    printf(RESET);
}

void show_connection(const char *client_ip) {
    printf(GREEN "New client connected: %s\n" RESET, client_ip);
}

void show_action(const char *action) {
    printf(YELLOW "%s\n" RESET, action);
}

int main() {
    int server_fd, client_fd;
    struct sockaddr_in addr;
    socklen_t len = sizeof(addr);
    char buffer[MAX];

    server_fd = socket(AF_INET, SOCK_STREAM, 0);
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = INADDR_ANY;
    addr.sin_port = htons(PORT);

    bind(server_fd, (struct sockaddr*)&addr, sizeof(addr));
    listen(server_fd, 5);

    banner();

    while (1) {
        client_fd = accept(server_fd, (struct sockaddr*)&addr, &len);
        show_connection(inet_ntoa(addr.sin_addr));

        memset(buffer, 0, MAX);
        recv_line(client_fd, buffer);

        if (strncmp(buffer, "LOGIN ", 6) == 0) {
            char creds[100];
            strcpy(creds, buffer + 6);

            char *u = strtok(creds, "|");
            char *p = strtok(NULL, "|");

            if (u && p && authenticate(u, p)) {
                send(client_fd, "LOGIN_SUCCESS\n", 14, 0);
                show_action("User authenticated successfully.");
            } else {
                send(client_fd, "LOGIN_FAILED\n", 13, 0);
                show_action("Authentication failed.");
                close(client_fd);
                continue;
            }
        }

        while (1) {
            memset(buffer, 0, MAX);
            if (!recv_line(client_fd, buffer)) break;

            if (strcmp(buffer, "EXIT") == 0) {
                send(client_fd, "SERVER_TERMINATING\n", 19, 0);
                close(client_fd);
                close(server_fd);
                printf(RED "\nServer terminated.\n" RESET);
                exit(0);
            }
            else if (strncmp(buffer, "INSERT ", 7) == 0) {
                Book b;
                sscanf(buffer + 7, "%[^|]|%[^|]|%d|%d|%[^\n]",
                       b.title, b.author, &b.accession, &b.pages, b.publisher);
                insert_book(b);
                send(client_fd, "Book inserted successfully.\n", 28, 0);
                show_action("Insert operation completed.");
            }
            else if (strncmp(buffer, "DELETE ", 7) == 0) {
                int acc;
                sscanf(buffer + 7, "%d", &acc);
                if (delete_book(acc))
                    send(client_fd, "Book deleted successfully.\n", 27, 0);
                else
                    send(client_fd, "Book not found.\n", 16, 0);
                show_action("Delete operation completed.");
            }
            else if (strcmp(buffer, "DISPLAY") == 0) {
                display_all(client_fd);
                show_action("Display operation completed.");
            }
            else if (strncmp(buffer, "SEARCH_AUTHOR ", 14) == 0) {
                search_books(client_fd, buffer + 14, 1);
                show_action("Search by author completed.");
            }
            else if (strncmp(buffer, "SEARCH_TITLE ", 13) == 0) {
                search_books(client_fd, buffer + 13, 0);
                show_action("Search by title completed.");
            }
        }
        close(client_fd);
    }
    return 0;
}
