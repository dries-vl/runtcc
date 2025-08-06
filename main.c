// cc main.c -ltcc -o run
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <libtcc.h>

#define BUF_SZ   512
#define ARG_MAX   64

static void quit(const char *msg) {
    fprintf(stderr, "%s\n", msg);
    exit(1);
}

int main(int argc, char **argv) {
    FILE *fp = fopen("main.c", "r");
    if (!fp) quit("cannot open main.c");
	
    char line[BUF_SZ];
    if (!fgets(line, sizeof line, fp)) quit("empty main.c");
    if (strncmp(line, "// cc", 5) && strncmp(line, "// tcc", 6)) quit("first line is not a comment containing the compile command");
    fclose(fp);
    char *p = line;
    if (!strncmp(p, "//", 2)) p += 2;
    while (*p == ' ' || *p == '\t') ++p;

    char *arg[ARG_MAX];
    int   n = 0;
    for (char *tok = strtok(p, " \t\r\n"); tok && n < ARG_MAX; tok = strtok(NULL, " \t\r\n")) {
        arg[n++] = tok;
	}

    TCCState *cc = tcc_new();
    if (!cc) quit("tcc_new failed");

    tcc_set_output_type(cc, TCC_OUTPUT_MEMORY);
    tcc_add_include_path(cc, "tcc/include");
    tcc_add_library_path(cc, "tcc");

    for (int i = 0; i < n; ++i) {
        char *t = arg[i];
        if (!strcmp(t, "tcc") || (!strcmp(t, "cc")) || !strcmp(t, "-run")) continue;
        if (t[0] == '-' && t[1] == 'I') tcc_add_include_path(cc, t + 2);
        else if (t[0] == '-' && t[1] == 'L') tcc_add_library_path(cc, t + 2);
        else if (t[0] == '-' && t[1] == 'l') tcc_add_library(cc, t + 2);
        else if (strstr(t, ".c")) {
            if (tcc_add_file(cc, t) == -1) quit("compile error");
        }
    }

    if (tcc_relocate(cc) < 0) quit("relocate failed");

    int (*script_main)(int, char**) = tcc_get_symbol(cc, "main");
    if (!script_main) quit("no main symbol");

    return script_main(argc, argv);
}
