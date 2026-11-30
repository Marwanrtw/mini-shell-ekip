#ifndef OCSH_H
#define OCSH_H

#define _POSIX_C_SOURCE 200809L

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <unistd.h>
#include <fcntl.h>
#include <signal.h>
#include <sys/wait.h>

#define MAX_LINE 2048
#define MAX_ARGS 128
#define MAX_CMDS 32

typedef struct {
    char *argv[MAX_ARGS];
    char *input_file;
    char *output_file;
    int append;
} Command;

int is_builtin(const char *cmd);
int exec_builtin(Command *cmd);
void add_history_entry(const char *line);
void free_history(void);
void resolve_alias(Command *cmd);
void execute_line(char *line);
extern int last_status;
void set_var(const char *name, const char *value);
char *get_var(const char *name);
int handle_assignment(char *line);
char *expand(const char *line);
extern int last_bg_pid;
void run_script_lines(char **lines, int n);

#endif

