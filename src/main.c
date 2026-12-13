#include "scout.h"
#include <stdio.h>
#include <string.h>

static void print_usage(const char *prog) {
    fprintf(stderr,
        "Usage: %s [-f] [-a] [-i] [-e ext] [--color | --no-color] [-h] <pattern> [path]\n"
        "  -f           Search filenames instead of file contents\n"
        "  -a           Include ignored dirs (.git, build, etc.)\n"
        "  -i           Case-insensitive search\n"
        "  -e ext       Filter by file extension (e.g. -e .c or -e c)\n"
        "  --color      Force ANSI colors even when piped\n"
        "  --no-color   Disable ANSI colors\n"
        "  -h           Show this help message\n",
        prog);
}

int main(int argc, char *argv[]) {
    ScoutOptions opts = {
        .root_path = ".",
        .pattern = NULL,
        .ext_filter = NULL,
        .mode = SCOUT_MODE_CONTENT,
        .color = SCOUT_COLOR_AUTO,
        .include_ignored = 0,
        .ignore_case = 0
    };

    int arg_idx = 1;
    while (arg_idx < argc && argv[arg_idx][0] == '-') {
        if (strcmp(argv[arg_idx], "-f") == 0) opts.mode = SCOUT_MODE_FILENAME;
        else if (strcmp(argv[arg_idx], "-a") == 0) opts.include_ignored = 1;
        else if (strcmp(argv[arg_idx], "-i") == 0) opts.ignore_case = 1;
        else if (strcmp(argv[arg_idx], "--color") == 0) opts.color = SCOUT_COLOR_ALWAYS;
        else if (strcmp(argv[arg_idx], "--no-color") == 0) opts.color = SCOUT_COLOR_NEVER;
        else if (strcmp(argv[arg_idx], "-h") == 0 || strcmp(argv[arg_idx], "--help") == 0) {
            print_usage(argv[0]);
            return 0;
        } else if (strcmp(argv[arg_idx], "-e") == 0) {
            if (arg_idx + 1 >= argc) {
                fprintf(stderr, "Error: -e requires an extension.\n");
                return 2;
            }
            opts.ext_filter = argv[++arg_idx];
        } else {
            fprintf(stderr, "Unknown option: %s\n", argv[arg_idx]);
            print_usage(argv[0]);
            return 2;
        }
        arg_idx++;
    }

    if (arg_idx >= argc) {
        print_usage(argv[0]);
        return 2;
    }

    opts.pattern = argv[arg_idx++];
    if (arg_idx < argc) opts.root_path = argv[arg_idx];

    int count = scout_run(&opts);
    if (count < 0) {
        fprintf(stderr, "Search failed.\n");
        return 2;
    }

    printf("Found %d match(es)\n", count);
    return (count > 0) ? 0 : 1;
}