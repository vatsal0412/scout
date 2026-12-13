#include "scout.h"
#include <stdio.h>

#define CHECK(cond)                                                                 \
    do {                                                                            \
        if (!(cond)) {                                                              \
            fprintf(stderr, "FAILED: %s (%s:%d)\n", #cond, __FILE__, __LINE__);     \
            return 1;                                                               \
        }                                                                           \
    } while (0)

static ScoutOptions make_opts(const char *pattern) {
    ScoutOptions opts = {
        .root_path = "tests/fixtures",
        .pattern = pattern,
        .ext_filter = NULL,
        .mode = SCOUT_MODE_CONTENT,
        .color = SCOUT_COLOR_NEVER,
        .include_ignored = 0,
        .ignore_case = 0
    };
    return opts;
}

static int test_validation_and_missing_paths(void) {
    CHECK(scout_run(NULL) == -1);

    ScoutOptions bad_pat = make_opts(NULL);
    CHECK(scout_run(&bad_pat) == -1);

    ScoutOptions missing = make_opts("hello");
    missing.root_path = "tests/fixtures/does_not_exist";
    CHECK(scout_run(&missing) == 0);
    return 0;
}

static int test_content_and_case_sensitivity(void) {
    ScoutOptions opts = make_opts("hello");
    CHECK(scout_run(&opts) == 0);

    opts.ignore_case = 1;
    CHECK(scout_run(&opts) == 1);

    ScoutOptions exact = make_opts("TODO");
    CHECK(scout_run(&exact) == 1);
    return 0;
}

static int test_filename_and_basename_matching(void) {
    ScoutOptions opts = make_opts("sample");
    opts.mode = SCOUT_MODE_FILENAME;
    CHECK(scout_run(&opts) == 1);

    /* Parent folder "fixtures" should not match child filenames */
    opts.pattern = "fixtures";
    CHECK(scout_run(&opts) == 0);
    return 0;
}

static int test_nested_dfs_and_extensions(void) {
    ScoutOptions nested = make_opts("nested_marker");
    CHECK(scout_run(&nested) == 1);

    ScoutOptions deep = make_opts("deep_marker");
    CHECK(scout_run(&deep) == 1);

    nested.ext_filter = ".c";
    CHECK(scout_run(&nested) == 1);

    nested.ext_filter = "c";
    CHECK(scout_run(&nested) == 1);

    ScoutOptions miss = make_opts("hello");
    miss.ignore_case = 1;
    miss.ext_filter = ".c";
    CHECK(scout_run(&miss) == 0);

    /* Dotfile ".hidden" must not be treated as having extension "hidden" */
    ScoutOptions dotfile = make_opts("hidden_marker");
    dotfile.ext_filter = "hidden";
    CHECK(scout_run(&dotfile) == 0);

    /* Case-insensitive extension matching (-i with -e .MD / MD) */
    deep.ext_filter = ".MD";
    deep.ignore_case = 0;
    CHECK(scout_run(&deep) == 0);

    deep.ignore_case = 1;
    CHECK(scout_run(&deep) == 1);

    deep.ext_filter = "MD";
    CHECK(scout_run(&deep) == 1);
    return 0;
}

static int test_ignored_directories(void) {
    ScoutOptions opts = make_opts("ignored_marker");
    CHECK(scout_run(&opts) == 0);

    opts.include_ignored = 1;
    CHECK(scout_run(&opts) == 1);
    return 0;
}

static int test_single_file_target(void) {
    ScoutOptions opts = make_opts("nested_fn");
    opts.root_path = "tests/fixtures/sub/nested.c";
    CHECK(scout_run(&opts) == 1);

    opts.ext_filter = ".txt";
    CHECK(scout_run(&opts) == 0);
    return 0;
}

static int test_binary_file_skip(void) {
    const char *bin_path = "tests/fixtures/_tmp_bin.bin";
    FILE *fp = fopen(bin_path, "wb");
    CHECK(fp != NULL);

    static const unsigned char payload[] = "bin_marker\0payload";
    size_t written = fwrite(payload, 1, sizeof(payload) - 1, fp);
    fclose(fp);
    CHECK(written == sizeof(payload) - 1);

    ScoutOptions opts = make_opts("bin_marker");
    opts.root_path = bin_path;
    int matches = scout_run(&opts);
    remove(bin_path);

    CHECK(matches == 0);
    return 0;
}

static int test_color_modes_preserve_match_counts(void) {
    ScoutOptions opts = make_opts("hello");
    opts.ignore_case = 1;
    opts.color = SCOUT_COLOR_AUTO;
    CHECK(scout_run(&opts) == 1);

    opts.color = SCOUT_COLOR_ALWAYS;
    CHECK(scout_run(&opts) == 1);

    opts.mode = SCOUT_MODE_FILENAME;
    opts.pattern = "sample";
    CHECK(scout_run(&opts) == 1);
    return 0;
}

int main(void) {
    CHECK(test_validation_and_missing_paths() == 0);
    CHECK(test_content_and_case_sensitivity() == 0);
    CHECK(test_filename_and_basename_matching() == 0);
    CHECK(test_nested_dfs_and_extensions() == 0);
    CHECK(test_ignored_directories() == 0);
    CHECK(test_single_file_target() == 0);
    CHECK(test_binary_file_skip() == 0);
    CHECK(test_color_modes_preserve_match_counts() == 0);

    printf("All scout tests passed!\n");
    return 0;
}
