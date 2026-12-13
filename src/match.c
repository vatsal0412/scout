#include "scout_internal.h"
#include <ctype.h>
#include <stdio.h>
#include <string.h>

#define ANSI_MAGENTA "\033[35m"
#define ANSI_GREEN   "\033[32m"
#define ANSI_MATCH   "\033[1;31m"
#define ANSI_RESET   "\033[0m"

static int is_binary_file(FILE *fp) {
    unsigned char buf[512];
    size_t n = fread(buf, 1, sizeof(buf), fp);
    int has_nul = (n > 0 && memchr(buf, '\0', n) != NULL);
    rewind(fp);
    return has_nul;
}

static int str_eq_ci(const char *a, const char *b) {
    while (*a && *b) {
        if (tolower((unsigned char)*a) != tolower((unsigned char)*b)) return 0;
        a++;
        b++;
    }
    return *a == *b;
}

void scout_to_lower_copy(char *dst, const char *src, size_t dst_size) {
    size_t i = 0;
    while (i + 1 < dst_size && src[i] != '\0') {
        dst[i] = (char)tolower((unsigned char)src[i]);
        i++;
    }
    dst[i] = '\0';
}

static const char *prepare_target(const char *orig, char *lower_buf, size_t buf_size, const ScoutOptions *opts) {
    if (!opts->ignore_case) return orig;
    scout_to_lower_copy(lower_buf, orig, buf_size);
    return lower_buf;
}

static void print_highlighted(const char *orig, const char *search_buf, const char *pattern, int use_color) {
    size_t pat_len = strlen(pattern);
    if (!use_color || pat_len == 0) {
        printf("%s", orig);
        return;
    }

    const char* cur_orig = orig, * cur_search = search_buf, * hit;

    while ((hit = strstr(cur_search, pattern)) != NULL) {
        size_t prefix = (size_t)(hit - cur_search);
        printf("%.*s" ANSI_MATCH "%.*s" ANSI_RESET,
            (int) prefix, cur_orig,
            (int) pat_len, cur_orig + prefix);
        cur_orig += prefix + pat_len;
        cur_search += prefix + pat_len;
    }
    printf("%s", cur_orig);
}

int scout_matches_extension(const char *path, const ScoutOptions *opts) {
    const char *ext_filter = opts->ext_filter;
    if (!ext_filter || ext_filter[0] == '\0') return 1;

    const char *base = scout_basename(path), *dot = strrchr(base, '.');
    if (!dot || dot == base) return 0;

    const char* file_ext = (ext_filter[0] == '.') ? dot : (dot + 1);
    if (opts->ignore_case) return str_eq_ci(file_ext, ext_filter);
    return strcmp(file_ext, ext_filter) == 0;
}

int scout_search_file_name(const char *filepath, const ScoutOptions *opts) {
    char lower_buf[SCOUT_LINE_MAX];
    const char *base = scout_basename(filepath), *target = prepare_target(base, lower_buf, sizeof(lower_buf), opts);

    if (strstr(target, opts->pattern) == NULL) return 0;

    int use_color = (opts->color == SCOUT_COLOR_ALWAYS);
    if (use_color) {
        size_t prefix_len = (size_t)(base - filepath);
        if (prefix_len > 0) printf(ANSI_MAGENTA "%.*s" ANSI_RESET, (int)prefix_len, filepath);
        print_highlighted(base, target, opts->pattern, 1);
        putchar('\n');
    } else printf("%s\n", filepath);
    return 1;
}

int scout_search_in_file(const char *filepath, const ScoutOptions *opts) {
    FILE *fp = fopen(filepath, "rb");
    if (!fp) return 0;

    if (is_binary_file(fp)) {
        fclose(fp);
        return 0;
    }

    int use_color = (opts->color == SCOUT_COLOR_ALWAYS);
    char line[SCOUT_LINE_MAX];
    char lower_buf[SCOUT_LINE_MAX];
    int line_num = 0;
    int matches = 0;

    while (fgets(line, sizeof(line), fp) != NULL) {
        line_num++;
        line[strcspn(line, "\r\n")] = '\0';
        const char *target = prepare_target(line, lower_buf, sizeof(lower_buf), opts);

        if (strstr(target, opts->pattern) != NULL) {
            if (use_color) printf(ANSI_MAGENTA "%s" ANSI_RESET ":" ANSI_GREEN "%d" ANSI_RESET ": ", filepath, line_num);
            else printf("%s:%d: ", filepath, line_num);
            print_highlighted(line, target, opts->pattern, use_color);
            putchar('\n');
            matches++;
        }
    }

    fclose(fp);
    return matches;
}
