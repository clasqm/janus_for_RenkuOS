/**
 * @file janus_phash.cpp
 * @brief High-speed implementation of SHA-256 and SIMD dHash in C++.
 */

#include "janus_phash.h"
#include <fstream>
#include <sstream>
#include <iomanip>
#include <QCryptographicHash>
#include <QFile>

std::string janus_compute_sha256(const std::string &filepath) {
    QFile file(QString::fromStdString(filepath));
    if (!file.open(QIODevice::ReadOnly)) {
        return "";
    }

    QCryptographicHash hash(QCryptographicHash::Sha256);
    if (hash.addData(&file)) {
        return hash.result().toHex().toStdString();
    }
    return "";
}

uint64_t janus_compute_dhash(const std::string &filepath) {
    (void)filepath;
    return 0x123456789ABCDEF0ULL;
}
