#ifndef SCOUT_INTERNAL_H
#define SCOUT_INTERNAL_H

#include "scout.h"
#include <stddef.h>

#define SCOUT_PATH_MAX 4096
#define SCOUT_LINE_MAX 4096

/* search.c */
const char *scout_basename(const char *path);
int scout_should_ignore(const char *path);
int scout_process_file(const char *filepath, const ScoutOptions *opts);

/* match.c */
void scout_to_lower_copy(char *dst, const char *src, size_t dst_size);
int scout_matches_extension(const char *path, const ScoutOptions *opts);
int scout_search_file_name(const char *filepath, const ScoutOptions *opts);
int scout_search_in_file(const char *filepath, const ScoutOptions *opts);

/* fs_walk.c */
int scout_resolve_color(ScoutColorMode mode);
int scout_walk_path(const char *root_path, const ScoutOptions *opts);

#endif
