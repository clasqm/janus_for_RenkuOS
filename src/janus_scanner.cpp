/**
 * @file janus_scanner.cpp
 * @brief High-performance C++ multi-stage size-filtered and 8KB-header-sampled duplicate scanner.
 * Live ticker updates during Phase 1 indexing.
 */

#include "janus_scanner.h"
#include "janus_phash.h"
#include "janus_linker.h"

#include <iostream>
#include <unordered_map>
#include <algorithm>
#include <future>
#include <thread>
#include <atomic>
#include <sstream>
#include <chrono>
#include <sys/stat.h>

#include <QDirIterator>
#include <QFileInfo>
#include <QCryptographicHash>
#include <QFile>

static bool is_image_path(const QString &path) {
    int idx = path.lastIndexOf('.');
    if (idx == -1) return false;
    QString ext = path.mid(idx + 1).toLower();
    return (ext == "jpg" || ext == "jpeg" || ext == "png" || ext == "bmp" || ext == "gif" ||
            ext == "webp" || ext == "tiff" || ext == "tif" || ext == "heic" || ext == "raw" ||
            ext == "cr2" || ext == "nef" || ext == "dng" || ext == "arw");
}

static std::string janus_compute_header_hash(const std::string &filepath) {
    QFile file(QString::fromStdString(filepath));
    if (!file.open(QIODevice::ReadOnly)) return "";
    QByteArray header_data = file.read(8192); // Read only first 8 KB
    return QString(QCryptographicHash::hash(header_data, QCryptographicHash::Md5).toHex()).toStdString();
}

static void compute_group_trash_stats(JanusDuplicateGroup &group) {
    std::vector<uint32_t> nlinks(group.files.size(), 1);
    std::vector<uint64_t> file_ids(group.files.size(), 0);

    for (size_t i = 0; i < group.files.size(); i++) {
        janus_get_file_stat(group.files[i].filepath, nlinks[i], file_ids[i]);
        group.files[i].nlink = nlinks[i];
    }

    for (size_t i = 0; i < group.files.size(); i++) {
        JanusFileInfo &file_i = group.files[i];
        uint32_t active = 0;

        for (size_t j = 0; j < group.files.size(); j++) {
            JanusFileInfo &file_j = group.files[j];
            if (file_ids[i] != 0 && file_ids[j] != 0 && file_ids[i] == file_ids[j]) {
                active++;
            } else if (file_i.filepath == file_j.filepath) {
                active++;
            }
        }

        file_i.active_in_group = active;
        file_i.trash_count = (file_i.nlink > active) ? (file_i.nlink - active) : 0;
    }
}

JanusScanResult janus_scan_execute(const JanusScannerConfig &config) {
    JanusScanResult result;

    if (config.directories.empty()) {
        janus_log("[WARNING] Nessuna cartella specificata per la scansione.");
        return result;
    }

    janus_log("[START] Inizio scansione. Modalità: " + config.mode);
    for (const auto &d : config.directories) {
        janus_log(" -> Target: " + d);
    }

    if (config.progress_cb) {
        config.progress_cb("Fase 1: Conta ed Indicizzazione Elementi", 0, 0, "Conteggio elementi in corso...");
    }

    std::unordered_map<uint64_t, std::vector<JanusFileInfo>> size_groups;
    size_t total_scanned_counter = 0;

    auto last_progress_time = std::chrono::steady_clock::now();

    for (const auto &raw_dir_path : config.directories) {
        /* Normalize Windows network paths (e.g. P:\ALL\SAPDOC\FM or \\server\share) */
        QString clean_dir = QDir::cleanPath(QDir::fromNativeSeparators(QString::fromStdString(raw_dir_path)));
        janus_log("[INDEXING] Esplorazione cartella: " + clean_dir.toStdString());

        /* QDir::NoSymLinks is CRITICAL on Windows to avoid infinite loop in C:\Windows Junctions */
        QDirIterator it(clean_dir,
                        QDir::Files | QDir::NoDotAndDotDot | QDir::Hidden | QDir::System | QDir::NoSymLinks,
                        QDirIterator::Subdirectories);

        size_t dir_image_count = 0;

        while (it.hasNext()) {
            try {
                QString next_path = it.next();
                total_scanned_counter++;

                /* Ultra-fast path extension check BEFORE any disk I/O or stat() call */
                if (is_image_path(next_path)) {
                    QFileInfo qfi = it.fileInfo();
                    if (!qfi.isSymLink()) {
                        JanusFileInfo info;
                        info.filepath = QDir::toNativeSeparators(qfi.absoluteFilePath()).toStdString();
                        info.filename = qfi.fileName().toStdString();
                        info.file_size = qfi.size();
                        info.mtime = qfi.lastModified().toMSecsSinceEpoch() / 1000.0;

                        uint64_t file_id = 0;
                        janus_get_file_stat(info.filepath, info.nlink, file_id);

                        size_groups[info.file_size].push_back(info);
                        result.total_images_found++;
                        dir_image_count++;
                    }
                }

                /* Ticker update every 25ms for ultra-responsive live counting */
                auto now = std::chrono::steady_clock::now();
                if (std::chrono::duration_cast<std::chrono::milliseconds>(now - last_progress_time).count() >= 25 || total_scanned_counter == 1) {
                    last_progress_time = now;
                    if (config.progress_cb) {
                        int last_slash = next_path.lastIndexOf('/');
                        QString fname = (last_slash != -1) ? next_path.mid(last_slash + 1) : next_path;
                        std::string progress_msg = "File esaminati: " + std::to_string(total_scanned_counter) + " (" +
                                                   std::to_string(result.total_images_found) + " foto trovate) — " +
                                                   fname.toStdString();
                        config.progress_cb("Fase 1: Conta ed Indicizzazione Elementi", total_scanned_counter, 0, progress_msg);
                    }
                }
            } catch (...) {
                continue;
            }
        }
        janus_log("[INDEXING] Finita analisi cartella " + clean_dir.toStdString() + ": " + std::to_string(total_scanned_counter) + " file esaminati, " + std::to_string(dir_image_count) + " immagini trovate.");
    }

    result.total_scanned_files = total_scanned_counter;
    janus_log("[STAT] Totale file esaminati: " + std::to_string(total_scanned_counter) + ", Immagini trovate: " + std::to_string(result.total_images_found));

    if (result.total_images_found == 0) {
        janus_log("[END] Nessuna immagine trovata nelle cartelle specificate.");
        if (config.progress_cb) {
            config.progress_cb("Completato", total_scanned_counter, total_scanned_counter, "Nessun file immagine trovato nelle cartelle selezionate.");
        }
        return result;
    }

    if (config.mode == "perceptual") {
        /* PERCEPTUAL (dHash) SCANNING MODE */
        std::vector<JanusFileInfo> all_images;
        for (auto &pair : size_groups) {
            for (auto &info : pair.second) {
                all_images.push_back(info);
            }
        }

        if (all_images.size() < 2) {
            janus_log("[END] Meno di 2 immagini trovate per la scansione percettiva.");
            if (config.progress_cb) {
                config.progress_cb("Completato", result.total_images_found, result.total_images_found, "Analisi completata: meno di 2 immagini.");
            }
            return result;
        }

        if (config.progress_cb) {
            std::string msg = "Calcolo Hash Percettivo (dHash) per " + std::to_string(all_images.size()) + " foto...";
            config.progress_cb("Fase 2: Calcolo dHash Percettivo", 0, all_images.size(), msg);
        }

        /* Multithreaded dHash computation */
        size_t num_images = all_images.size();
        last_progress_time = std::chrono::steady_clock::now();

        unsigned int num_threads = std::thread::hardware_concurrency();
        if (num_threads == 0) num_threads = 4;

        std::vector<std::future<void>> futures;
        size_t chunk_size = (num_images + num_threads - 1) / num_threads;

        std::atomic<size_t> completed_counter{0};

        for (unsigned int t = 0; t < num_threads; ++t) {
            size_t start_idx = t * chunk_size;
            size_t end_idx = std::min(start_idx + chunk_size, num_images);
            if (start_idx >= end_idx) break;

            futures.push_back(std::async(std::launch::async, [&all_images, start_idx, end_idx, &completed_counter, &config, &last_progress_time, num_images]() {
                for (size_t i = start_idx; i < end_idx; ++i) {
                    janus_compute_dhash_and_color(all_images[i].filepath, all_images[i].dhash, all_images[i].is_monochrome);
                    size_t c = ++completed_counter;
                    
                    auto now = std::chrono::steady_clock::now();
                    if (std::chrono::duration_cast<std::chrono::milliseconds>(now - last_progress_time).count() >= 50 || c == num_images) {
                        last_progress_time = now;
                        if (config.progress_cb) {
                            config.progress_cb("Fase 2: Calcolo dHash Percettivo", c, num_images, all_images[i].filename);
                        }
                    }
                }
            }));
        }

        for (auto &f : futures) f.wait();

        /* Filter out failed/unreadable images */
        std::vector<JanusFileInfo> valid_images;
        for (auto &img : all_images) {
            if (img.dhash != 0) {
                valid_images.push_back(img);
            }
        }

        janus_log("[dHash] Calcolato dHash per " + std::to_string(valid_images.size()) + " foto valide.");

        /* Union-Find (Disjoint Set Union) clustering by Hamming Distance <= config.similarity_threshold */
        size_t N = valid_images.size();
        std::vector<int> parent(N);
        for (size_t i = 0; i < N; ++i) parent[i] = i;

        auto find_set = [&](auto &self, int i) -> int {
            if (parent[i] == i) return i;
            return parent[i] = self(self, parent[i]);
        };

        auto union_sets = [&](int a, int b) {
            int root_a = find_set(find_set, a);
            int root_b = find_set(find_set, b);
            if (root_a != root_b) {
                parent[root_b] = root_a;
            }
        };

        int threshold = config.similarity_threshold;
        if (threshold < 0) threshold = 0;
        if (threshold > 64) threshold = 64;

        for (size_t i = 0; i < N; ++i) {
            for (size_t j = i + 1; j < N; ++j) {
                if (config.strict_color_match && (valid_images[i].is_monochrome != valid_images[j].is_monochrome)) {
                    continue; // Do not pair B&W with Color photos when strict_color_match is enabled
                }
                int dist = janus_hamming_distance(valid_images[i].dhash, valid_images[j].dhash);
                if (dist <= threshold) {
                    union_sets(i, j);
                }
            }
        }

        /* Group files by Union-Find root */
        std::unordered_map<int, std::vector<JanusFileInfo>> clusters;
        for (size_t i = 0; i < N; ++i) {
            int root = find_set(find_set, i);
            clusters[root].push_back(valid_images[i]);
        }

        /* Build JanusDuplicateGroups */
        uint32_t group_id = 1;
        for (auto &pair : clusters) {
            if (pair.second.size() > 1) {
                JanusDuplicateGroup group;
                group.group_id = group_id++;
                group.mode = "perceptual";
                
                std::stringstream ss;
                ss << "dHash:0x" << std::hex << pair.second[0].dhash;
                group.hash_str = ss.str();
                group.files = pair.second;

                /* Sort files in group so largest/newest or master is first */
                std::sort(group.files.begin(), group.files.end(), [](const JanusFileInfo &a, const JanusFileInfo &b) {
                    return a.file_size > b.file_size; // Larger photo (uncompressed) first
                });

                for (size_t i = 1; i < group.files.size(); i++) {
                    result.total_wasted_bytes += group.files[i].file_size;
                }

                compute_group_trash_stats(group);
                result.groups.push_back(group);
            }
        }

        janus_log("[FINISH] Scansione percettiva dHash completata. Gruppi trovati: " + std::to_string(result.groups.size()));

        if (config.progress_cb) {
            std::string msg = "Analisi percettiva completata. Trovati " + std::to_string(result.groups.size()) + " gruppi duplicati.";
            config.progress_cb("Completato", N, N, msg);
        }

        return result;
    }

    /* Phase 2: Filter candidate size groups with > 1 file */
    std::vector<JanusFileInfo> size_candidates;
    for (auto &pair : size_groups) {
        if (pair.second.size() > 1) {
            for (auto &f : pair.second) {
                size_candidates.push_back(f);
            }
        }
    }

    janus_log("[FILTER 1] Candidate per dimensione identica: " + std::to_string(size_candidates.size()) + " file");

    if (size_candidates.empty()) {
        janus_log("[END] Nessuna coincidenza di dimensione trovata.");
        if (config.progress_cb) {
            config.progress_cb("Completato", result.total_images_found, result.total_images_found, "Analisi completata: nessun duplicato per dimensione.");
        }
        return result;
    }

    /* Phase 2.5: Fast 8KB Header Sampling Filter */
    if (config.progress_cb) {
        std::string msg = "Campionamento veloce 8KB per " + std::to_string(size_candidates.size()) + " foto...";
        config.progress_cb("Fase 2: Campionamento 8KB", 0, size_candidates.size(), msg);
    }

    std::unordered_map<std::string, std::vector<JanusFileInfo>> header_groups;
    size_t processed_8kb = 0;
    last_progress_time = std::chrono::steady_clock::now();

    for (auto &info : size_candidates) {
        std::string header_hash = janus_compute_header_hash(info.filepath);
        if (!header_hash.empty()) {
            std::string key = std::to_string(info.file_size) + "_" + header_hash;
            header_groups[key].push_back(info);
        }
        processed_8kb++;

        auto now = std::chrono::steady_clock::now();
        if (std::chrono::duration_cast<std::chrono::milliseconds>(now - last_progress_time).count() >= 30 || processed_8kb == size_candidates.size()) {
            last_progress_time = now;
            if (config.progress_cb) {
                config.progress_cb("Fase 2: Campionamento 8KB", processed_8kb, size_candidates.size(), info.filename);
            }
        }
    }

    std::vector<JanusFileInfo> final_candidates;
    for (auto &pair : header_groups) {
        if (pair.second.size() > 1) {
            for (auto &f : pair.second) {
                final_candidates.push_back(f);
            }
        }
    }

    janus_log("[FILTER 2] Candidate dopo campionamento 8KB: " + std::to_string(final_candidates.size()) + " file");

    if (final_candidates.empty()) {
        janus_log("[END] Nessun duplicato confermato dal campionamento 8KB.");
        if (config.progress_cb) {
            config.progress_cb("Completato", result.total_images_found, result.total_images_found, "Analisi completata: nessun duplicato 8KB.");
        }
        return result;
    }

    /* Phase 3: Full SHA-256 on surviving candidate matches */
    if (config.progress_cb) {
        std::string msg = "Analisi finale SHA-256 su " + std::to_string(final_candidates.size()) + " foto confermate...";
        config.progress_cb("Fase 3: SHA-256 Finale", 0, final_candidates.size(), msg);
    }

    std::unordered_map<std::string, std::vector<JanusFileInfo>> sha_groups;
    size_t processed_sha = 0;
    last_progress_time = std::chrono::steady_clock::now();

    for (auto &info : final_candidates) {
        info.sha256 = janus_compute_sha256(info.filepath);
        if (!info.sha256.empty()) {
            sha_groups[info.sha256].push_back(info);
        }
        processed_sha++;

        auto now = std::chrono::steady_clock::now();
        if (std::chrono::duration_cast<std::chrono::milliseconds>(now - last_progress_time).count() >= 30 || processed_sha == final_candidates.size()) {
            last_progress_time = now;
            if (config.progress_cb) {
                config.progress_cb("Fase 3: SHA-256 Finale", processed_sha, final_candidates.size(), info.filename);
            }
        }
    }

    /* Phase 4: Construct Duplicate Groups */
    uint32_t group_id = 1;
    for (auto &pair : sha_groups) {
        if (pair.second.size() > 1) {
            JanusDuplicateGroup group;
            group.group_id = group_id++;
            group.mode = config.mode;
            group.hash_str = pair.first;
            group.files = pair.second;

            /* Calculate wasted bytes */
            for (size_t i = 1; i < group.files.size(); i++) {
                result.total_wasted_bytes += group.files[i].file_size;
            }

            compute_group_trash_stats(group);
            result.groups.push_back(group);
        }
    }

    janus_log("[FINISH] Scansione completata. Gruppi duplicati trovati: " + std::to_string(result.groups.size()));

    if (config.progress_cb) {
        std::string msg = "Inizio generazione griglia...";
        config.progress_cb("Fase 4: Generazione Griglia", result.groups.size(), result.groups.size(), msg);
    }

    return result;
}
