/**
 * @file janus_gui.h
 * @brief Native C++/Qt6 Desktop GUI Header for Janus Duplicate Photo Finder.
 * Supports Lazy On-the-Fly Thumbnail Generation for smooth, instant scrolling and low memory usage.
 */

#ifndef JANUS_GUI_H
#define JANUS_GUI_H

#include "janus.h"
#include "janus_scanner.h"
#include "janus_linker.h"

#include <QMainWindow>
#include <QWidget>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QPushButton>
#include <QLabel>
#include <QCheckBox>
#include <QRadioButton>
#include <QSlider>
#include <QProgressBar>
#include <QScrollArea>
#include <QFrame>
#include <QGroupBox>
#include <QThread>
#include <QTimer>
#include <atomic>
#include <mutex>

class ScanWorkerThread : public QThread {
    Q_OBJECT
public:
    JanusScannerConfig config;
    JanusScanResult result;

signals:
    void progressUpdated(QString phase, int current, int total, QString msg);

protected:
    void run() override {
        config.progress_cb = [this](const std::string &phase, uint64_t current, uint64_t total, const std::string &msg) {
            emit progressUpdated(QString::fromStdString(phase), (int)current, (int)total, QString::fromStdString(msg));
        };
        result = janus_scan_execute(config);
    }
};

class PhotoCardWidgetC : public QFrame {
    Q_OBJECT
public:
    JanusFileInfo file_info;
    bool is_master;
    std::string master_filepath;
    QCheckBox *chk_select = nullptr;
    QLabel *lbl_img = nullptr;
    QLabel *lbl_meta = nullptr;
    bool thumbnail_loaded = false;

    PhotoCardWidgetC(const JanusFileInfo &info, bool master, const std::string &master_path, QWidget *parent = nullptr);
    bool is_card_selected() const;
    void set_selected(bool sel);
    void load_thumbnail_lazy();

private:
    void update_card_style();
};

class DuplicateGroupRowWidgetC : public QFrame {
    Q_OBJECT
public:
    JanusDuplicateGroup group;
    std::vector<PhotoCardWidgetC*> card_widgets;

    DuplicateGroupRowWidgetC(const JanusDuplicateGroup &grp, QWidget *parent = nullptr);
    int select_same_filename_duplicates();
    void set_all_selection(bool selected);
};

class MainWindowC : public QMainWindow {
    Q_OBJECT
public:
    explicit MainWindowC(const QString &log_path = "", QWidget *parent = nullptr);

private slots:
    void select_directory();
    void clear_directories();
    void start_scan();
    void stop_scan();
    void on_scan_finished();
    void update_ui_from_thread();
    void render_next_group_batch();
    void update_visible_thumbnails();
    void select_same_filename();
    void select_all_duplicates();
    void deselect_all();
    void batch_link_selected();
    void batch_delete_selected();

private:
    std::vector<std::string> selected_dirs;
    QString log_file_path;
    ScanWorkerThread *scan_thread = nullptr;
    QTimer *ui_timer = nullptr;

    QLabel *lbl_directories;
    QRadioButton *rad_exact;
    QRadioButton *rad_perceptual;
    QSlider *slider_threshold;
    QPushButton *btn_start;
    QPushButton *btn_stop;
    QProgressBar *progress_bar;
    QLabel *lbl_stats;
    QScrollArea *scroll_area = nullptr;
    QVBoxLayout *rows_layout;
    std::vector<DuplicateGroupRowWidgetC*> row_widgets;
    std::vector<JanusDuplicateGroup> pending_groups;
    size_t current_group_render_index = 0;
};

#endif // JANUS_GUI_H
