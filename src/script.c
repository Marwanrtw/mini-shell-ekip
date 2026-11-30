#include "ocsh.h"

static char *skip_sp(char *s) {
    while (*s && isspace((unsigned char)*s)) s++;
    return s;
}

static int starts_with(const char *line, const char *kw) {
    size_t n = strlen(kw);
    return strncmp(line, kw, n) == 0 &&
           (line[n] == '\0' || isspace((unsigned char)line[n]) || line[n] == ';');
}

static int is_opener(char *line) {
    return starts_with(line, "if") || starts_with(line, "for") || starts_with(line, "while");
}

static int is_closer(char *line) {
    return starts_with(line, "fi") || starts_with(line, "done");
}
static int find_end(char **L, int i, int e) {
    int depth = 1;
    for (int j = i + 1; j < e; j++) {
        char *l = skip_sp(L[j]);
        if (is_opener(l)) depth++;
        else if (is_closer(l)) depth--;
        if (depth == 0) return j;
    }
    return -1;
}
static int find_else(char **L, int s, int fi) {
    int depth = 0;
    for (int j = s; j < fi; j++) {
        char *l = skip_sp(L[j]);
        if (is_opener(l)) depth++;
        else if (is_closer(l)) depth--;
        else if (depth == 0 && starts_with(l, "else")) return j;
    }
    return -1;
}
static void get_header(const char *src, char *out, size_t size) {
    while (*src && isspace((unsigned char)*src)) src++;
    snprintf(out, size, "%s", src);
    char *semi = strchr(out, ';');
    if (semi) *semi = '\0';
}

static void run_simple(const char *line) {
    char *ex = expand(line);
    if (handle_assignment(ex))
        last_status = 0;
    else
        execute_line(ex);
    free(ex);
}

static void run_block(char **L, int s, int e) {
    int i = s;
    while (i < e) {
        char *line = skip_sp(L[i]);
        if (line[0] == '\0' || line[0] == '#') { i++; continue; }

        if (starts_with(line, "if")) {
            int fi = find_end(L, i, e);
            if (fi < 0) { fprintf(stderr, "erreur: 'fi' manquant\n"); return; }
            char hdr[MAX_LINE];
            get_header(line + 2, hdr, sizeof(hdr));
            int body = i + 1;
            if (body < fi && starts_with(skip_sp(L[body]), "then")) body++;
            int els = find_else(L, body, fi);
            int then_end = (els >= 0) ? els : fi;
            run_simple(hdr);
            if (last_status == 0)
                run_block(L, body, then_end);
            else if (els >= 0)
                run_block(L, els + 1, fi);
            i = fi + 1;
        } else if (starts_with(line, "while")) {
            int done = find_end(L, i, e);
            if (done < 0) { fprintf(stderr, "erreur: 'done' manquant\n"); return; }
            char hdr[MAX_LINE];
            get_header(line + 5, hdr, sizeof(hdr));
            int body = i + 1;
            if (body < done && starts_with(skip_sp(L[body]), "do")) body++;
            while (1) {
                run_simple(hdr);
                if (last_status != 0) break;
                run_block(L, body, done);
            }
            i = done + 1;
        } else if (starts_with(line, "for")) {
            int done = find_end(L, i, e);
            if (done < 0) { fprintf(stderr, "erreur: 'done' manquant\n"); return; }
            char hdr[MAX_LINE];
            get_header(line + 3, hdr, sizeof(hdr));
            char *ex = expand(hdr);
            char *words[MAX_ARGS];
            int n = 0;
            char *var = strtok(ex, " \t");
            char *in = strtok(NULL, " \t");
            if (!var || !in || strcmp(in, "in") != 0) {
                fprintf(stderr, "erreur: syntaxe de 'for'\n");
                free(ex);
                i = done + 1;
                continue;
            }
            char *w;
            while ((w = strtok(NULL, " \t")) != NULL && n < MAX_ARGS)
                words[n++] = w;
            int body = i + 1;
            if (body < done && starts_with(skip_sp(L[body]), "do")) body++;
            for (int k = 0; k < n; k++) {
                set_var(var, words[k]);
                run_block(L, body, done);
            }
            free(ex);
            i = done + 1;
        } else {
            run_simple(line);
            i++;
        }
    }
}
void run_script_lines(char **lines, int n) {
    run_block(lines, 0, n);
}