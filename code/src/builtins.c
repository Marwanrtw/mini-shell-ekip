#include "ocsh.h"

#define MAX_HISTORY 256
static char *history_list[MAX_HISTORY];
static int history_count = 0;

void add_history_entry(const char *line) {
    if (!line || line[0] == '\0') return;
    if (history_count > 0 && strcmp(history_list[history_count - 1], line) == 0) {
        return;
    }
    if (history_count < MAX_HISTORY) {
        history_list[history_count++] = strdup(line);
    }
}

void free_history(void) {
    for (int i = 0; i < history_count; i++) {
        free(history_list[i]);
        history_list[i] = NULL;
    }
    history_count = 0;
}

int is_builtin(const char *cmd) {
    if (!cmd) return 0;
    return (strcmp(cmd, "go") == 0 ||
            strcmp(cmd, "quit") == 0 ||
            strcmp(cmd, "path") == 0 ||
            strcmp(cmd, "say") == 0 ||
            strcmp(cmd, "info") == 0 ||
            strcmp(cmd, "past") == 0 ||
            strcmp(cmd, "export") == 0 ||
            strcmp(cmd, "osinfo") == 0);
}

int exec_builtin(Command *cmd) {
    const char *name = cmd->argv[0];

    if (strcmp(name, "go") == 0) {
        char oldpwd[1024];
        int has_old = (getcwd(oldpwd, sizeof(oldpwd)) != NULL);
        const char *target = cmd->argv[1];

        if (!target) {
            target = getenv("HOME");
        } else if (strcmp(target, "-") == 0) {
            target = getenv("OLDPWD");
            if (!target) {
                fprintf(stderr, "go: OLDPWD non defini\n");
                return 1;
            }
            printf("%s\n", target);
        }

        if (!target || chdir(target) != 0) {
            perror("go");
            return 1;
        }
        if (has_old) setenv("OLDPWD", oldpwd, 1);
        char newpwd[1024];
        if (getcwd(newpwd, sizeof(newpwd)) != NULL) {
            setenv("PWD", newpwd, 1);
        }
        return 0;
    }

    if (strcmp(name, "quit") == 0) {
        int code = cmd->argv[1] ? atoi(cmd->argv[1]) : 0;
        free_history();
        exit(code);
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
        printf("=== Aide ocsh ===\n");
        printf("Builtins : go [dir|-], quit [code], path, say [texte], info, past [-c], osinfo\n");
        printf("Alias    : list (ls), show (cat), copy (cp), move (mv), del (rm), newdir (mkdir), newfile (touch)\n");
        printf("Syntaxe  : cmd1 -> cmd2 (pipe), <, >, >> (redirections), & (arriere-plan)\n");
        return 0;
    }

    if (strcmp(name, "past") == 0) {
        if (cmd->argv[1] && strcmp(cmd->argv[1], "-c") == 0) {
            free_history();
            return 0;
        }
        for (int i = 0; i < history_count; i++) {
            printf("%4d  %s\n", i + 1, history_list[i]);
        }
        return 0;
    }

    if (strcmp(name, "osinfo") == 0) {
        printf("Systèmes d'Exploitation -- UIR/ESIN\n");
        return 0;
    }

    if (strcmp(name, "export") == 0) {
        for (int i = 1; cmd->argv[i] != NULL; i++) {
            char *eq = strchr(cmd->argv[i], '=');
            if (eq) {
                *eq = '\0';
                setenv(cmd->argv[i], eq + 1, 1);
            } else {
                const char *v = get_var(cmd->argv[i]);
                if (v) setenv(cmd->argv[i], v, 1);
            }
        }
        return 0;
    }

    return 1;
}