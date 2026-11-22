#include "ocsh.h"

#define MAX_HISTORY 256
static char *history_list[MAX_HISTORY];
static int history_count = 0;

void add_history_entry(const char *line) {
    if (!line || line[0] == '\0') return;
    if (history_count < MAX_HISTORY) {
        history_list[history_count++] = strdup(line);
    }
}

int is_builtin(const char *cmd) {
    if (!cmd) return 0;
    return (strcmp(cmd, "go") == 0 ||
            strcmp(cmd, "quit") == 0 ||
            strcmp(cmd, "path") == 0 ||
            strcmp(cmd, "say") == 0 ||
            strcmp(cmd, "info") == 0 ||
            strcmp(cmd, "past") == 0 ||
            strcmp(cmd, "osinfo") == 0);
}

int exec_builtin(Command *cmd) {
    const char *name = cmd->argv[0];

    if (strcmp(name, "go") == 0) {
        const char *target = cmd->argv[1] ? cmd->argv[1] : getenv("HOME");
        if (!target || chdir(target) != 0) {
            perror("go");
            return 1;
        }
        return 0;
    }

    if (strcmp(name, "quit") == 0) {
        exit(0);
    }

    if (strcmp(name, "path") == 0) {
        char cwd[1024];
        if (getcwd(cwd, sizeof(cwd)) != NULL) {
            printf("%s\n", cwd);
            return 0;
        }
        perror("path");
        return 1;
    }

    if (strcmp(name, "say") == 0) {
        for (int i = 1; cmd->argv[i] != NULL; i++) {
            printf("%s%s", cmd->argv[i], cmd->argv[i + 1] ? " " : "");
        }
        printf("\n");
        return 0;
    }

    if (strcmp(name, "info") == 0) {
        printf("ocsh - Builtins: go, quit, path, say, info, past, osinfo | Pipe: ->\n");
        printf("Alias: list, show, copy, move, del, newdir, newfile\n");
        return 0;
    }

    if (strcmp(name, "past") == 0) {
        for (int i = 0; i < history_count; i++) {
            printf("%4d  %s\n", i + 1, history_list[i]);
        }
        return 0;
    }

    if (strcmp(name, "osinfo") == 0) {
        printf("Systèmes d'Exploitation -- UIR/ESIN\n");
        return 0;
    }

    return 1;
}
