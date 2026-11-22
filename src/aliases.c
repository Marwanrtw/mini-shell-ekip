#include "ocsh.h"

void resolve_alias(Command *cmd) {
    if (!cmd || !cmd->argv[0]) return;

    struct {
        const char *ocsh_name;
        const char *bash_name;
    } aliases[] = {
        {"list",    "ls"},
        {"show",    "cat"},
        {"copy",    "cp"},
        {"move",    "mv"},
        {"del",     "rm"},
        {"newdir",  "mkdir"},
        {"newfile", "touch"},
        {NULL,      NULL}
    };

    for (int i = 0; aliases[i].ocsh_name != NULL; i++) {
        if (strcmp(cmd->argv[0], aliases[i].ocsh_name) == 0) {
            cmd->argv[0] = (char *)aliases[i].bash_name;
            return;
        }
    }
}
