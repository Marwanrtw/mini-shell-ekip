#include "ocsh.h"

static void sigchld_handler(int sig) {
    (void)sig;
    while (waitpid(-1, NULL, WNOHANG) > 0) {}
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

        line[strcspn(line, "\n")] = '\0';
        if (line[0] == '\0' || line[0] == '#') continue;

        add_history_entry(line);
        execute_line(line);
    }

    if (!interactive) fclose(input);
    return 0;
}
