/**
 * @file janus_linker.cpp
 * @brief Implementation of C++ Filesystem Operations & Hard Link Creation.
 */

#include "janus_linker.h"
#include <cstdio>
#include <cstdlib>
#include <sys/stat.h>

#if defined(_WIN32)
#include <windows.h>
#include <io.h>
#else
#include <unistd.h>
#endif

void janus_make_writable(const std::string &filepath) {
    if (filepath.empty()) return;
#if defined(_WIN32)
    SetFileAttributesA(filepath.c_str(), FILE_ATTRIBUTE_NORMAL);
#else
    chmod(filepath.c_str(), S_IRUSR | S_IWUSR | S_IRGRP | S_IROTH);
#endif
}

bool janus_get_file_stat(const std::string &filepath, uint32_t &out_nlink, uint64_t &out_file_id) {
    out_nlink = 1;
    out_file_id = 0;

#if defined(_WIN32)
    WCHAR wpath[4096];
    int len = MultiByteToWideChar(CP_UTF8, 0, filepath.c_str(), -1, wpath, 4096);
    if (len <= 0) return false;

    HANDLE hFile = CreateFileW(wpath, GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE,
                               NULL, OPEN_EXISTING, FILE_FLAG_BACKUP_SEMANTICS, NULL);
    if (hFile == INVALID_HANDLE_VALUE) {
        return false;
    }

    BY_HANDLE_FILE_INFORMATION bhfi;
    if (GetFileInformationByHandle(hFile, &bhfi)) {
        out_nlink = bhfi.nNumberOfLinks;
        out_file_id = ((uint64_t)bhfi.nFileIndexHigh << 32) | (uint64_t)bhfi.nFileIndexLow;
        CloseHandle(hFile);
        return true;
    }
    CloseHandle(hFile);
    return false;
#else
    struct stat st;
    if (stat(filepath.c_str(), &st) == 0) {
        out_nlink = st.st_nlink;
        out_file_id = (uint64_t)st.st_ino;
        return true;
    }
    return false;
#endif
}

bool janus_create_hard_link(const std::string &original_path, const std::string &duplicate_path, std::string &out_msg) {
    if (original_path.empty() || duplicate_path.empty()) {
        out_msg = "Argomenti non validi.";
        return false;
    }

    if (original_path == duplicate_path) {
        out_msg = "Impossibile collegare un file a se stesso.";
        return false;
    }

    janus_make_writable(original_path);
    janus_make_writable(duplicate_path);

    std::string backup_path = duplicate_path + ".janus_bak";

#if defined(_WIN32)
    std::remove(backup_path.c_str());
    if (std::rename(duplicate_path.c_str(), backup_path.c_str()) != 0) {
        out_msg = "Impossibile creare il backup temporaneo.";
        return false;
    }

    WCHAR w_orig[4096];
    WCHAR w_dup[4096];
    MultiByteToWideChar(CP_UTF8, 0, original_path.c_str(), -1, w_orig, 4096);
    MultiByteToWideChar(CP_UTF8, 0, duplicate_path.c_str(), -1, w_dup, 4096);

    if (CreateHardLinkW(w_dup, w_orig, NULL)) {
        std::remove(backup_path.c_str());
        out_msg = "Hard Link Win32 creato con successo!";
        return true;
    } else {
        std::rename(backup_path.c_str(), duplicate_path.c_str());
        out_msg = "CreateHardLinkW Error Code: " + std::to_string(GetLastError());
        return false;
    }
#else
    std::remove(backup_path.c_str());
    if (std::rename(duplicate_path.c_str(), backup_path.c_str()) != 0) {
        out_msg = "Impossibile creare il backup temporaneo.";
        return false;
    }

    if (link(original_path.c_str(), duplicate_path.c_str()) == 0) {
        std::remove(backup_path.c_str());
        out_msg = "Hard Link creato con successo!";
        return true;
    } else {
        std::rename(backup_path.c_str(), duplicate_path.c_str());
        out_msg = "Errore durante la creazione dell'Hard Link POSIX.";
        return false;
    }
#endif
}

bool janus_create_sym_link(const std::string &original_path, const std::string &duplicate_path, std::string &out_msg) {
    janus_make_writable(duplicate_path);
#if defined(_WIN32)
    (void)original_path;
    out_msg = "Symlink richiede i permessi di amministratore su Windows.";
    return false;
#else
    std::remove(duplicate_path.c_str());
    if (symlink(original_path.c_str(), duplicate_path.c_str()) == 0) {
        out_msg = "Symlink creato con successo.";
        return true;
    } else {
        out_msg = "Errore durante la creazione del Symlink.";
        return false;
    }
#endif
}

bool janus_delete_file(const std::string &filepath, bool use_trash, std::string &out_msg) {
    (void)use_trash;
    janus_make_writable(filepath);
    if (std::remove(filepath.c_str()) == 0) {
        out_msg = "File eliminato con successo.";
        return true;
    } else {
        out_msg = "Impossibile eliminare il file.";
        return false;
    }
}
