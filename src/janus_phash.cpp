#include "janus_phash.h"
#include <fstream>
#include <sstream>
#include <iomanip>
#include <QCryptographicHash>
#include <QFile>
#include <QImage>
#include <QImageReader>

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
    QImageReader reader(QString::fromStdString(filepath));
    reader.setAutoTransform(true);
    
    QImage img = reader.read();
    if (img.isNull()) {
        return 0;
    }

    // Convert to Grayscale8 and scale down to 9x8 using SmoothTransformation
    QImage scaled = img.convertToFormat(QImage::Format_Grayscale8)
                       .scaled(9, 8, Qt::IgnoreAspectRatio, Qt::SmoothTransformation);
    if (scaled.width() != 9 || scaled.height() != 8) {
        return 0;
    }

    uint64_t dhash = 0;
    for (int y = 0; y < 8; ++y) {
        const uchar *scanline = scaled.scanLine(y);
        for (int x = 0; x < 8; ++x) {
            int left_pixel = scanline[x];
            int right_pixel = scanline[x + 1];
            if (left_pixel > right_pixel) {
                dhash |= (1ULL << (63 - (y * 8 + x)));
            }
        }
    }
    return dhash;
}
