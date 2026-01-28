#include <stdio.h>

int main() {
    FILE *fp = fopen("users.txt", "w");
    if (!fp) {
        printf("Error creating users.txt\n");
        return 1;
    }

    fprintf(fp, "admin|admin123\n");
    fprintf(fp, "user|user123\n");
    fclose(fp);

    printf("users.txt created successfully!\n");
    return 0;
}
