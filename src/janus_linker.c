/**
 * @file janus_linker.c
 * @brief Native C Hard Link and Filesystem Operations.
 */

#define _POSIX_C_SOURCE 200809L
#define _XOPEN_SOURCE 700

#include "janus_linker.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

#if defined(_WIN32)
#include <windows.h>
#include <io.h>
#else
#include <unistd.h>
#endif

void janus_make_writable(const char *filepath) {
    if (!filepath) return;
#if defined(_WIN32)
    SetFileAttributesA(filepath, FILE_ATTRIBUTE_NORMAL);
#else
    chmod(filepath, S_IRUSR | S_IWUSR | S_IRGRP | S_IROTH);
#endif
}

bool janus_create_hard_link(const char *original_path, const char *duplicate_path, char *out_msg, size_t msg_size) {
    if (!original_path || !duplicate_path) {
        if (out_msg) snprintf(out_msg, msg_size, "Invalid arguments");
        return false;
    }

    janus_make_writable(original_path);
    janus_make_writable(duplicate_path);

    char backup_path[JANUS_MAX_PATH];
    snprintf(backup_path, sizeof(backup_path), "%s.janus_bak", duplicate_path);

#if defined(_WIN32)
    remove(backup_path);
    if (rename(duplicate_path, backup_path) != 0) {
        if (out_msg) snprintf(out_msg, msg_size, "Failed to create temp backup");
        return false;
    }

    /* Convert UTF-8 to WCHAR for Win32 CreateHardLinkW */
    WCHAR w_orig[JANUS_MAX_PATH];
    WCHAR w_dup[JANUS_MAX_PATH];
    MultiByteToWideChar(CP_UTF8, 0, original_path, -1, w_orig, JANUS_MAX_PATH);
    MultiByteToWideChar(CP_UTF8, 0, duplicate_path, -1, w_dup, JANUS_MAX_PATH);

    if (CreateHardLinkW(w_dup, w_orig, NULL)) {
        remove(backup_path);
        if (out_msg) snprintf(out_msg, msg_size, "Hard Link Win32 creato con successo!");
        return true;
    } else {
        rename(backup_path, duplicate_path);
        if (out_msg) snprintf(out_msg, msg_size, "CreateHardLinkW Error Code: %lu", GetLastError());
        return false;
    }
#else
    remove(backup_path);
    if (rename(duplicate_path, backup_path) != 0) {
        if (out_msg) snprintf(out_msg, msg_size, "Failed to create temp backup");
        return false;
    }

    if (link(original_path, duplicate_path) == 0) {
        remove(backup_path);
        if (out_msg) snprintf(out_msg, msg_size, "Hard Link POSIX creato con successo!");
        return true;
    } else {
        rename(backup_path, duplicate_path);
        if (out_msg) snprintf(out_msg, msg_size, "link() POSIX failed");
        return false;
    }
#endif
}

bool janus_create_sym_link(const char *original_path, const char *duplicate_path, char *out_msg, size_t msg_size) {
    janus_make_writable(duplicate_path);
#if defined(_WIN32)
    (void)original_path;
    if (out_msg) snprintf(out_msg, msg_size, "Symlink require admin rights on Windows");
    return false;
#else
    remove(duplicate_path);
    if (symlink(original_path, duplicate_path) == 0) {
        if (out_msg) snprintf(out_msg, msg_size, "Symlink creato con successo");
        return true;
    } else {
        if (out_msg) snprintf(out_msg, msg_size, "symlink() failed");
        return false;
    }
#endif
}

bool janus_delete_file(const char *filepath, bool use_trash, char *out_msg, size_t msg_size) {
    (void)use_trash;
    janus_make_writable(filepath);
    if (remove(filepath) == 0) {
        if (out_msg) snprintf(out_msg, msg_size, "File eliminato con successo");
        return true;
    } else {
        if (out_msg) snprintf(out_msg, msg_size, "Impossibile eliminare il file");
        return false;
    }
}
