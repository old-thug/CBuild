#ifndef CBUILD_H
#define CBUILD_H

#include <stdlib.h>
#include <stdarg.h>
#include <string.h>
#include <stdio.h>
#include <stddef.h>
#include <dirent.h>

#include <sys/stat.h>
#include <unistd.h>
#define ACCESS access

#ifndef CB_CC_CMD
    #define CB_CC_CMD "gcc"
#endif

#define CB_MKDIRS(...) cb_make_directories(0, __VA_ARGS__, NULL)
#define CB_ALL_FILES_WITH_EXT(dir, ext)  cb_all_files_with_ext(dir, ext, false)
#define CB_ALL_FILES_WITH_EXT_REC(dir, ext)  cb_all_files_with_ext(dir, ext, true)
#define CB_FILE_ITER(files, file, body)			\
    for (int n = 0; n < (files)->count; n++) {		\
	File file = (files)->buffer[n];			\
	body;						\
    }
#define CB_CONCAT(...) cb_concat((const char *[]){__VA_ARGS__}, ( sizeof((const char *[]){__VA_ARGS__})/sizeof(const char *)))
#define CB_CONCAT_DELIM(delim, ...) cb_concat_delim(delim, (const char *[]){__VA_ARGS__}, ( sizeof((const char *[]){__VA_ARGS__})/sizeof(const char *) ))
#define CB_CC(...) cb_cmd(CB_CONCAT_DELIM(" ", CB_CC_CMD, __VA_ARGS__))
#define CB_CMD(...) cb_cmd(CB_CONCAT_DELIM(" ", __VA_ARGS__))
#define CB_PATH(...) CB_CONCAT_DELIM(CB_PATH_SEP, __VA_ARGS__)
#define CB_PATH_SEP "/"

#define CB_NO_LOG(body) do { CB_LogEnabled = false; body; CB_LogEnabled = true; } while (0)
#define CB_BOOTSTRAP(argc, argv) cb_bootstrap(argc, argv)

// Dynamic array utilities
#define cb_da_append(arr, item)						\
    do {								\
	if ((arr)->count >= (arr)->capacity) {				\
	    size_t new_capacity = (arr)->capacity * 2;			\
	    if (new_capacity == 0)					\
		new_capacity = 64;					\
	    (arr)->buffer = realloc((arr)->buffer, new_capacity);	\
	    (arr)->capacity = new_capacity;				\
	}								\
	(arr)->buffer[(arr)->count++] = item;				\
    } while(0)


bool CB_LogEnabled = true;
#if !defined(CB_SILENT)
    #define CB_LOG(LVL, fmt, ...) ((CB_LogEnabled) ? printf("[" #LVL "]: " fmt "\n", ##__VA_ARGS__): 0)
#else
    #define CB_LOG(...)
#endif

#if defined(CBUILD_NO_PREFIX)
    #define MKDIRS CB_MKDIRS
    #define ALL_FILES_WITH_EXT CB_ALL_FILES_WITH_EXT
    #define ALL_FILES_WITH_EXT_REC CB_ALL_FILES_WITH_EXT_REC
    #define FILE_ITER CB_FILE_ITER
    #define CONCAT CB_CONCAT
    #define PATH CB_PATH
    #define CC CB_CC
    #define CMD CB_CMD
    #define NO_LOG CB_NO_LOG
    #define BOOTSTRAP CB_BOOTSTRAP

    #define da_append cb_da_append

    #define file_with_ext cb_file_with_ext
    #define has_changed cb_has_changed
#endif // CBUILD_NO_PREFIX


typedef struct {
    // File name without path
    const char *name;

    // File name with path
    const char *fname;
} File;

typedef struct {
    File *buffer;
    size_t count;
    size_t capacity;
} Files;

bool cb_make_directories(int ignored, ...);
const char *cb_concat(const char **parts, int count);
const char *cb_concat_delim(const char *delim, const char **parts, int count);
Files cb_all_files_with_ext(const char *directory, const char *ext, bool recursive);
const char *cb_file_with_ext(const char *filename, const char *ext);
bool cb_cmd(const char *cmd);
void cb_bootstrap(int argc, char **argv);

bool cb_file_exists(const char *path);

// --------------- Implementation ---------------------
#if defined(CBUILD_IMPLEMENTATION)

bool cb_file_exists(const char *path)
{
    return ACCESS(path, F_OK) == 0;
}

void cb_bootstrap(int argc, char **argv)
{
    const char *program_name = argv[0];
    const char *source = cb_file_with_ext(program_name, "c");
    const char *old = cb_file_with_ext(program_name, "old");
    
    /* if (!cb_file_exists(old)) { */
    /* 	CB_CMD("mv", program_name, old); */
    /* 	CB_CC(source, "-o", program_name); */
    /* } */
    
    struct stat curspec, srcspec;
    stat(source, &srcspec);
    stat(program_name, &curspec);
    if (srcspec.st_mtime > curspec.st_mtime) {
	// CB_CMD("mv", program_name, old);
	CB_CC(source, "-o", program_name);
	CB_LOG(INFO, "Bootstrapped");

	exit(execv(program_name, argv + 1));
    }
}

bool cb_make_directories(int ignored, ...)
{
    va_list args;

    char *final_path;
    size_t length = 0;
    
    va_start(args, ignored);
    for (const char *component = va_arg(args, const char *);
	 component != NULL;
	 component = va_arg(args, const char*)) {
	length += strlen(component);
	length += sizeof(CB_PATH_SEP) - 1;		/* For PATH_SEP */
    }
    va_end(args);   

    final_path = malloc(length);
    va_start(args, ignored);
    for (const char *component = va_arg(args, const char *);
	 component != NULL;
	 component = va_arg(args, const char*)) {
	strcat(final_path, component);
	strcat(final_path, "/");
    }
    va_end(args);   
    
    final_path[length] = 0;
    const char *command = CB_CONCAT("mkdir ", "-p ", final_path);
    int success = system(command) == 0;

    CB_LOG(INFO, "run( %s )", command);
    
    /* free(final_path); */
    // free((void*)command);
    return success;
}

const char *cb_concat(const char **parts, int count)
{
    char *string;
    size_t length = 0;
    
    for (int n = 0; n < count; ++n) {
	const char *part = parts[n];
	length += strlen(part);
    }
    string = malloc(length + 1);
    for (int n = 0; n < count; ++n) {
	const char *part = parts[n];
	strcat(string, part);
    }
    
    string[length] = 0;
    return string;
}

const char *cb_concat_delim(const char *delim, const char **parts, int count)
{
    char *string;
    size_t length = 0;
    
    for (int n = 0; n < count; ++n) {
	const char *part = parts[n];
	length += strlen(part);
	length += strlen(delim);
    }

    string = malloc(length + 1);
    length = 0;
    for (int n = 0; n < count; ++n) {
	const char *part = parts[n];
	int pathlen = strlen(part);
	memcpy(string + length, part, pathlen);
	memcpy(string + length + pathlen, delim, strlen(delim));

	length += pathlen + strlen(delim);
    }
    
    string[length - strlen(delim)] = 0;
    return string;
}

Files cb_all_files_with_ext(const char *directory, const char *ext, bool recursive)
{
    DIR *dir = opendir(directory);
    // TODO: Do something if dir does not exists
    if (dir == NULL)
	return (Files){};

    Files files = {0};
    struct dirent *entry = NULL;
    while ((entry = readdir(dir)) != NULL) {
	const char *name = entry->d_name;
	if (!strcmp(name, ".") || !strcmp(name, ".."))
	    continue;

	if (entry->d_type == DT_DIR && recursive) {
	    const char *rdir = PATH(directory, entry->d_name);
	    Files rec = cb_all_files_with_ext(rdir, ext, recursive);
	    FILE_ITER(&rec, file, cb_da_append(&files, file));
	} else {
	    const char *dot = strrchr(name, '.');
	    if (dot)
		dot += 1;
	    else
		continue;
	    
	    if (!strcmp(ext, dot)) {
		File file = {0};
		file.name = strdup(name);
		file.fname = CB_PATH(directory, name);
		cb_da_append(&files, file);
	    }
	}
    }

    return files;
}

const char *cb_file_with_ext(const char *filename, const char *ext)
{
    size_t length = 0;
    size_t basename_length = 0;
    
    const char *dot = strrchr(filename, '.');
    if (!dot) {
	basename_length = strlen(filename);
	length = basename_length + strlen(ext) + 1;
    } else {
	if (dot != filename) {
	    basename_length = (dot - filename);
	    length = basename_length + strlen(ext) + 1;
	} else {
	    basename_length = strlen(filename);
	    length = basename_length + strlen(ext) + 1;
	}
    }
    
    char *final = malloc(length + 1);
    /* memcpy(final, filename, basename_length);     */
    /* memcpy(final + basename_length, ".", 1); */
    /* memcpy(final + basename_length + 1, ext, strlen(ext)); */

    sprintf(final, "%.*s.%s", (int)basename_length, filename, ext);
    return final;
}

bool cb_cmd(const char *cmd)
{
    CB_LOG(INFO, "CMD: %s", cmd);
    return system(cmd) == 0;
}

bool cb_has_changed(const char *source, const char *other)
{
    struct stat fspec, bspec;
    stat(source, &fspec);
    stat(other, &bspec);

    if (fspec.st_mtime > bspec.st_mtime) {
	return true;
    }
    return false;
}

#endif // CBUILD_IMPLEMENTATION


#endif /* CBUILD_H */
