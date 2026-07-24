/**
 * @file janus_gui.cpp
 * @brief Native C++/Qt6 Desktop GUI Implementation for Janus with Full UI Feature Restoration.
 * Includes filepath display, card action buttons (Link, Delete, Set-Master), and group action buttons.
 */

#include "janus_gui.h"
#include <QFileDialog>
#include <QMessageBox>
#include <QImageReader>
#include <QPixmap>
#include <QStatusBar>
#include <QTimer>
#include <QCoreApplication>
#include <QScrollBar>
#include <algorithm>

/* --- PhotoCardWidgetC --- */
PhotoCardWidgetC::PhotoCardWidgetC(const JanusFileInfo &info, bool master, const std::string &master_path, size_t index, QWidget *parent)
    : QFrame(parent), file_info(info), is_master(master), master_filepath(master_path), card_index(index) {

    setFixedSize(220, 340);
    update_card_style();

    QVBoxLayout *layout = new QVBoxLayout(this);
    layout->setContentsMargins(8, 8, 8, 8);
    layout->setSpacing(3);

    /* 1. Badge Header: Master vs Duplicate vs Link */
    QHBoxLayout *badge_layout = new QHBoxLayout();
    QLabel *lbl_type_badge = new QLabel(this);
    lbl_type_badge->setStyleSheet("font-weight: bold; font-size: 10px; padding: 2px 6px; border-radius: 4px;");

    if (is_master) {
        lbl_type_badge->setText("👑 MASTER");
        lbl_type_badge->setStyleSheet(lbl_type_badge->styleSheet() + "background-color: #22c55e; color: white;");
    } else {
        lbl_type_badge->setText("📋 DUPLICATO");
        lbl_type_badge->setStyleSheet(lbl_type_badge->styleSheet() + "background-color: #ef4444; color: white;");
    }
    badge_layout->addWidget(lbl_type_badge);

    if (file_info.nlink > 1) {
        QLabel *lbl_link_badge = new QLabel(QString("🔗 LINK (%1)").arg(file_info.nlink), this);
        lbl_link_badge->setStyleSheet("background-color: #3b82f6; color: white; font-weight: bold; font-size: 10px; padding: 2px 6px; border-radius: 4px;");
        badge_layout->addWidget(lbl_link_badge);
    }
    badge_layout->addStretch();

    if (!is_master) {
        chk_select = new QCheckBox(this);
        chk_select->setStyleSheet("QCheckBox::indicator { width: 16px; height: 16px; }");
        connect(chk_select, &QCheckBox::toggled, this, [this](bool) {
            update_card_style();
        });
        badge_layout->addWidget(chk_select);
    }
    layout->addLayout(badge_layout);

    /* 2. Thumbnail Image Placeholder (Zero I/O on creation) */
    lbl_img = new QLabel(this);
    lbl_img->setFixedSize(204, 120);
    lbl_img->setAlignment(Qt::AlignCenter);
    lbl_img->setText("📷 Caricamento...");
    lbl_img->setStyleSheet("background-color: #e2e8f0; color: #64748b; font-size: 11px; border-radius: 4px;");
    layout->addWidget(lbl_img);

    /* 3. Filename Header */
    QLabel *lbl_filename = new QLabel(QString::fromStdString(file_info.filename), this);
    lbl_filename->setFont(QFont("Sans-serif", 9, QFont::Bold));
    lbl_filename->setToolTip(QString::fromStdString(file_info.filepath));
    lbl_filename->setStyleSheet("color: #0f172a;");
    layout->addWidget(lbl_filename);

    /* 4. Meta Info Label */
    lbl_meta = new QLabel("Metadati in caricamento...", this);
    lbl_meta->setStyleSheet("color: #64748b; font-size: 10px;");
    layout->addWidget(lbl_meta);

    /* 5. FULL FILEPATH LABEL (CRITICAL RESTORATION) */
    lbl_filepath = new QLabel(QString::fromStdString(file_info.filepath), this);
    lbl_filepath->setStyleSheet("color: #64748b; font-size: 9px; line-height: 1.1;");
    lbl_filepath->setToolTip(QString::fromStdString(file_info.filepath));
    lbl_filepath->setWordWrap(true);
    lbl_filepath->setFixedHeight(32);
    layout->addWidget(lbl_filepath);

    /* 6. CARD ACTION BUTTONS (Link, Elimina, Imposta Master) */
    if (!is_master) {
        QHBoxLayout *btn_row = new QHBoxLayout();
        btn_row->setSpacing(4);

        btn_link = new QPushButton("Link", this);
        btn_link->setStyleSheet("background-color: #3b82f6; color: white; font-weight: bold; font-size: 10px; border-radius: 4px; padding: 4px;");
        connect(btn_link, &QPushButton::clicked, this, [this]() {
            emit linkClicked(card_index);
        });

        btn_del = new QPushButton("Elimina", this);
        btn_del->setStyleSheet("background-color: #ef4444; color: white; font-weight: bold; font-size: 10px; border-radius: 4px; padding: 4px;");
        connect(btn_del, &QPushButton::clicked, this, [this]() {
            emit deleteClicked(card_index);
        });

        btn_row->addWidget(btn_link);
        btn_row->addWidget(btn_del);
        layout->addLayout(btn_row);

        btn_make_master = new QPushButton("Imposta Master", this);
        btn_make_master->setStyleSheet("background-color: #e2e8f0; color: #334155; font-size: 10px; border-radius: 4px; padding: 3px; border: none;");
        connect(btn_make_master, &QPushButton::clicked, this, [this]() {
            emit makeMasterClicked(card_index);
        });
        layout->addWidget(btn_make_master);
    } else {
        QLabel *lbl_master_footer = new QLabel("👑 Foto Master Preferita", this);
        lbl_master_footer->setAlignment(Qt::AlignCenter);
        lbl_master_footer->setStyleSheet("color: #16a34a; font-weight: bold; font-size: 10px; padding: 6px; background-color: #dcfce7; border-radius: 4px;");
        layout->addWidget(lbl_master_footer);
    }
}

void PhotoCardWidgetC::load_thumbnail_lazy() {
    if (thumbnail_loaded) return;
    thumbnail_loaded = true;

    QImageReader reader(QString::fromStdString(file_info.filepath));
    reader.setAutoTransform(true);
    QSize origSize = reader.size();
    if (origSize.isValid()) {
        file_info.width = origSize.width();
        file_info.height = origSize.height();
        file_info.format = reader.format().toUpper().toStdString();
        reader.setScaledSize(origSize.scaled(204, 120, Qt::KeepAspectRatio));
    }
    QImage img = reader.read();
    if (!img.isNull()) {
        lbl_img->setPixmap(QPixmap::fromImage(img));
    } else {
        lbl_img->setText("⚠️ Non Disponibile");
    }

    if (lbl_meta) {
        double size_mb = (double)file_info.file_size / (1024.0 * 1024.0);
        lbl_meta->setText(QString("%1x%2 • %3 MB • %4")
                              .arg(file_info.width)
                              .arg(file_info.height)
                              .arg(size_mb, 0, 'f', 2)
                              .arg(QString::fromStdString(file_info.format)));
    }
}

bool PhotoCardWidgetC::is_card_selected() const {
    return chk_select && chk_select->isChecked();
}

void PhotoCardWidgetC::set_selected(bool sel) {
    if (!is_master && chk_select) {
        chk_select->setChecked(sel);
        update_card_style();
    }
}

void PhotoCardWidgetC::update_card_style() {
    if (is_master) {
        setStyleSheet("PhotoCardWidgetC { background-color: #f0fdf4; border: 2px solid #22c55e; border-radius: 8px; }");
    } else if (is_card_selected()) {
        setStyleSheet("PhotoCardWidgetC { background-color: #eff6ff; border: 2px solid #3b82f6; border-radius: 8px; }");
    } else {
        setStyleSheet("PhotoCardWidgetC { background-color: #fef2f2; border: 1px solid #fca5a5; border-radius: 8px; }");
    }
}

/* --- DuplicateGroupRowWidgetC --- */
DuplicateGroupRowWidgetC::DuplicateGroupRowWidgetC(const JanusDuplicateGroup &grp, QWidget *parent)
    : QFrame(parent), group(grp) {

    setFrameShape(QFrame::StyledPanel);
    setStyleSheet("DuplicateGroupRowWidgetC { background-color: #ffffff; border: 1px solid #e2e8f0; border-radius: 10px; margin-bottom: 8px; }");

    QVBoxLayout *layout = new QVBoxLayout(this);
    layout->setContentsMargins(10, 8, 10, 8);
    layout->setSpacing(6);

    /* Row Header Layout: Title on Left, Group Action Buttons on Right */
    QHBoxLayout *header_layout = new QHBoxLayout();

    uint64_t wasted_bytes = 0;
    for (size_t i = 1; i < group.files.size(); i++) {
        wasted_bytes += group.files[i].file_size;
    }
    double wasted_mb = (double)wasted_bytes / (1024.0 * 1024.0);

    QString title = QString("Gruppo #%1 — %2 foto identiche (Spazio sprecato: %3 MB)")
                        .arg(group.group_id)
                        .arg(group.files.size())
                        .arg(wasted_mb, 0, 'f', 2);
    QLabel *lbl_title = new QLabel(title, this);
    lbl_title->setFont(QFont("Sans-serif", 10, QFont::Bold));
    lbl_title->setStyleSheet("color: #1e293b;");
    header_layout->addWidget(lbl_title);
    header_layout->addStretch();

    /* RESTORATION OF GROUP ACTION BUTTONS (Crea Link a Tutti i Duplicati / Elimina Tutti i Duplicati) */
    QPushButton *btn_link_all = new QPushButton("Crea Link a Tutti i Duplicati", this);
    btn_link_all->setStyleSheet("background-color: #2563eb; color: white; font-weight: bold; font-size: 11px; border-radius: 6px; padding: 5px 10px;");
    connect(btn_link_all, &QPushButton::clicked, this, &DuplicateGroupRowWidgetC::on_group_link_all);

    QPushButton *btn_del_all = new QPushButton("Elimina Tutti i Duplicati", this);
    btn_del_all->setStyleSheet("background-color: #dc2626; color: white; font-weight: bold; font-size: 11px; border-radius: 6px; padding: 5px 10px;");
    connect(btn_del_all, &QPushButton::clicked, this, &DuplicateGroupRowWidgetC::on_group_delete_all);

    header_layout->addWidget(btn_link_all);
    header_layout->addWidget(btn_del_all);
    layout->addLayout(header_layout);

    /* Cards Scroll Container */
    QScrollArea *cards_scroll = new QScrollArea(this);
    cards_scroll->setWidgetResizable(true);
    cards_scroll->setFixedHeight(360);
    cards_scroll->setFrameShape(QFrame::NoFrame);
    cards_scroll->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    cards_scroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAsNeeded);

    cards_container = new QWidget(cards_scroll);
    cards_layout = new QHBoxLayout(cards_container);
    cards_layout->setContentsMargins(4, 4, 4, 4);
    cards_layout->setSpacing(10);

    rebuild_cards();

    cards_scroll->setWidget(cards_container);
    layout->addWidget(cards_scroll);
}

void DuplicateGroupRowWidgetC::rebuild_cards() {
    /* Clear existing card widgets and layout items */
    QLayoutItem *child;
    while ((child = cards_layout->takeAt(0)) != nullptr) {
        if (child->widget()) {
            child->widget()->deleteLater();
        }
        delete child;
    }
    card_widgets.clear();

    std::string master_path = group.master_file().filepath;

    /* Always add Master card (i = 0) FIRST, followed by duplicate cards (i = 1..N) */
    for (size_t i = 0; i < group.files.size(); i++) {
        PhotoCardWidgetC *card = new PhotoCardWidgetC(group.files[i], (i == 0), master_path, i, cards_container);
        cards_layout->addWidget(card);
        card_widgets.push_back(card);

        connect(card, &PhotoCardWidgetC::linkClicked, this, &DuplicateGroupRowWidgetC::on_card_link);
        connect(card, &PhotoCardWidgetC::deleteClicked, this, &DuplicateGroupRowWidgetC::on_card_delete);
        connect(card, &PhotoCardWidgetC::makeMasterClicked, this, &DuplicateGroupRowWidgetC::on_card_make_master);
    }
    cards_layout->addStretch();
}

void DuplicateGroupRowWidgetC::on_card_link(size_t index) {
    if (index >= group.files.size() || index == 0) return;
    std::string master_path = group.master_file().filepath;
    std::string dup_path = group.files[index].filepath;
    std::string msg;

    if (janus_create_hard_link(master_path, dup_path, msg)) {
        QMessageBox::information(this, "Link Creato", QString("Collegamento Hard Link creato con successo per:\n%1").arg(QString::fromStdString(dup_path)));
        group.files[index].nlink++;
        rebuild_cards();
    } else {
        QMessageBox::critical(this, "Errore Link", QString("Impossibile creare l'Hard Link:\n%1").arg(QString::fromStdString(msg)));
    }
}

void DuplicateGroupRowWidgetC::on_card_delete(size_t index) {
    if (index >= group.files.size() || index == 0) return;
    std::string dup_path = group.files[index].filepath;

    auto res = QMessageBox::question(this, "Conferma Eliminazione",
                                     QString("Sei sicuro di voler eliminare definitivamente il file duplicato?\n\n%1").arg(QString::fromStdString(dup_path)),
                                     QMessageBox::Yes | QMessageBox::No);

    if (res == QMessageBox::Yes) {
        std::string msg;
        if (janus_delete_file(dup_path, true, msg)) {
            QMessageBox::information(this, "Eliminato", "File eliminato con successo!");
            card_widgets[index]->setEnabled(false);
            card_widgets[index]->setStyleSheet("PhotoCardWidgetC { background-color: #f3f4f6; opacity: 0.5; border: 1px dashed #9ca3af; }");
        } else {
            QMessageBox::critical(this, "Errore Eliminazione", QString("Impossibile eliminare il file:\n%1").arg(QString::fromStdString(msg)));
        }
    }
}

void DuplicateGroupRowWidgetC::on_card_make_master(size_t index) {
    if (index >= group.files.size() || index == 0) return;

    /* Swap candidate card with position 0 (Master) */
    std::swap(group.files[0], group.files[index]);

    /* Rebuild the cards row with the new master */
    rebuild_cards();
}

void DuplicateGroupRowWidgetC::on_group_link_all() {
    if (group.files.size() < 2) return;
    std::string master_path = group.master_file().filepath;
    int count = 0;

    for (size_t i = 1; i < group.files.size(); i++) {
        std::string dup_path = group.files[i].filepath;
        std::string msg;
        if (janus_create_hard_link(master_path, dup_path, msg)) {
            count++;
            group.files[i].nlink++;
        }
    }

    QMessageBox::information(this, "Link di Gruppo Creati", QString("Creati **%1 collegamenti** per il Gruppo #%2!").arg(count).arg(group.group_id));
    rebuild_cards();
}

void DuplicateGroupRowWidgetC::on_group_delete_all() {
    if (group.files.size() < 2) return;

    auto res = QMessageBox::question(this, "Conferma Eliminazione Gruppo",
                                     QString("Sei sicuro di voler eliminare TUTTI i %1 duplicati del Gruppo #%2? (Il file master verrà conservato)")
                                         .arg(group.files.size() - 1)
                                         .arg(group.group_id),
                                     QMessageBox::Yes | QMessageBox::No);

    if (res == QMessageBox::Yes) {
        int count = 0;
        for (size_t i = 1; i < group.files.size(); i++) {
            std::string dup_path = group.files[i].filepath;
            std::string msg;
            if (janus_delete_file(dup_path, true, msg)) {
                count++;
                if (i < card_widgets.size()) {
                    card_widgets[i]->setEnabled(false);
                    card_widgets[i]->setStyleSheet("PhotoCardWidgetC { background-color: #f3f4f6; opacity: 0.5; border: 1px dashed #9ca3af; }");
                }
            }
        }
        QMessageBox::information(this, "Eliminazione Completata", QString("Eliminati **%1 duplicati** del Gruppo #%2 con successo!").arg(count).arg(group.group_id));
    }
}

int DuplicateGroupRowWidgetC::select_same_filename_duplicates() {
    int count = 0;
    if (group.files.size() < 2) return 0;
    QString master_name = QString::fromStdString(group.master_file().filename).toLower();

    for (size_t i = 1; i < card_widgets.size(); i++) {
        QString dup_name = QString::fromStdString(card_widgets[i]->file_info.filename).toLower();
        if (dup_name == master_name) {
            card_widgets[i]->set_selected(true);
            count++;
        } else {
            card_widgets[i]->set_selected(false);
        }
    }
    return count;
}

void DuplicateGroupRowWidgetC::set_all_selection(bool selected) {
    for (size_t i = 1; i < card_widgets.size(); i++) {
        card_widgets[i]->set_selected(selected);
    }
}

/* --- MainWindowC --- */
MainWindowC::MainWindowC(const QString &log_path, QWidget *parent)
    : QMainWindow(parent), log_file_path(log_path) {

    setWindowTitle(QString("Janus C++ Native — Duplicate Photo Finder v%1").arg(JANUS_VERSION));
    resize(1240, 860);

    QWidget *central = new QWidget(this);
    setCentralWidget(central);

    QVBoxLayout *main_layout = new QVBoxLayout(central);
    main_layout->setContentsMargins(15, 15, 15, 15);
    main_layout->setSpacing(12);

    /* 1. Config Box */
    QGroupBox *ctrl_box = new QGroupBox("Configurazione Scansione Nativa C++", this);
    QVBoxLayout *ctrl_layout = new QVBoxLayout(ctrl_box);

    QHBoxLayout *dir_layout = new QHBoxLayout();
    lbl_directories = new QLabel("Nessuna cartella selezionata", this);
    lbl_directories->setStyleSheet("background-color: #f1f5f9; padding: 6px 10px; border-radius: 6px; color: #334155;");

    QPushButton *btn_add_dir = new QPushButton("📁 Aggiungi Cartella...", this);
    btn_add_dir->setStyleSheet("background-color: #0f172a; color: white; font-weight: bold; border-radius: 6px; padding: 6px 12px;");
    connect(btn_add_dir, &QPushButton::clicked, this, &MainWindowC::select_directory);

    QPushButton *btn_clear_dirs = new QPushButton("Pulisci", this);
    connect(btn_clear_dirs, &QPushButton::clicked, this, &MainWindowC::clear_directories);

    dir_layout->addWidget(lbl_directories, 1);
    dir_layout->addWidget(btn_add_dir);
    dir_layout->addWidget(btn_clear_dirs);
    ctrl_layout->addLayout(dir_layout);

    /* Radio Mode Buttons */
    QHBoxLayout *mode_layout = new QHBoxLayout();
    rad_exact = new QRadioButton("Duplicati Esatti (Bit-per-Bit / SHA-256 in C++)", this);
    rad_exact->setChecked(true);
    rad_perceptual = new QRadioButton("Duplicati Visivi (dHash SIMD - Stessa foto, diversi formati/risoluzioni)", this);
    mode_layout->addWidget(rad_exact);
    mode_layout->addWidget(rad_perceptual);
    mode_layout->addStretch();
    ctrl_layout->addLayout(mode_layout);

    /* Start / Stop Buttons */
    QHBoxLayout *action_layout = new QHBoxLayout();
    btn_start = new QPushButton("▶ AVVIA SCANSIONE", this);
    btn_start->setFont(QFont("Sans-serif", 11, QFont::Bold));
    btn_start->setStyleSheet("background-color: #16a34a; color: white; border-radius: 6px; padding: 10px 20px;");
    connect(btn_start, &QPushButton::clicked, this, &MainWindowC::start_scan);

    btn_stop = new QPushButton("⏹ Annulla", this);
    btn_stop->setEnabled(false);
    btn_stop->setStyleSheet("background-color: #dc2626; color: white; font-weight: bold; border-radius: 6px; padding: 10px 20px;");
    connect(btn_stop, &QPushButton::clicked, this, &MainWindowC::stop_scan);

    action_layout->addWidget(btn_start);
    action_layout->addWidget(btn_stop);
    action_layout->addStretch();
    ctrl_layout->addLayout(action_layout);

    main_layout->addWidget(ctrl_box);

    /* 2. Progress Tracker */
    progress_bar = new QProgressBar(this);
    progress_bar->setFormat("%p% - Pronto per la scansione");
    main_layout->addWidget(progress_bar);

    /* 3. Toolbar Smart Selection & Actions */
    QGroupBox *filter_box = new QGroupBox("🔍 Selezione Intelligente & Azioni di Massa", this);
    QVBoxLayout *filter_layout = new QVBoxLayout(filter_box);

    QHBoxLayout *rule_row = new QHBoxLayout();
    QPushButton *btn_smart = new QPushButton("🎯 SELEZIONA SOLO STESSO NOME FILE", this);
    btn_smart->setStyleSheet("background-color: #8b5cf6; color: white; font-weight: bold; border-radius: 6px; padding: 6px 12px; font-size: 11px;");
    connect(btn_smart, &QPushButton::clicked, this, &MainWindowC::select_same_filename);

    QPushButton *btn_select_all = new QPushButton("☑ Seleziona Tutti i Duplicati", this);
    btn_select_all->setStyleSheet("background-color: #475569; color: white; border-radius: 6px; padding: 6px 12px; font-size: 11px;");
    connect(btn_select_all, &QPushButton::clicked, this, &MainWindowC::select_all_duplicates);

    QPushButton *btn_deselect_all = new QPushButton("☐ Deseleziona Tutti", this);
    btn_deselect_all->setStyleSheet("background-color: #94a3b8; color: white; border-radius: 6px; padding: 6px 12px; font-size: 11px;");
    connect(btn_deselect_all, &QPushButton::clicked, this, &MainWindowC::deselect_all);

    rule_row->addWidget(btn_smart);
    rule_row->addWidget(btn_select_all);
    rule_row->addWidget(btn_deselect_all);
    rule_row->addStretch();
    filter_layout->addLayout(rule_row);

    QHBoxLayout *action_row = new QHBoxLayout();
    lbl_stats = new QLabel("Nessun risultato disponibile.", this);
    lbl_stats->setFont(QFont("Sans-serif", 10, QFont::Bold));
    lbl_stats->setStyleSheet("color: #334155;");

    QPushButton *btn_batch_link = new QPushButton("🔗 Link a Selezionati", this);
    btn_batch_link->setStyleSheet("background-color: #2563eb; color: white; font-weight: bold; border-radius: 6px; padding: 6px 14px;");
    connect(btn_batch_link, &QPushButton::clicked, this, &MainWindowC::batch_link_selected);

    QPushButton *btn_batch_del = new QPushButton("🗑️ Elimina Selezionati", this);
    btn_batch_del->setStyleSheet("background-color: #dc2626; color: white; font-weight: bold; border-radius: 6px; padding: 6px 14px;");
    connect(btn_batch_del, &QPushButton::clicked, this, &MainWindowC::batch_delete_selected);

    action_row->addWidget(lbl_stats);
    action_row->addStretch();
    action_row->addWidget(btn_batch_link);
    action_row->addWidget(btn_batch_del);
    filter_layout->addLayout(action_row);

    main_layout->addWidget(filter_box);

    /* 4. Report Grid Scroll Area with Scroll Listener for Lazy Thumbnail Loading */
    scroll_area = new QScrollArea(this);
    scroll_area->setWidgetResizable(true);
    scroll_area->setFrameShape(QFrame::NoFrame);

    QWidget *rows_container = new QWidget(scroll_area);
    rows_layout = new QVBoxLayout(rows_container);
    rows_layout->setContentsMargins(0, 0, 0, 0);
    rows_layout->setSpacing(10);
    rows_layout->addStretch();

    scroll_area->setWidget(rows_container);
    main_layout->addWidget(scroll_area, 1);

    /* Connect scroll bar listener for Lazy On-the-Fly Thumbnail Generation */
    connect(scroll_area->verticalScrollBar(), &QScrollBar::valueChanged, this, &MainWindowC::update_visible_thumbnails);

    /* 5. Status Bar */
    setStatusBar(new QStatusBar(this));
    QString status_msg = QString("Janus C++ v%1 — Pronto.").arg(JANUS_VERSION);
    if (!log_file_path.isEmpty()) {
        status_msg += QString(" [📄 LOG ATTIVO: %1]").arg(log_file_path);
    }
    statusBar()->showMessage(status_msg);
}

void MainWindowC::select_directory() {
    QString dir = QFileDialog::getExistingDirectory(this, "Seleziona Cartella di Scansione");
    if (!dir.isEmpty()) {
        std::string d = dir.toStdString();
        if (std::find(selected_dirs.begin(), selected_dirs.end(), d) == selected_dirs.end()) {
            selected_dirs.push_back(d);
            QString text;
            for (size_t i = 0; i < selected_dirs.size(); i++) {
                if (i > 0) text += " ; ";
                text += QString::fromStdString(selected_dirs[i]);
            }
            lbl_directories->setText(text);
        }
    }
}

void MainWindowC::clear_directories() {
    selected_dirs.clear();
    lbl_directories->setText("Nessuna cartella selezionata");
}

void MainWindowC::start_scan() {
    if (selected_dirs.empty()) {
        QMessageBox::warning(this, "Attenzione", "Seleziona almeno una cartella prima di avviare la scansione!");
        return;
    }

    btn_start->setEnabled(false);
    btn_stop->setEnabled(true);

    /* INSTANT VISUAL FEEDBACK AT THE EXACT MILLISECOND OF CLICK */
    progress_bar->setRange(0, 0);
    progress_bar->setFormat("🔍 Fase 1: Conta ed indicizzazione elementi... [File esaminati: 0 | Foto trovate: 0]");
    statusBar()->showMessage("🔍 Fase 1: Conta ed indicizzazione elementi in corso...");
    QCoreApplication::processEvents();

    if (scan_thread) {
        scan_thread->deleteLater();
    }

    scan_thread = new ScanWorkerThread();
    scan_thread->config.directories = selected_dirs;
    scan_thread->config.mode = rad_exact->isChecked() ? "exact" : "perceptual";

    connect(scan_thread, &ScanWorkerThread::progressUpdated, this, [this](QString phase, int cur, int tot, QString msg) {
        if (tot == 0) {
            progress_bar->setRange(0, 0);
            progress_bar->setFormat(QString("[%1] %2").arg(phase).arg(msg));
        } else {
            progress_bar->setRange(0, 100);
            int pct = (cur * 100) / tot;
            progress_bar->setValue(pct);
            progress_bar->setFormat(QString("[%1] %2% (%3/%4) — %5").arg(phase).arg(pct).arg(cur).arg(tot).arg(msg));
        }
        statusBar()->showMessage(QString("[%1] %2").arg(phase).arg(msg));
    });

    connect(scan_thread, &ScanWorkerThread::finished, this, &MainWindowC::on_scan_finished);
    scan_thread->start();
}

void MainWindowC::update_ui_from_thread() {
}

void MainWindowC::stop_scan() {
    if (scan_thread) {
        scan_thread->terminate();
        btn_start->setEnabled(true);
        btn_stop->setEnabled(false);
        progress_bar->setRange(0, 100);
        progress_bar->setValue(0);
        progress_bar->setFormat("Scansione annullata.");
        statusBar()->showMessage("Scansione annullata dall'utente.");
    }
}

void MainWindowC::on_scan_finished() {
    btn_start->setEnabled(true);
    btn_stop->setEnabled(false);

    for (auto *w : row_widgets) {
        w->deleteLater();
    }
    row_widgets.clear();

    pending_groups = scan_thread->result.groups;
    current_group_render_index = 0;

    double wasted_gb = (double)scan_thread->result.total_wasted_bytes / (1024.0 * 1024.0 * 1024.0);

    lbl_stats->setText(QString("Trovati %1 gruppi duplicati (%2 GB spreco)")
                        .arg(pending_groups.size())
                        .arg(wasted_gb, 0, 'f', 2));

    if (pending_groups.empty()) {
        progress_bar->setRange(0, 100);
        progress_bar->setValue(100);
        progress_bar->setFormat(QString("✅ [Completato] 0 gruppi duplicati (%1 file esaminati)").arg(scan_thread->result.total_scanned_files));
        statusBar()->showMessage("✅ Scansione completata. Nessun duplicato trovato.");

        if (scan_thread->result.total_images_found == 0) {
            QMessageBox::information(this, "Esito Scansione", QString("Nessuna foto trovata nella cartella selezionata!\n(Sono state esamine %1 voci)").arg(scan_thread->result.total_scanned_files));
        } else {
            QMessageBox::information(this, "Esito Scansione", QString("Trovate %1 foto, ma nessun duplicato presente!").arg(scan_thread->result.total_images_found));
        }
        return;
    }

    progress_bar->setRange(0, 100);
    progress_bar->setValue(0);
    progress_bar->setFormat(QString("🖼️ Sto generando riga 0 di %1 (0%%)...").arg(pending_groups.size()));
    statusBar()->showMessage(QString("🖼️ Sto generando riga 0 di %1...").arg(pending_groups.size()));
    QCoreApplication::processEvents();

    render_next_group_batch();
}

void MainWindowC::render_next_group_batch() {
    size_t batch_size = 10;
    size_t end_index = std::min(current_group_render_index + batch_size, pending_groups.size());

    for (size_t i = current_group_render_index; i < end_index; i++) {
        DuplicateGroupRowWidgetC *row = new DuplicateGroupRowWidgetC(pending_groups[i], this);
        rows_layout->insertWidget(rows_layout->count() - 1, row);
        row_widgets.push_back(row);
    }

    current_group_render_index = end_index;
    update_visible_thumbnails();

    int pct = (int)((current_group_render_index * 100) / pending_groups.size());

    progress_bar->setRange(0, 100);
    progress_bar->setValue(pct);
    progress_bar->setFormat(QString("🖼️ Sto generando riga %1 di %2 (%3%%)...").arg(current_group_render_index).arg(pending_groups.size()).arg(pct));
    statusBar()->showMessage(QString("🖼️ Sto generando riga %1 di %2 (%3%%)...").arg(current_group_render_index).arg(pending_groups.size()).arg(pct));

    QCoreApplication::processEvents();

    if (current_group_render_index < pending_groups.size()) {
        QTimer::singleShot(2, this, &MainWindowC::render_next_group_batch);
    } else {
        progress_bar->setRange(0, 100);
        progress_bar->setValue(100);
        progress_bar->setFormat(QString("✅ Completato! Mostrate %1 righe / gruppi duplicati (%2 file esaminati)").arg(pending_groups.size()).arg(scan_thread->result.total_scanned_files));
        statusBar()->showMessage(QString("✅ Completato! Mostrate %1 righe / gruppi duplicati.").arg(pending_groups.size()));
    }
}

void MainWindowC::update_visible_thumbnails() {
    if (!scroll_area || row_widgets.empty()) return;

    QWidget *content = scroll_area->widget();
    if (!content) return;

    int visible_top = scroll_area->verticalScrollBar()->value() - 400;
    int visible_bottom = visible_top + scroll_area->viewport()->height() + 800;

    for (auto *row : row_widgets) {
        int row_top = row->y();
        int row_bottom = row_top + row->height();

        if (row_bottom >= visible_top && row_top <= visible_bottom) {
            for (auto *card : row->card_widgets) {
                card->load_thumbnail_lazy();
            }
        }
    }
}

void MainWindowC::select_same_filename() {
    int count = 0;
    for (auto *row : row_widgets) {
        count += row->select_same_filename_duplicates();
    }
    QMessageBox::information(this, "Selezione Completata", QString("Selezionati automaticamente **%1 duplicati** che condividono lo stesso nome del master!").arg(count));
}

void MainWindowC::select_all_duplicates() {
    for (auto *row : row_widgets) {
        row->set_all_selection(true);
    }
}

void MainWindowC::deselect_all() {
    for (auto *row : row_widgets) {
        row->set_all_selection(false);
    }
}

void MainWindowC::batch_link_selected() {
    int count = 0;
    for (auto *row : row_widgets) {
        std::string master_path = row->group.master_file().filepath;
        for (auto *card : row->card_widgets) {
            if (card->is_card_selected()) {
                std::string msg;
                if (janus_create_hard_link(master_path, card->file_info.filepath, msg)) {
                    count++;
                }
            }
        }
    }
    QMessageBox::information(this, "Completato", QString("Creati **%1 collegamenti** con successo!").arg(count));
}

void MainWindowC::batch_delete_selected() {
    int count = 0;
    for (auto *row : row_widgets) {
        for (auto *card : row->card_widgets) {
            if (card->is_card_selected()) {
                std::string msg;
                if (janus_delete_file(card->file_info.filepath, true, msg)) {
                    count++;
                    card->setEnabled(false);
                }
            }
        }
    }
    QMessageBox::information(this, "Completato", QString("Eliminati **%1 duplicati** con successo!").arg(count));
}
