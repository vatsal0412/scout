#ifndef _WIN32
#define _POSIX_C_SOURCE 200809L
#endif

#include "scout_internal.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef _WIN32
#include <io.h>
#include <windows.h>
#define SCOUT_SEP '\\'
#ifndef ENABLE_VIRTUAL_TERMINAL_PROCESSING
#define ENABLE_VIRTUAL_TERMINAL_PROCESSING 0x0004
#endif
#else
#include <dirent.h>
#include <sys/stat.h>
#include <unistd.h>
#define SCOUT_SEP '/'
#endif

typedef struct {
    char** items;
    size_t count;
    size_t capacity;
} DirStack;

// creating copy of the string at a new location and returning pointer to the copied string
static char* c11_strdup(const char* s) {
    size_t len = strlen(s) + 1;
    char* copy = (char*) malloc(len);
    if (copy) memcpy(copy, s, len);
    return copy;
}

static int stack_push(DirStack *s, const char *path) {
    // reallocate capacity by twice the value
    if (s->count == s->capacity) {
        size_t new_cap = max(32, s->capacity * 2);
        char** tmp = (char**) realloc(s->items, new_cap * sizeof(char *)); // items ko resize karke naya pointer return kardo
        if (!tmp) return 0;
        s->items = tmp;
        s->capacity = new_cap;
    }
    char *dup = c11_strdup(path);
    if (!dup) return 0;
    s->items[s->count++] = dup;
    return 1;
}

static char *stack_pop(DirStack *s) {
    if (s->count == 0) return NULL;
    return s->items[--s->count];
}

static void stack_free(DirStack *s) {
    // individually harr string ko free kardo
    for (size_t i = 0; i < s->count; i++) free(s->items[i]);
    // string array ko free kardo
    free(s->items);
    s->items = NULL;
    s->count = 0;
    s->capacity = 0;
}

static int traverse_dfs(const char *root_dir, const ScoutOptions *opts) {
    DirStack stack = {0};
    // push root path to stack
    if (!stack_push(&stack, root_dir)) return -1;

    int matches = 0;
    char* dir_path = NULL;

    // jab tak stack empty nahi hoga path pop karke dir_path me store kardo 
    while ((dir_path = stack_pop(&stack)) != NULL) {
        #ifdef _WIN32
        char query[SCOUT_PATH_MAX];
        int qlen = snprintf(query, sizeof(query), "%s\\*", dir_path); // save '<root-path>\*' to query
        if (qlen <= 0 || qlen >= (int)sizeof(query)) continue;
        
        // store details of found first child node in the root path
        WIN32_FIND_DATAA data;
        HANDLE hFind = FindFirstFileA(query, &data);
        if (hFind == INVALID_HANDLE_VALUE) continue;
        
        do {
            // node pointer self/parent directory ka pointer hai/ignored folder hai toh ignore karo
            if (
                strcmp(data.cFileName, ".") == 0 ||
                strcmp(data.cFileName, "..") == 0 ||
                (!opts->include_ignored &&
                scout_should_ignore(data.cFileName))
            ) continue;
                
                // selected node ka full path
            char full_path[SCOUT_PATH_MAX];
            int n = snprintf(full_path, sizeof(full_path), "%s%c%s", dir_path, SCOUT_SEP, data.cFileName);
            if (n < 0 || n >= (int) sizeof(full_path)) continue;
            
            // agar node ek directory hai, aur ek symlink/junction directory nahi hai, toh stack pe push kardo
            if (data.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) {
                if (!(data.dwFileAttributes & FILE_ATTRIBUTE_REPARSE_POINT)) {
                    if (!stack_push(&stack, full_path)) {
                        // agar stack push fail ho gaya toh saari resources free karke process abort kardo
                        FindClose(hFind);
                        free(dir_path);
                        stack_free(&stack);
                        return -1;
                    }
                }
            } else matches += scout_process_file(full_path, opts);
        } while (FindNextFileA(hFind, &data) != 0);
        // directory handler close kardo
        FindClose(hFind);
#else
        // directory open karo
        DIR *dir = opendir(dir_path);
        if (dir) {
            // child node in directory
            struct dirent *entry;
            while ((entry = readdir(dir)) != NULL) {
                // node pointer self/parent directory ka pointer hai/ignored folder hai toh ignore karo
                if (strcmp(entry->d_name, ".") == 0 || strcmp(entry->d_name, "..") == 0) continue;
                if (!opts->include_ignored && scout_should_ignore(entry->d_name)) continue;
                
                // selected node ka full path
                char full_path[SCOUT_PATH_MAX];
                int n = snprintf(full_path, sizeof(full_path), "%s%c%s", dir_path, SCOUT_SEP, entry->d_name);
                if (n < 0 || n >= (int)sizeof(full_path)) continue;

                struct stat st;
                if (lstat(full_path, &st) != 0) continue; // symlink/junction filter-out ho jaate
                if (S_ISDIR(st.st_mode)) { // directory hai toh stack par push kardo
                    if (!stack_push(&stack, full_path)) {
                        // push fail hua toh process abort kardo aur resources free kardo to prevent memory leak
                        closedir(dir);
                        free(dir_path);
                        stack_free(&stack);
                        return -1;
                    }
                // node agar file hai toh process karlo
                } else if (S_ISREG(st.st_mode)) matches += scout_process_file(full_path, opts);
            }
            // directory handler close kardo
            closedir(dir);
        }
#endif
        free(dir_path);
    }

    stack_free(&stack);
    return matches;
}

int scout_resolve_color(ScoutColorMode mode) {
    if (mode == SCOUT_COLOR_NEVER) return 0;

#ifdef _WIN32
    if (mode == SCOUT_COLOR_AUTO && _isatty(_fileno(stdout)) == 0) return 0;
    if (_isatty(_fileno(stdout)) != 0) {
        HANDLE hOut = GetStdHandle(STD_OUTPUT_HANDLE);
        if (hOut != INVALID_HANDLE_VALUE) {
            DWORD con_mode = 0;
            if (GetConsoleMode(hOut, &con_mode)) SetConsoleMode(hOut, con_mode | ENABLE_VIRTUAL_TERMINAL_PROCESSING);
        }
    }
    return 1;
#else
    if (mode == SCOUT_COLOR_ALWAYS) return 1;
    return isatty(fileno(stdout)) != 0;
#endif
}

int scout_walk_path(const char *root_path, const ScoutOptions *opts) {
#ifdef _WIN32
    DWORD attr = GetFileAttributesA(root_path);
    if (attr == INVALID_FILE_ATTRIBUTES) return 0;
    if (!(attr & FILE_ATTRIBUTE_DIRECTORY)) return scout_process_file(root_path, opts);
    if (attr & FILE_ATTRIBUTE_REPARSE_POINT) return 0;
#else
    struct stat st;
    if (lstat(root_path, &st) != 0) return 0;
    if (S_ISREG(st.st_mode)) return scout_process_file(root_path, opts);
    if (!S_ISDIR(st.st_mode)) return 0;
#endif
    return traverse_dfs(root_path, opts);
}
