#include "ocsh.h"
typedef struct s_var {
    char          *name;
    char          *value;
    struct s_var  *next;
} t_var;
static t_var *g_vars = NULL;
int last_bg_pid = 0;

void set_var(const char *name, const char *value) {
    for (t_var *v = g_vars; v; v = v->next) {
        if (strcmp(v->name, name) == 0) {
            free(v->value);
            v->value = strdup(value);
            return;
        }
    }
    t_var *n = malloc(sizeof(t_var));
    if (!n) return;
    n->name = strdup(name);
    n->value = strdup(value);
    n->next = g_vars;
    g_vars = n;
}

char *get_var(const char *name) {
    for (t_var *v = g_vars; v; v = v->next)
        if (strcmp(v->name, name) == 0)
            return v->value;
    return getenv(name);
}
int handle_assignment(char *line) {
    size_t i = 0;
    if (!(isalpha((unsigned char)line[0]) || line[0] == '_')) return 0;
    while (isalnum((unsigned char)line[i]) || line[i] == '_') i++;
    if (line[i] != '=') return 0;

    char name[256];
    if (i >= sizeof(name)) return 0;
    memcpy(name, line, i);
    name[i] = '\0';

    char *value = line + i + 1;
    if (*value == '"' || *value == '\'') {
        char q = *value++;
        char *end = strchr(value, q);
        if (end) *end = '\0';
    } else {
        char *sp = value;
        while (*sp && !isspace((unsigned char)*sp)) sp++;
        if (*sp) return 0;
    }
    set_var(name, value);
    return 1;
}

typedef struct { char *data; size_t len, cap; } Buf;

static void buf_add(Buf *b, const char *s, size_t n) {
    if (b->len + n + 1 > b->cap) {
        while (b->len + n + 1 > b->cap)
            b->cap = b->cap ? b->cap * 2 : 64;
        b->data = realloc(b->data, b->cap);
        if (!b->data) { perror("realloc"); exit(1); }
    }
    memcpy(b->data + b->len, s, n);
    b->len += n;
    b->data[b->len] = '\0';
}

static void add_var_value(Buf *b, const char *name) {
    const char *v = get_var(name);
    if (v) buf_add(b, v, strlen(v));
}

static void add_cmd_output(Buf *b, const char *cmd) {
    FILE *fp = popen(cmd, "r");
    if (!fp) { perror("popen"); return; }
    Buf out = {NULL, 0, 0};
    buf_add(&out, "", 0);
    char tmp[256];
    size_t n;
    while ((n = fread(tmp, 1, sizeof(tmp), fp)) > 0)
        buf_add(&out, tmp, n);
    pclose(fp);
    while (out.len > 0 && out.data[out.len - 1] == '\n')
        out.data[--out.len] = '\0';
    buf_add(b, out.data, out.len);
    free(out.data);
}
char *expand(const char *line) {
    Buf b = {NULL, 0, 0};
    buf_add(&b, "", 0);
    int in_single = 0;

    for (size_t i = 0; line[i]; i++) {
        char c = line[i];

        if (c == '\'') {
            in_single = !in_single;
            buf_add(&b, &c, 1);
        } else if (in_single) {
            buf_add(&b, &c, 1);
        } else if (c == '$' && line[i + 1] == '?') {
            char tmp[16];
            snprintf(tmp, sizeof(tmp), "%d", last_status);
            buf_add(&b, tmp, strlen(tmp));
            i++;
        } else if (c == '$' && line[i + 1] == '!') {
            char tmp[16];
            snprintf(tmp, sizeof(tmp), "%d", last_bg_pid);
            buf_add(&b, tmp, strlen(tmp));
            i++;
        } else if (c == '$' && line[i + 1] == '(') {
            size_t j = i + 2;
            int depth = 1;
            while (line[j] && depth > 0) {
                if (line[j] == '(') depth++;
                else if (line[j] == ')') depth--;
                j++;
            }
            if (depth != 0) { buf_add(&b, &c, 1); continue; }
            char *sub = strndup(line + i + 2, j - i - 3);
            char *sub_exp = expand(sub);      /* imbrication */
            add_cmd_output(&b, sub_exp);
            free(sub);
            free(sub_exp);
            i = j - 1;
        } else if (c == '$' && line[i + 1] == '{') {
            const char *end = strchr(line + i + 2, '}');
            if (!end) { buf_add(&b, &c, 1); continue; }
            char *name = strndup(line + i + 2, end - (line + i + 2));
            add_var_value(&b, name);
            free(name);
            i = end - line;
        } else if (c == '$' && (isalpha((unsigned char)line[i + 1]) || line[i + 1] == '_')) {
            size_t j = i + 1;
            while (isalnum((unsigned char)line[j]) || line[j] == '_') j++;
            char *name = strndup(line + i + 1, j - i - 1);
            add_var_value(&b, name);
            free(name);
            i = j - 1;
        } else if (c == '`') {
            const char *end = strchr(line + i + 1, '`');
            if (!end) { buf_add(&b, &c, 1); continue; }
            char *sub = strndup(line + i + 1, end - (line + i + 1));
            add_cmd_output(&b, sub);
            free(sub);
            i = end - line;
        } else {
            buf_add(&b, &c, 1);
        }
    }
    return b.data;
}