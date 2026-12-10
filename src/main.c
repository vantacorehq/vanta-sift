#define _POSIX_C_SOURCE 200809L
#include "vanta_sift.h"
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/types.h>

#define VERSION "1.1.0"
#define PROGRAM "vanta-sift"

struct options {
    bool ignore_case, line_number, invert, count, files_with_matches, quiet;
    const char *pattern;
    size_t pattern_len;
    char **files;
    size_t file_count;
};

static void usage(FILE *stream) {
    fprintf(stream,
        "Usage: %s [OPTIONS] PATTERN [FILE ...]\n"
        "Literal line search using an x86-64 Assembly engine.\n\n"
        "  -i, --ignore-case        ASCII case-insensitive matching\n"
        "  -n, --line-number        prefix output with line numbers\n"
        "  -v, --invert-match       select non-matching lines\n"
        "  -c, --count              print selected-line counts\n"
        "  -l, --files-with-matches print each matching file once\n"
        "  -q, --quiet              suppress output; use exit status only\n"
        "  -h, --help               display this help\n"
        "      --version            display version\n\n"
        "Use '-' as a file name to read standard input.\n", PROGRAM);
}

static int parse_options(int argc, char **argv, struct options *opts) {
    bool end_options = false;
    int index = 1;
    memset(opts, 0, sizeof(*opts));
    for (; index < argc; ++index) {
        const char *arg = argv[index];
        if (!end_options && strcmp(arg, "--") == 0) {
            end_options = true;
            continue;
        }
        if (!end_options && (strcmp(arg, "-h") == 0 || strcmp(arg, "--help") == 0)) {
            usage(stdout);
            return 1;
        }
        if (!end_options && strcmp(arg, "--version") == 0) {
            printf("%s %s\n", PROGRAM, VERSION);
            return 1;
        }
        if (!end_options && arg[0] == '-' && arg[1] != '\0') {
            if (arg[1] == '-') {
                if (strcmp(arg, "--ignore-case") == 0) opts->ignore_case = true;
                else if (strcmp(arg, "--line-number") == 0) opts->line_number = true;
                else if (strcmp(arg, "--invert-match") == 0) opts->invert = true;
                else if (strcmp(arg, "--count") == 0) opts->count = true;
                else if (strcmp(arg, "--files-with-matches") == 0) opts->files_with_matches = true;
                else if (strcmp(arg, "--quiet") == 0) opts->quiet = true;
                else {
                    fprintf(stderr, "%s: unknown option: %s\n", PROGRAM, arg);
                    return -1;
                }
            } else {
                const char *flag;
                for (flag = arg + 1; *flag != '\0'; ++flag) {
                    if (*flag == 'i') opts->ignore_case = true;
                    else if (*flag == 'n') opts->line_number = true;
                    else if (*flag == 'v') opts->invert = true;
                    else if (*flag == 'c') opts->count = true;
                    else if (*flag == 'l') opts->files_with_matches = true;
                    else if (*flag == 'q') opts->quiet = true;
                    else {
                        fprintf(stderr, "%s: unknown option: -%c\n", PROGRAM, *flag);
                        return -1;
                    }
                }
            }
            continue;
        }
        break;
    }
    if (index >= argc) {
        fprintf(stderr, "%s: missing PATTERN\n", PROGRAM);
        usage(stderr);
        return -1;
    }
    opts->pattern = argv[index++];
    opts->pattern_len = strlen(opts->pattern);
    opts->files = argv + index;
    opts->file_count = (size_t)(argc - index);
    return 0;
}

static bool line_matches(const struct options *opts, const char *line, size_t length) {
    bool found = vanta_find((const unsigned char *)line, length,
        (const unsigned char *)opts->pattern, opts->pattern_len,
        opts->ignore_case ? 1 : 0) != NULL;
    return opts->invert ? !found : found;
}

static int write_selected(const struct options *opts, const char *label,
                          bool show_label, size_t line_number,
                          const char *line, size_t length) {
    if (show_label && fprintf(stdout, "%s:", label) < 0) return -1;
    if (opts->line_number && fprintf(stdout, "%zu:", line_number) < 0) return -1;
    if (length != 0 && fwrite(line, 1, length, stdout) != length) return -1;
    if (length == 0 || line[length - 1] != '\n') {
        if (fputc('\n', stdout) == EOF) return -1;
    }
    return 0;
}

static int search_stream(FILE *stream, const char *label, bool show_label,
                         const struct options *opts, bool *matched_file) {
    char *line = NULL;
    size_t capacity = 0, line_number = 0, selected = 0;
    ssize_t length;
    int result = 0;
    *matched_file = false;
    while ((length = getline(&line, &capacity, stream)) != -1) {
        ++line_number;
        if (!line_matches(opts, line, (size_t)length)) continue;
        *matched_file = true;
        ++selected;
        if (opts->files_with_matches || opts->quiet) break;
        if (!opts->count && write_selected(opts, label, show_label,
                                            line_number, line, (size_t)length) != 0) {
            fprintf(stderr, "%s: write error\n", PROGRAM);
            result = -1;
            break;
        }
    }
    if (ferror(stream)) {
        fprintf(stderr, "%s: %s: read error\n", PROGRAM, label);
        result = -1;
    }
    if (result == 0 && opts->quiet) {
        /* Quiet mode communicates exclusively through the exit status. */
    } else if (result == 0 && opts->files_with_matches && *matched_file) {
        if (fprintf(stdout, "%s\n", label) < 0) result = -1;
    } else if (result == 0 && opts->count) {
        if (show_label && fprintf(stdout, "%s:", label) < 0) result = -1;
        if (result == 0 && fprintf(stdout, "%zu\n", selected) < 0) result = -1;
    }
    free(line);
    return result;
}

int main(int argc, char **argv) {
    struct options opts;
    int parsed = parse_options(argc, argv, &opts);
    bool any_match = false, had_error = false;
    size_t file_count = opts.file_count == 0 ? 1 : opts.file_count;
    size_t i;
    if (parsed > 0) return 0;
    if (parsed < 0) return 2;

    for (i = 0; i < file_count; ++i) {
        const char *path = opts.file_count == 0 ? "-" : opts.files[i];
        const char *label = strcmp(path, "-") == 0 ? "(standard input)" : path;
        bool show_label = file_count > 1, matched = false;
        FILE *stream = strcmp(path, "-") == 0 ? stdin : fopen(path, "rb");
        int status;
        if (stream == NULL) {
            fprintf(stderr, "%s: %s: cannot open input\n", PROGRAM, path);
            had_error = true;
            continue;
        }
        status = search_stream(stream, label, show_label, &opts, &matched);
        if (stream != stdin && fclose(stream) != 0) {
            fprintf(stderr, "%s: %s: close error\n", PROGRAM, path);
            had_error = true;
        }
        if (status != 0) had_error = true;
        if (matched) {
            any_match = true;
            if (opts.quiet) break;
        }
    }
    if (fflush(stdout) == EOF) had_error = true;
    if (had_error) return 2;
    return any_match ? 0 : 1;
}
