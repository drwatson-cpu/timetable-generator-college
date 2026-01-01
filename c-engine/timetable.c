#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX_LINE 256

void read_subjects() {
    FILE *fp = fopen("../data/subjects.txt", "r");
    char line[MAX_LINE];

    printf("Subjects Loaded:\n");

    while (fgets(line, sizeof(line), fp)) {
        char *name = strtok(line, "|");
        char *type = strtok(NULL, "|");
        char *teacher = strtok(NULL, "|");
        char *duration = strtok(NULL, "|");
        char *batch = strtok(NULL, "|");

        printf("%s | %s | %s | %s | %s\n",
               name, type, teacher, duration, batch);
    }

    fclose(fp);
}

int main() {
    FILE *out = fopen("../data/timetable.txt", "w");

    read_subjects();

    fprintf(out, "TIMETABLE GENERATED SUCCESSFULLY\n");
    fprintf(out, "Placeholder output\n");

    fclose(out);
    return 0;
}
