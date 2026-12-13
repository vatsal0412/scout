#ifndef SCOUT_H
#define SCOUT_H

typedef enum {
    SCOUT_MODE_CONTENT = 0,
    SCOUT_MODE_FILENAME = 1
} ScoutMode;

typedef enum {
    SCOUT_COLOR_AUTO = 0,
    SCOUT_COLOR_ALWAYS = 1,
    SCOUT_COLOR_NEVER = 2
} ScoutColorMode;

typedef struct {
    const char *root_path;
    const char *pattern;
    const char *ext_filter;
    ScoutMode mode;
    ScoutColorMode color;
    int include_ignored; 
    int ignore_case; 
} ScoutOptions;

int scout_run(const ScoutOptions *opts);

#endif