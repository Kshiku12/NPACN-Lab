#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <signal.h>
#include <time.h>

#define PORT 8080
#define MAX 1024
#define CACHE_SIZE 10

// ANSI colors
#define GREEN "\033[1;32m"
#define RED "\033[1;31m"
#define CYAN "\033[1;36m"
#define RESET "\033[0m"

typedef struct {
    char domain[100];
    char ip[50];
} Cache;

Cache cache[CACHE_SIZE];
int cache_count = 0;
int server_fd;

void banner() {
    printf(CYAN);
    printf("=====================================\n");
    printf("          DNS SERVER ONLINE           \n");
    printf("=====================================\n");
    printf(RESET);
}

void log_query(const char *domain, const char *result) {
    FILE *log = fopen("dns_log.txt", "a");
    time_t now = time(NULL);
    fprintf(log, "%s | %s -> %s\n", ctime(&now), domain, result);
    fclose(log);
}

char* check_cache(const char *domain) {
    for (int i = 0; i < cache_count; i++)
        if (strcmp(cache[i].domain, domain) == 0)
            return cache[i].ip;
    return NULL;
}

void add_cache(const char *domain, const char *ip) {
    if (cache_count < CACHE_SIZE) {
        strcpy(cache[cache_count].domain, domain);
        strcpy(cache[cache_count].ip, ip);
        cache_count++;
    }
}

void shutdown_server() {
    printf(RED "\nServer shutting down gracefully...\n" RESET);
    close(server_fd);
    exit(0);
}

int main() {
    struct sockaddr_in address;
    int addrlen = sizeof(address);

    server_fd = socket(AF_INET, SOCK_STREAM, 0);

    address.sin_family = AF_INET;
    address.sin_addr.s_addr = INADDR_ANY;
    address.sin_port = htons(PORT);

    bind(server_fd, (struct sockaddr *)&address, sizeof(address));
    listen(server_fd, 5);

    banner();

    while (1) {
        int new_socket = accept(server_fd, (struct sockaddr *)&address, (socklen_t *)&addrlen);

        if (fork() == 0) {
            char buffer[MAX], domain[MAX], response[MAX];
            read(new_socket, buffer, MAX);

            if (strcmp(buffer, "EXIT") == 0) {
                write(new_socket, "SERVER_SHUTDOWN", 15);
                close(new_socket);
                shutdown_server();
            }

            sscanf(buffer, "RESOLVE %s", domain);
            printf(GREEN "Query: %s\n" RESET, domain);

            char *cached = check_cache(domain);
            if (cached) {
                strcpy(response, cached);
                printf(CYAN "Cache HIT\n" RESET);
            } else {
                FILE *db = fopen("database.txt", "r");
                char d[100], ip[50];
                int found = 0;

                while (fscanf(db, "%s %s", d, ip) != EOF) {
                    if (strcmp(d, domain) == 0) {
                        strcpy(response, ip);
                        add_cache(domain, ip);
                        found = 1;
                        break;
                    }
                }
                fclose(db);

                if (!found)
                    strcpy(response, "Domain not found");

                printf(CYAN "Cache MISS\n" RESET);
            }

            log_query(domain, response);
            write(new_socket, response, strlen(response));
            close(new_socket);
            exit(0);
        }

        close(new_socket);
    }
}
