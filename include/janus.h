/**
 * @file janus.h
 * @brief Core Header for Janus Native C++/Qt6 High-Performance Duplicate Photo Finder.
 */

#ifndef JANUS_H
#define JANUS_H

#include <iostream>
#include <string>
#include <vector>
#include <memory>
#include <cstdint>

#define JANUS_VERSION "0.5.9"
#define JANUS_AUTHOR "Leonardo Corato (VDP Group)"

extern std::string g_log_file_path;
void janus_log(const std::string &msg);

struct JanusFileInfo {
    std::string filepath;
    std::string filename;
    uint64_t file_size = 0;
    double mtime = 0.0;
    uint32_t nlink = 1;
    uint32_t active_in_group = 1;
    uint32_t trash_count = 0;
    uint64_t dhash = 0;
    bool is_monochrome = false;
    std::string sha256;
    int width = 0;
    int height = 0;
    std::string format;
};

struct JanusDuplicateGroup {
    uint32_t group_id = 0;
    std::string mode; // "exact" or "perceptual"
    std::string hash_str;
    std::vector<JanusFileInfo> files;
    size_t master_index = 0;

    const JanusFileInfo& master_file() const {
        return files.empty() ? empty_info : files[master_index < files.size() ? master_index : 0];
    }
private:
    static inline JanusFileInfo empty_info;
};

struct JanusScanResult {
    std::vector<JanusDuplicateGroup> groups;
    uint64_t total_scanned_files = 0;
    uint64_t total_images_found = 0;
    uint64_t total_wasted_bytes = 0;
};

#endif // JANUS_H
