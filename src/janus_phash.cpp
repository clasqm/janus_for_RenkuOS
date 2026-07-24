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

#include <mutex>

static std::mutex g_image_reader_mutex;

uint64_t janus_compute_dhash(const std::string &filepath) {
    uint64_t hash = 0;
    bool mono = false;
    janus_compute_dhash_and_color(filepath, hash, mono);
    return hash;
}

bool janus_compute_dhash_and_color(const std::string &filepath, uint64_t &out_dhash, bool &out_is_monochrome) {
    out_dhash = 0;
    out_is_monochrome = false;

    QImage img;
    {
        std::lock_guard<std::mutex> lock(g_image_reader_mutex);
        QImageReader reader(QString::fromStdString(filepath));
        reader.setAutoTransform(true);
        img = reader.read();
    }

    if (img.isNull() || img.width() <= 0 || img.height() <= 0) {
        return false;
    }

    // Convert to Format_RGB32 first to ensure valid 32-bit pixel memory buffer
    QImage rgb_img = img.convertToFormat(QImage::Format_RGB32);
    if (rgb_img.isNull()) {
        return false;
    }

    // Check if monochrome/grayscale
    if (rgb_img.isGrayscale()) {
        out_is_monochrome = true;
    } else {
        int w = rgb_img.width();
        int h = rgb_img.height();
        uint64_t diff_sum = 0;
        int samples = 0;

        int step_x = std::max(1, w / 16);
        int step_y = std::max(1, h / 16);

        for (int y = 0; y < h; y += step_y) {
            const QRgb *scanline = reinterpret_cast<const QRgb*>(rgb_img.constScanLine(y));
            if (!scanline) continue;
            for (int x = 0; x < w; x += step_x) {
                QRgb p = scanline[x];
                int r = qRed(p);
                int g = qGreen(p);
                int b = qBlue(p);
                diff_sum += (std::abs(r - g) + std::abs(g - b) + std::abs(b - r));
                samples++;
            }
        }
        if (samples > 0) {
            double avg_diff = static_cast<double>(diff_sum) / samples;
            out_is_monochrome = (avg_diff < 6.0);
        }
    }

    // Convert to Format_Grayscale8 and scale down to 9x8 using SmoothTransformation
    QImage gray_img = rgb_img.convertToFormat(QImage::Format_Grayscale8);
    if (gray_img.isNull()) {
        return false;
    }

    QImage scaled = gray_img.scaled(9, 8, Qt::IgnoreAspectRatio, Qt::SmoothTransformation);
    if (scaled.isNull() || scaled.width() != 9 || scaled.height() != 8) {
        return false;
    }

    QImage scaled_gray = scaled.convertToFormat(QImage::Format_Grayscale8);
    if (scaled_gray.isNull()) {
        return false;
    }

    uint64_t dhash = 0;
    for (int y = 0; y < 8; ++y) {
        const uchar *scanline = scaled_gray.constScanLine(y);
        if (!scanline) continue;
        for (int x = 0; x < 8; ++x) {
            int left_pixel = scanline[x];
            int right_pixel = scanline[x + 1];
            if (left_pixel > right_pixel) {
                dhash |= (1ULL << (63 - (y * 8 + x)));
            }
        }
    }
    out_dhash = dhash;
    return true;
}
