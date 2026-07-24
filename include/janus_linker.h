/**
 * @file janus_linker.h
 * @brief Native Filesystem Operations & Hard Link Creation in C++.
 */

#ifndef JANUS_LINKER_H
#define JANUS_LINKER_H

#include "janus.h"

void janus_make_writable(const std::string &filepath);

bool janus_get_file_stat(const std::string &filepath, uint32_t &out_nlink, uint64_t &out_file_id);
bool janus_create_hard_link(const std::string &original_path, const std::string &duplicate_path, std::string &out_msg);
bool janus_create_sym_link(const std::string &original_path, const std::string &duplicate_path, std::string &out_msg);
bool janus_delete_file(const std::string &filepath, bool use_trash, std::string &out_msg);

#endif // JANUS_LINKER_H
