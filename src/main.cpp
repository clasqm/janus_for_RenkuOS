/**
 * @file main.cpp
 * @brief Janus Native C++/Qt6 Application Entry Point with Debug Logging.
 */

#include <QApplication>
#include <QFont>
#include <fstream>
#include <mutex>
#include <chrono>
#include <iomanip>
#include "janus.h"
#include "janus_gui.h"

std::string g_log_file_path = "";
static std::mutex g_log_mutex;

void janus_log(const std::string &msg) {
    if (g_log_file_path.empty()) return;
    std::lock_guard<std::mutex> lock(g_log_mutex);
    std::ofstream ofs(g_log_file_path, std::ios::app);
    if (ofs.is_open()) {
        auto now = std::chrono::system_clock::to_time_t(std::chrono::system_clock::now());
        struct tm tm_buf;
#if defined(_WIN32)
        localtime_s(&tm_buf, &now);
#else
        localtime_r(&now, &tm_buf);
#endif
        ofs << std::put_time(&tm_buf, "[%Y-%m-%d %H:%M:%S] ") << msg << std::endl;
    }
}

int main(int argc, char *argv[]) {
    QApplication app(argc, argv);
    app.setApplicationName("Janus Duplicate Photo Finder C++");
    app.setOrganizationName("LeonardoCorato");

    QFont font("Segoe UI", 10);
    app.setFont(font);

    QString log_path;
    for (int i = 1; i < argc; i++) {
        std::string arg = argv[i];
        if (arg == "-l" || arg == "--log") {
            log_path = "janus_debug.log";
            g_log_file_path = "janus_debug.log";
            janus_log("=== JANUS C++ START LOGGING ===");
        }
    }

    MainWindowC window(log_path);
    window.show();

    return app.exec();
}
