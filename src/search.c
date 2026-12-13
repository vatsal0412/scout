#include "scout_internal.h"
#include <string.h>

const char *scout_basename(const char *path) {
    const char *slash = strrchr(path, '/');
    const char *bslash = strrchr(path, '\\');
    const char *sep = (slash && bslash) ? (slash > bslash ? slash : bslash) : (slash ? slash : bslash);
    return sep ? sep + 1 : path;
}

int scout_should_ignore(const char *path) {
    const char *base = scout_basename(path);
    static const char *const ignored[] = {
        ".git", "build", "build-linux", ".vs", "out", "node_modules", ".agents"
    };
    size_t n = sizeof(ignored) / sizeof(ignored[0]);

    for (size_t i = 0; i < n; i++) if (strcmp(base, ignored[i]) == 0) return 1;
    return 0;
}

int scout_process_file(const char *filepath, const ScoutOptions *opts) {
    if (!scout_matches_extension(filepath, opts)) return 0;
    return (opts->mode == SCOUT_MODE_FILENAME) ? scout_search_file_name(filepath, opts) : scout_search_in_file(filepath, opts);
}

int scout_run(const ScoutOptions *opts) {
    if (!opts || !opts->root_path || !opts->pattern) return -1;

    ScoutOptions effective = *opts;
    effective.color = scout_resolve_color(opts->color) ? SCOUT_COLOR_ALWAYS : SCOUT_COLOR_NEVER;
    char lower_pattern[SCOUT_LINE_MAX];
    if (opts->ignore_case) {
        scout_to_lower_copy(lower_pattern, opts->pattern, sizeof(lower_pattern));
        effective.pattern = lower_pattern;
    }

    if (!effective.include_ignored && scout_should_ignore(effective.root_path)) return 0;
    return scout_walk_path(effective.root_path, &effective);
}
