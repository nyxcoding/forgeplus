#include "nyxium.h"

int main(int argc, char *argv[]) {
    Interpreter interp;
    interp_init(&interp);

    if (argc < 2) {
        /* REPL mode */
        printf("Nyxium %s (interactive mode)\n", "0.1.0");
        printf("Type 'exit' to quit.\n\n");

        char line[4096];
        for (;;) {
            printf("nyx> ");
            fflush(stdout);
            if (!fgets(line, sizeof(line), stdin)) break;
            line[strcspn(line, "\r\n")] = '\0';
            if (strcmp(line, "exit") == 0 || strcmp(line, "quit") == 0) break;
            if (strlen(line) == 0) continue;

            interp_run_source(&interp, line);
        }
    } else {
        /* File mode */
        const char *filename = argv[1];
        FILE *f = fopen(filename, "r");
        if (!f) {
            fprintf(stderr, "[Nyxium] Error: Cannot open file '%s'\n", filename);
            return 1;
        }

        fseek(f, 0, SEEK_END);
        long size = ftell(f);
        fseek(f, 0, SEEK_SET);

        char *source = (char *)malloc(size + 1);
        fread(source, 1, size, f);
        source[size] = '\0';
        fclose(f);

        interp_run_source(&interp, source);
        free(source);
    }

    interp_free(&interp);
    return 0;
}
