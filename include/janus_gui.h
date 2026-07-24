/**
 * @file janus_gui.h
 * @brief Native C++/Qt6 Desktop GUI Header for Janus Duplicate Photo Finder (v0.5.1).
 * Features right-aligned MenuBar (Settings ⚙️, Help ❓), dynamic country flags (🇬🇧 UK flag for English),
 * expanded i18n support (EN, IT, ES, FR, DE, RU, ZH, JP, KO, AR), and QSettings persistence.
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
#include <QMenuBar>
#include <QMenu>
#include <QAction>
#include <QDialog>
#include <QComboBox>
#include <QLocale>
#include <QSettings>
#include <atomic>
#include <mutex>
#include <map>
#include <string>

enum class JanusLang {
    System,
    English,   // 🇬🇧 UK Flag
    Italian,   // 🇮🇹
    Spanish,   // 🇪🇸
    French,    // 🇫🇷
    German,    // 🇩🇪
    Russian,   // 🇷🇺
    Chinese,   // 🇨🇳
    Japanese,  // 🇯🇵
    Korean,    // 🇰🇷
    Arabic,    // 🇸🇦
    Romanian,  // 🇷🇴
    Portuguese // 🇵🇹
};

class Janusi18n {
public:
    static JanusLang current_lang;
    static bool use_system_lang;

    static void init();
    static JanusLang detect_system_lang();
    static void set_language(JanusLang lang, bool use_system);
    static JanusLang get_effective_language();

    static QString tr(const QString &key);
    static QString tooltip(const QString &key);
};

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

class LanguageDialogC : public QDialog {
    Q_OBJECT
public:
    QCheckBox *chk_use_system;
    QComboBox *combo_lang;

    explicit LanguageDialogC(QWidget *parent = nullptr);
};

class PhotoCardWidgetC : public QFrame {
    Q_OBJECT
public:
    JanusFileInfo file_info;
    bool is_master;
    std::string master_filepath;
    size_t card_index;

    QCheckBox *chk_select = nullptr;
    QLabel *lbl_img = nullptr;
    QLabel *lbl_meta = nullptr;
    QLabel *lbl_filepath = nullptr;
    QPushButton *btn_link = nullptr;
    QPushButton *btn_del = nullptr;
    QPushButton *btn_make_master = nullptr;
    bool thumbnail_loaded = false;

    PhotoCardWidgetC(const JanusFileInfo &info, bool master, const std::string &master_path, size_t index, QWidget *parent = nullptr);
    bool is_card_selected() const;
    void set_selected(bool sel);
    void load_thumbnail_lazy();
    void retranslate_ui();

signals:
    void linkClicked(size_t index);
    void deleteClicked(size_t index);
    void makeMasterClicked(size_t index);

private:
    void update_card_style();
};

class DuplicateGroupRowWidgetC : public QFrame {
    Q_OBJECT
public:
    JanusDuplicateGroup group;
    std::vector<PhotoCardWidgetC*> card_widgets;
    QWidget *cards_container = nullptr;
    QHBoxLayout *cards_layout = nullptr;
    QLabel *lbl_title = nullptr;
    QPushButton *btn_link_all = nullptr;
    QPushButton *btn_del_all = nullptr;

    DuplicateGroupRowWidgetC(const JanusDuplicateGroup &grp, QWidget *parent = nullptr);
    int select_same_filename_duplicates();
    void set_all_selection(bool selected);
    void rebuild_cards();
    void retranslate_ui();

private slots:
    void on_card_link(size_t index);
    void on_card_delete(size_t index);
    void on_card_make_master(size_t index);
    void on_group_link_all();
    void on_group_delete_all();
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
    void show_language_dialog();
    void show_about_dialog();
    void retranslate_ui();

private:
    std::vector<std::string> selected_dirs;
    QString log_file_path;
    ScanWorkerThread *scan_thread = nullptr;
    QTimer *ui_timer = nullptr;

    QMenuBar *menu_bar = nullptr;
    QPushButton *btn_menu_settings = nullptr;
    QPushButton *btn_menu_help = nullptr;
    QMenu *settings_menu = nullptr;
    QAction *act_language = nullptr;

    QGroupBox *ctrl_box;
    QLabel *lbl_directories;
    QPushButton *btn_add_dir;
    QPushButton *btn_clear_dirs;
    QRadioButton *rad_exact;
    QRadioButton *rad_perceptual;
    QLabel *lbl_threshold_title;
    QLabel *lbl_threshold_val;
    QSlider *slider_threshold;
    QCheckBox *chk_color_strict;
    QPushButton *btn_start;
    QPushButton *btn_stop;
    QProgressBar *progress_bar;

    QGroupBox *filter_box;
    QPushButton *btn_smart;
    QPushButton *btn_select_all;
    QPushButton *btn_deselect_all;
    QLabel *lbl_stats;
    QPushButton *btn_batch_link;
    QPushButton *btn_batch_del;

    QScrollArea *scroll_area = nullptr;
    QVBoxLayout *rows_layout;
    std::vector<DuplicateGroupRowWidgetC*> row_widgets;
    std::vector<JanusDuplicateGroup> pending_groups;
    size_t current_group_render_index = 0;
};

#endif // JANUS_GUI_H
