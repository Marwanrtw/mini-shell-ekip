#include "ocsh.h"
#include <errno.h>
static void sigchld_handler(int sig) {
    int saved_errno = errno;
    (void)sig;

    if (last_bg_pid > 0)
        waitpid(last_bg_pid, NULL, WNOHANG);

    errno = saved_errno;
}

static char *trim_leading(char *str) {
    while (*str && isspace((unsigned char)*str)) str++;
    return str;
}
static void run_rc_file(const char *path) {
    FILE *f = fopen(path, "r");
    if (!f) return;
    char buf[MAX_LINE];
    while (fgets(buf, sizeof(buf), f) != NULL) {
        buf[strcspn(buf, "\r\n")] = '\0';
        char *l = trim_leading(buf);
        if (l[0] == '\0' || l[0] == '#') continue;
        char *expanded = expand(l);
        if (!handle_assignment(expanded))
            execute_line(expanded);
        free(expanded);
    }
    fclose(f);
}

static void load_rc(void) {
    if (access(".ocshrc", R_OK) == 0) {
        run_rc_file(".ocshrc");
        return;
    }
    const char *home = getenv("HOME");
    if (home) {
        char path[1024];
        snprintf(path, sizeof(path), "%s/.ocshrc", home);
        if (access(path, R_OK) == 0)
            run_rc_file(path);
    }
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

    load_rc();
if (!interactive) {
        char *lines[4096];
        int n = 0;
        while (n < 4096 && fgets(line, sizeof(line), input) != NULL) {
            line[strcspn(line, "\r\n")] = '\0';
            lines[n++] = strdup(line);
        }
        run_script_lines(lines, n);
        for (int i = 0; i < n; i++) free(lines[i]);
        fclose(input);
        free_history();
        return 0;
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
        char *expanded = expand(clean_line);
        if (!handle_assignment(expanded))
            execute_line(expanded);
        free(expanded);
    }

    free_history();
    if (!interactive) fclose(input);
    return 0;
}
