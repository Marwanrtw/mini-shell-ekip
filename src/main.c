#include "ocsh.h"

static void sigchld_handler(int sig) {
    (void)sig;
    while (waitpid(-1, NULL, WNOHANG) > 0) {}
}

static char *trim_leading(char *str) {
    while (*str && isspace((unsigned char)*str)) str++;
    return str;
}

int main(int argc, char **argv) {
    char line[MAX_LINE];

    signal(SIGINT, SIG_IGN);
    struct sigaction sa;
    memset(&sa, 0, sizeof(sa));
    sa.sa_handler = sigchld_handler;
    sa.sa_flags = SA_RESTART | SA_NOCLDSTOP;
    sigaction(SIGCHLD, &sa, NULL);

    FILE *input = stdin;
    int interactive = 1;
    if (argc > 1) {
        input = fopen(argv[1], "r");
        if (!input) {
            perror(argv[1]);
            return 1;
        }
        interactive = 0;
    }

    while (1) {
        if (interactive) {
            printf("ocsh> ");
            fflush(stdout);
        }

        if (fgets(line, sizeof(line), input) == NULL) {
            if (interactive) printf("\n");
            break;
        }

        line[strcspn(line, "\r\n")] = '\0';
        char *clean_line = trim_leading(line);
        if (clean_line[0] == '\0' || clean_line[0] == '#') continue;

        add_history_entry(clean_line);
        execute_line(clean_line);
    }

    free_history();
    if (!interactive) fclose(input);
    return 0;
}
