/**
 * @file janus_scanner.h
 * @brief High-Performance Multi-Stage Filtered Scanner Engine in C++.
 */

#ifndef JANUS_SCANNER_H
#define JANUS_SCANNER_H

#include "janus.h"
#include <functional>

typedef std::function<void(const std::string &phase, uint64_t current, uint64_t total, const std::string &msg)> JanusProgressCallback;

struct JanusScannerConfig {
    std::vector<std::string> directories;
    std::string mode = "exact"; // "exact" or "perceptual"
    int similarity_threshold = 4;
    bool strict_color_match = false;
    JanusProgressCallback progress_cb;
    bool enable_logging = false;
};

JanusScanResult janus_scan_execute(const JanusScannerConfig &config);

#endif // JANUS_SCANNER_H
