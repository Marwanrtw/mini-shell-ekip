#include "ocsh.h"
#include <errno.h>
int last_status = 0;
#define MAX_BG_PROCS 1024
static volatile sig_atomic_t bg_pids[MAX_BG_PROCS];
void reap_background(void) {
    for (int i = 0; i < MAX_BG_PROCS; i++) {
        if (bg_pids[i] > 0) {
            if (waitpid(bg_pids[i], NULL, WNOHANG) > 0)
                bg_pids[i] = 0;
        }
    }
}
static void register_background(pid_t pid) {
    for (int i = 0; i < MAX_BG_PROCS; i++) {
        if (bg_pids[i] == 0) {
            bg_pids[i] = pid;
            return;
        }
    }
    fprintf(stderr, "Background process table full\n");
}
static void parse_single_command(char *segment, Command *cmd) {
    memset(cmd, 0, sizeof(Command));
    int argc = 0;
    char *tok = strtok(segment, " \t\r\n");

    while (tok != NULL && argc < MAX_ARGS - 1) {
        if (strcmp(tok, "<") == 0) {
            tok = strtok(NULL, " \t\r\n");
            if (tok) cmd->input_file = tok;
        } else if (strcmp(tok, ">") == 0) {
            tok = strtok(NULL, " \t\r\n");
            if (tok) {
                cmd->output_file = tok;
                cmd->append = 0;
            }
        } else if (strcmp(tok, ">>") == 0) {
            tok = strtok(NULL, " \t\r\n");
            if (tok) {
                cmd->output_file = tok;
                cmd->append = 1;
            }
        } else {
            cmd->argv[argc++] = tok;
        }
        tok = strtok(NULL, " \t\r\n");
    }
    cmd->argv[argc] = NULL;
    resolve_alias(cmd);
}

static void apply_redirections(const Command *cmd) {
    if (cmd->input_file) {
        int fd = open(cmd->input_file, O_RDONLY);
        if (fd < 0) { perror("open <"); _exit(1); }
        dup2(fd, STDIN_FILENO);
        close(fd);
    }
    if (cmd->output_file) {
        int flags = O_WRONLY | O_CREAT | (cmd->append ? O_APPEND : O_TRUNC);
        int fd = open(cmd->output_file, flags, 0644);
        if (fd < 0) { perror("open >"); _exit(1); }
        dup2(fd, STDOUT_FILENO);
        close(fd);
    }
}

void execute_line(char *line) {
    int background = 0;
    size_t len = strlen(line);
    while (len > 0 && (line[len - 1] == ' ' || line[len - 1] == '\t' || line[len - 1] == '\n')) {
        line[--len] = '\0';
    }
    if (len > 0 && line[len - 1] == '&') {
        background = 1;
        line[--len] = '\0';
    }

    char *segments[MAX_CMDS];
    int num_cmds = 0;
    char *cursor = line;
    char *arrow = NULL;

    while ((arrow = strstr(cursor, "->")) != NULL && num_cmds < MAX_CMDS - 1) {
        *arrow = '\0';
        segments[num_cmds++] = cursor;
        cursor = arrow + 2;
    }
    segments[num_cmds++] = cursor;

    Command cmds[MAX_CMDS];
    for (int i = 0; i < num_cmds; i++) {
        parse_single_command(segments[i], &cmds[i]);
        if (cmds[i].argv[0] == NULL) return;
    }

    if (num_cmds == 1 && is_builtin(cmds[0].argv[0]) && !cmds[0].input_file && !cmds[0].output_file) {
        last_status = exec_builtin(&cmds[0]);
        return;
    }

    int prev_fd = -1;
    pid_t pids[MAX_CMDS];

    for (int i = 0; i < num_cmds; i++) {
        int pipefd[2] = {-1, -1};
        if (i < num_cmds - 1 && pipe(pipefd) < 0) {
            perror("pipe");
            return;
        }

        pids[i] = fork();
        if (pids[i] < 0) {
            perror("fork");
            return;
        }

        if (pids[i] == 0) {
            signal(SIGINT, SIG_DFL);
            if (prev_fd != -1) {
                dup2(prev_fd, STDIN_FILENO);
                close(prev_fd);
            }
            if (i < num_cmds - 1) {
                close(pipefd[0]);
                dup2(pipefd[1], STDOUT_FILENO);
                close(pipefd[1]);
            }
            apply_redirections(&cmds[i]);

               if (is_builtin(cmds[i].argv[0])) {
                int status = exec_builtin(&cmds[i]);
                fflush(stdout);
                _exit(status);
            }          
            execvp(cmds[i].argv[0], cmds[i].argv);
            perror(cmds[i].argv[0]);
            _exit(127);
        }

        if (prev_fd != -1) close(prev_fd);
        if (i < num_cmds - 1) {
            close(pipefd[1]);
            prev_fd = pipefd[0];
        }
    }
    if (background) {
        sigset_t mask, oldmask;
sigemptyset(&mask);
sigaddset(&mask, SIGCHLD);
sigprocmask(SIG_BLOCK, &mask, &oldmask);
        for (int i = 0; i < num_cmds; i++)
            register_background(pids[i]);

        reap_background();
        sigprocmask(SIG_SETMASK, &oldmask, NULL);

        last_bg_pid = pids[num_cmds - 1];
        printf("[bg] pid %d\n", pids[num_cmds - 1]);
    } else {
        for (int i = 0; i < num_cmds; i++) {
            int status;
            while (waitpid(pids[i], &status, 0) == -1) {
                if (errno == EINTR)
                    continue;
                perror("waitpid");
                last_status = 1;
                return;
            }
            if (i == num_cmds - 1) {
                if (WIFEXITED(status))
                    last_status = WEXITSTATUS(status);
                else if (WIFSIGNALED(status))
                    last_status = 128 + WTERMSIG(status);
            }
        }
    }
}
