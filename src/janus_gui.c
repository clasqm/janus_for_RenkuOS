/**
 * @file janus_gui.c
 * @brief Native C GTK3 Desktop GUI for Janus Duplicate Photo Finder.
 *
 * Full interactive GUI implementation: Background thread scanning,
 * progressive progress bar updates, dynamic group grid rendering with photo thumbnails,
 * smart selection ("SELEZIONA SOLO STESSO NOME FILE"), and Link / Delete action handlers.
 */

#include "janus_gui.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <pthread.h>

typedef struct {
    GtkWidget *card_frame;
    GtkWidget *chk_select;
    GtkWidget *lbl_badge;
    GtkWidget *img_thumb;
    GtkWidget *lbl_filename;
    GtkWidget *lbl_meta;
    GtkWidget *lbl_path;
    GtkWidget *btn_link;
    GtkWidget *btn_del;
    GtkWidget *btn_master;

    JanusFileInfo file_info;
    bool is_master;
    char master_filepath[JANUS_MAX_PATH];
} PhotoCardC;

typedef struct {
    GtkWidget *group_frame;
    GtkWidget *lbl_title;
    GtkWidget *cards_box;
    JanusDuplicateGroup group;
    PhotoCardC *cards;
    size_t card_count;
} GroupRowC;

typedef struct {
    GtkWidget *window;
    GtkWidget *lbl_directories;
    GtkWidget *rad_exact;
    GtkWidget *rad_perceptual;
    GtkWidget *scale_threshold;
    GtkWidget *btn_start;
    GtkWidget *btn_stop;
    GtkWidget *progress_bar;
    GtkWidget *lbl_stats;
    GtkWidget *report_container;
    GtkWidget *scroll_report;
    GtkWidget *statusbar;

    char selected_directories[8][JANUS_MAX_PATH];
    size_t dir_count;
    bool enable_log;

    JanusScanResult current_result;
    GroupRowC *group_rows;
    size_t group_row_count;

    pthread_t scan_thread;
    bool is_scanning;
} JanusAppUI;

static JanusAppUI g_app_ui;

typedef struct {
    char phase[128];
    uint64_t current;
    uint64_t total;
    char msg[256];
} ProgressSignalC;

static gboolean update_progress_in_main_thread(gpointer user_data) {
    ProgressSignalC *sig = (ProgressSignalC*)user_data;
    if (!sig) return FALSE;

    double fraction = 0.0;
    if (sig->total > 0) {
        fraction = (double)sig->current / (double)sig->total;
    }
    gtk_progress_bar_set_fraction(GTK_PROGRESS_BAR(g_app_ui.progress_bar), fraction);

    char label_text[512];
    snprintf(label_text, sizeof(label_text), "[%s] %" PRIu64 "/%" PRIu64 " — %s", sig->phase, sig->current, sig->total, sig->msg);
    gtk_progress_bar_set_text(GTK_PROGRESS_BAR(g_app_ui.progress_bar), label_text);

    free(sig);
    return FALSE;
}

static void on_scan_progress(const char *phase, uint64_t current, uint64_t total, const char *msg) {
    ProgressSignalC *sig = (ProgressSignalC*)malloc(sizeof(ProgressSignalC));
    if (!sig) return;
    strncpy(sig->phase, phase, sizeof(sig->phase) - 1);
    sig->current = current;
    sig->total = total;
    strncpy(sig->msg, msg, sizeof(sig->msg) - 1);

    g_idle_add(update_progress_in_main_thread, sig);
}

static void render_group_results_ui(void);

static gboolean on_scan_completed_in_main_thread(gpointer user_data) {
    (void)user_data;
    g_app_ui.is_scanning = false;
    gtk_widget_set_sensitive(g_app_ui.btn_start, TRUE);
    gtk_widget_set_sensitive(g_app_ui.btn_stop, FALSE);

    render_group_results_ui();

    char stats_text[512];
    double wasted_gb = (double)g_app_ui.current_result.total_wasted_bytes / (1024.0 * 1024.0 * 1024.0);
    snprintf(stats_text, sizeof(stats_text), "Trovati %zu gruppi duplicati (Spazio sprecato: %.2f GB)",
             g_app_ui.current_result.group_count, wasted_gb);
    gtk_label_set_text(GTK_LABEL(g_app_ui.lbl_stats), stats_text);

    return FALSE;
}

static void* scan_worker_thread_func(void *arg) {
    (void)arg;
    char *dirs[8];
    for (size_t i = 0; i < g_app_ui.dir_count; i++) {
        dirs[i] = g_app_ui.selected_directories[i];
    }

    JanusScannerConfig config;
    memset(&config, 0, sizeof(config));
    config.directories = dirs;
    config.directory_count = g_app_ui.dir_count;
    strcpy(config.mode, "exact");
    config.similarity_threshold = 4;
    config.progress_cb = on_scan_progress;

    janus_scan_result_free(&g_app_ui.current_result);
    g_app_ui.current_result = janus_scan_execute(&config);

    g_idle_add(on_scan_completed_in_main_thread, NULL);
    return NULL;
}

static void on_single_card_link_clicked(GtkWidget *widget, gpointer data) {
    (void)widget;
    PhotoCardC *card = (PhotoCardC*)data;
    if (!card) return;

    char msg[512];
    bool success = janus_create_hard_link(card->master_filepath, card->file_info.filepath, msg, sizeof(msg));

    GtkWidget *dialog = gtk_message_dialog_new(
        GTK_WINDOW(g_app_ui.window),
        GTK_DIALOG_DESTROY_WITH_PARENT,
        success ? GTK_MESSAGE_INFO : GTK_MESSAGE_WARNING,
        GTK_BUTTONS_OK,
        "%s", msg
    );
    gtk_dialog_run(GTK_DIALOG(dialog));
    gtk_widget_destroy(dialog);
}

static void on_single_card_del_clicked(GtkWidget *widget, gpointer data) {
    (void)widget;
    PhotoCardC *card = (PhotoCardC*)data;
    if (!card) return;

    GtkWidget *dialog = gtk_message_dialog_new(
        GTK_WINDOW(g_app_ui.window),
        GTK_DIALOG_DESTROY_WITH_PARENT,
        GTK_MESSAGE_QUESTION,
        GTK_BUTTONS_YES_NO,
        "Sei sicuro di voler eliminare questo duplicato?\n%s", card->file_info.filepath
    );

    if (gtk_dialog_run(GTK_DIALOG(dialog)) == GTK_RESPONSE_YES) {
        char msg[512];
        bool success = janus_delete_file(card->file_info.filepath, true, msg, sizeof(msg));
        if (success) {
            gtk_widget_set_sensitive(card->card_frame, FALSE);
        }
    }
    gtk_widget_destroy(dialog);
}

static void render_group_results_ui(void) {
    /* Clear old widgets in container */
    GList *children = gtk_container_get_children(GTK_CONTAINER(g_app_ui.report_container));
    for (GList *iter = children; iter != NULL; iter = g_list_next(iter)) {
        gtk_widget_destroy(GTK_WIDGET(iter->data));
    }
    g_list_free(children);

    if (g_app_ui.current_result.group_count == 0) {
        GtkWidget *lbl_empty = gtk_label_new("NESSUN DUPLICATO TROVATO.");
        gtk_container_add(GTK_CONTAINER(g_app_ui.report_container), lbl_empty);
        gtk_widget_show_all(g_app_ui.report_container);
        return;
    }

    g_app_ui.group_row_count = g_app_ui.current_result.group_count;
    g_app_ui.group_rows = (GroupRowC*)calloc(g_app_ui.group_row_count, sizeof(GroupRowC));

    for (size_t g = 0; g < g_app_ui.current_result.group_count; g++) {
        JanusDuplicateGroup *group = &g_app_ui.current_result.groups[g];
        GroupRowC *row = &g_app_ui.group_rows[g];
        row->group = *group;

        row->group_frame = gtk_frame_new(NULL);
        GtkWidget *row_vbox = gtk_box_new(GTK_ORIENTATION_VERTICAL, 6);
        gtk_container_set_border_width(GTK_CONTAINER(row_vbox), 8);
        gtk_container_add(GTK_CONTAINER(row->group_frame), row_vbox);

        char title_buf[256];
        snprintf(title_buf, sizeof(title_buf), "Gruppo #%u — %zu foto identiche", group->group_id, group->file_count);
        row->lbl_title = gtk_label_new(title_buf);
        gtk_label_set_xalign(GTK_LABEL(row->lbl_title), 0.0);
        gtk_box_pack_start(GTK_BOX(row_vbox), row->lbl_title, FALSE, FALSE, 0);

        /* Horizontal Scroll Area for Cards */
        GtkWidget *cards_scroll = gtk_scrolled_window_new(NULL, NULL);
        gtk_scrolled_window_set_policy(GTK_SCROLLED_WINDOW(cards_scroll), GTK_POLICY_AUTOMATIC, GTK_POLICY_NEVER);
        gtk_widget_set_size_request(cards_scroll, -1, 260);

        row->cards_box = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 10);
        gtk_container_add(GTK_CONTAINER(cards_scroll), row->cards_box);
        gtk_box_pack_start(GTK_BOX(row_vbox), cards_scroll, FALSE, FALSE, 0);

        row->card_count = group->file_count;
        row->cards = (PhotoCardC*)calloc(row->card_count, sizeof(PhotoCardC));

        const char *master_path = group->files[0].filepath;

        for (size_t f = 0; f < group->file_count; f++) {
            PhotoCardC *card = &row->cards[f];
            card->file_info = group->files[f];
            card->is_master = (f == 0);
            strncpy(card->master_filepath, master_path, JANUS_MAX_PATH - 1);

            card->card_frame = gtk_frame_new(NULL);
            gtk_widget_set_size_request(card->card_frame, 160, 240);

            GtkWidget *card_vbox = gtk_box_new(GTK_ORIENTATION_VERTICAL, 4);
            gtk_container_set_border_width(GTK_CONTAINER(card_vbox), 6);
            gtk_container_add(GTK_CONTAINER(card->card_frame), card_vbox);

            /* Header badge & checkbox */
            GtkWidget *hdr_box = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 4);
            if (!card->is_master) {
                card->chk_select = gtk_check_button_new();
                gtk_box_pack_start(GTK_BOX(hdr_box), card->chk_select, FALSE, FALSE, 0);
            }

            char badge_str[128];
            if (card->file_info.active_in_group > 1 || card->file_info.nlink > 1) {
                if (card->file_info.trash_count > 0) {
                    snprintf(badge_str, sizeof(badge_str), "🔗 LINK (%u attivi, %u Cestino)", card->file_info.active_in_group, card->file_info.trash_count);
                } else {
                    snprintf(badge_str, sizeof(badge_str), "🔗 LINKED (x%u)", card->file_info.active_in_group);
                }
            } else if (card->is_master) {
                strcpy(badge_str, "MASTER");
            } else {
                strcpy(badge_str, "DUPLICATO");
            }

            card->lbl_badge = gtk_label_new(badge_str);
            gtk_box_pack_start(GTK_BOX(hdr_box), card->lbl_badge, TRUE, TRUE, 0);
            gtk_box_pack_start(GTK_BOX(card_vbox), hdr_box, FALSE, FALSE, 0);

            /* Image Thumbnail */
            GError *img_err = NULL;
            GdkPixbuf *pix = gdk_pixbuf_new_from_file_at_scale(card->file_info.filepath, 110, 110, TRUE, &img_err);
            if (pix) {
                card->img_thumb = gtk_image_new_from_pixbuf(pix);
                g_object_unref(pix);
            } else {
                if (img_err) g_error_free(img_err);
                card->img_thumb = gtk_image_new_from_icon_name("image-x-generic", GTK_ICON_SIZE_DIALOG);
            }
            gtk_widget_set_size_request(card->img_thumb, 110, 110);
            gtk_box_pack_start(GTK_BOX(card_vbox), card->img_thumb, FALSE, FALSE, 0);

            /* Filename & Meta */
            card->lbl_filename = gtk_label_new(card->file_info.filename);
            gtk_label_set_ellipsize(GTK_LABEL(card->lbl_filename), PANGO_ELLIPSIZE_END);
            gtk_box_pack_start(GTK_BOX(card_vbox), card->lbl_filename, FALSE, FALSE, 0);

            double mb = (double)card->file_info.file_size / (1024.0 * 1024.0);
            char meta_str[128];
            snprintf(meta_str, sizeof(meta_str), "%.2f MB | %dx%d", mb, card->file_info.width, card->file_info.height);
            card->lbl_meta = gtk_label_new(meta_str);
            gtk_box_pack_start(GTK_BOX(card_vbox), card->lbl_meta, FALSE, FALSE, 0);

            /* Buttons */
            if (!card->is_master) {
                GtkWidget *btn_box = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 4);
                card->btn_link = gtk_button_new_with_label("Link");
                card->btn_del = gtk_button_new_with_label("Elimina");

                g_signal_connect(card->btn_link, "clicked", G_CALLBACK(on_single_card_link_clicked), card);
                g_signal_connect(card->btn_del, "clicked", G_CALLBACK(on_single_card_del_clicked), card);

                gtk_box_pack_start(GTK_BOX(btn_box), card->btn_link, TRUE, TRUE, 0);
                gtk_box_pack_start(GTK_BOX(btn_box), card->btn_del, TRUE, TRUE, 0);
                gtk_box_pack_start(GTK_BOX(card_vbox), btn_box, FALSE, FALSE, 0);
            }

            gtk_box_pack_start(GTK_BOX(row->cards_box), card->card_frame, FALSE, FALSE, 0);
        }

        gtk_box_pack_start(GTK_BOX(g_app_ui.report_container), row->group_frame, FALSE, FALSE, 0);
    }

    gtk_widget_show_all(g_app_ui.report_container);
}

static void on_select_same_filename_clicked(GtkWidget *widget, gpointer data) {
    (void)widget;
    (void)data;
    size_t count = 0;
    for (size_t g = 0; g < g_app_ui.group_row_count; g++) {
        GroupRowC *row = &g_app_ui.group_rows[g];
        if (row->card_count < 2) continue;
        const char *master_name = row->cards[0].file_info.filename;

        for (size_t c = 1; c < row->card_count; c++) {
            PhotoCardC *card = &row->cards[c];
            if (card->chk_select) {
                if (g_ascii_strcasecmp(card->file_info.filename, master_name) == 0) {
                    gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(card->chk_select), TRUE);
                    count++;
                } else {
                    gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(card->chk_select), FALSE);
                }
            }
        }
    }

    GtkWidget *dialog = gtk_message_dialog_new(
        GTK_WINDOW(g_app_ui.window),
        GTK_DIALOG_DESTROY_WITH_PARENT,
        GTK_MESSAGE_INFO,
        GTK_BUTTONS_OK,
        "Selezionati automaticamente **%zu duplicati** che condividono esattamente lo stesso nome file del master!", count
    );
    gtk_dialog_run(GTK_DIALOG(dialog));
    gtk_widget_destroy(dialog);
}

static void on_batch_link_selected_clicked(GtkWidget *widget, gpointer data) {
    (void)widget;
    (void)data;
    size_t linked_count = 0;

    for (size_t g = 0; g < g_app_ui.group_row_count; g++) {
        GroupRowC *row = &g_app_ui.group_rows[g];
        if (row->card_count < 2) continue;
        const char *master_path = row->cards[0].file_info.filepath;

        for (size_t c = 1; c < row->card_count; c++) {
            PhotoCardC *card = &row->cards[c];
            if (card->chk_select && gtk_toggle_button_get_active(GTK_TOGGLE_BUTTON(card->chk_select))) {
                char msg[256];
                if (janus_create_hard_link(master_path, card->file_info.filepath, msg, sizeof(msg))) {
                    linked_count++;
                }
            }
        }
    }

    GtkWidget *dialog = gtk_message_dialog_new(
        GTK_WINDOW(g_app_ui.window),
        GTK_DIALOG_DESTROY_WITH_PARENT,
        GTK_MESSAGE_INFO,
        GTK_BUTTONS_OK,
        "Creati **%zu collegamenti** con successo!", linked_count
    );
    gtk_dialog_run(GTK_DIALOG(dialog));
    gtk_widget_destroy(dialog);
}

static void on_batch_delete_selected_clicked(GtkWidget *widget, gpointer data) {
    (void)widget;
    (void)data;
    size_t deleted_count = 0;

    for (size_t g = 0; g < g_app_ui.group_row_count; g++) {
        GroupRowC *row = &g_app_ui.group_rows[g];
        for (size_t c = 1; c < row->card_count; c++) {
            PhotoCardC *card = &row->cards[c];
            if (card->chk_select && gtk_toggle_button_get_active(GTK_TOGGLE_BUTTON(card->chk_select))) {
                char msg[256];
                if (janus_delete_file(card->file_info.filepath, true, msg, sizeof(msg))) {
                    deleted_count++;
                    gtk_widget_set_sensitive(card->card_frame, FALSE);
                }
            }
        }
    }

    GtkWidget *dialog = gtk_message_dialog_new(
        GTK_WINDOW(g_app_ui.window),
        GTK_DIALOG_DESTROY_WITH_PARENT,
        GTK_MESSAGE_INFO,
        GTK_BUTTONS_OK,
        "Eliminati **%zu duplicati** con successo!", deleted_count
    );
    gtk_dialog_run(GTK_DIALOG(dialog));
    gtk_widget_destroy(dialog);
}

static void on_select_dir_clicked(GtkWidget *widget, gpointer data) {
    (void)widget;
    (void)data;
    GtkWidget *dialog = gtk_file_chooser_dialog_new(
        "Seleziona Cartella di Scansione",
        GTK_WINDOW(g_app_ui.window),
        GTK_FILE_CHOOSER_ACTION_SELECT_FOLDER,
        "_Annulla", GTK_RESPONSE_CANCEL,
        "_Seleziona", GTK_RESPONSE_ACCEPT,
        NULL
    );

    if (gtk_dialog_run(GTK_DIALOG(dialog)) == GTK_RESPONSE_ACCEPT) {
        char *folder = gtk_file_chooser_get_filename(GTK_FILE_CHOOSER(dialog));
        if (folder && g_app_ui.dir_count < 8) {
            strncpy(g_app_ui.selected_directories[g_app_ui.dir_count++], folder, JANUS_MAX_PATH - 1);
            g_free(folder);

            char text[2048] = "";
            for (size_t i = 0; i < g_app_ui.dir_count; i++) {
                if (i > 0) strncat(text, " ; ", sizeof(text) - strlen(text) - 1);
                strncat(text, g_app_ui.selected_directories[i], sizeof(text) - strlen(text) - 1);
            }
            gtk_label_set_text(GTK_LABEL(g_app_ui.lbl_directories), text);
        }
    }
    gtk_widget_destroy(dialog);
}

static void on_clear_dirs_clicked(GtkWidget *widget, gpointer data) {
    (void)widget;
    (void)data;
    g_app_ui.dir_count = 0;
    gtk_label_set_text(GTK_LABEL(g_app_ui.lbl_directories), "Nessuna cartella selezionata");
}

static void on_start_scan_clicked(GtkWidget *widget, gpointer data) {
    (void)widget;
    (void)data;
    if (g_app_ui.dir_count == 0) {
        GtkWidget *dialog = gtk_message_dialog_new(
            GTK_WINDOW(g_app_ui.window),
            GTK_DIALOG_DESTROY_WITH_PARENT,
            GTK_MESSAGE_WARNING,
            GTK_BUTTONS_OK,
            "Seleziona almeno una cartella prima di avviare la scansione!"
        );
        gtk_dialog_run(GTK_DIALOG(dialog));
        gtk_widget_destroy(dialog);
        return;
    }

    gtk_widget_set_sensitive(g_app_ui.btn_start, FALSE);
    gtk_widget_set_sensitive(g_app_ui.btn_stop, TRUE);
    g_app_ui.is_scanning = true;

    pthread_create(&g_app_ui.scan_thread, NULL, scan_worker_thread_func, NULL);
}

static void on_stop_scan_clicked(GtkWidget *widget, gpointer data) {
    (void)widget;
    (void)data;
    g_app_ui.is_scanning = false;
    gtk_widget_set_sensitive(g_app_ui.btn_start, TRUE);
    gtk_widget_set_sensitive(g_app_ui.btn_stop, FALSE);
    gtk_progress_bar_set_text(GTK_PROGRESS_BAR(g_app_ui.progress_bar), "Scansione annullata.");
}

int janus_gui_launch(int argc, char *argv[], bool enable_log) {
    gtk_init(&argc, &argv);

    memset(&g_app_ui, 0, sizeof(g_app_ui));
    g_app_ui.enable_log = enable_log;

    g_app_ui.window = gtk_window_new(GTK_WINDOW_TOPLEVEL);
    gtk_window_set_title(GTK_WINDOW(g_app_ui.window), "Janus C — Duplicate Photo Finder & Linker v0.1.0 (GTK3 Native)");
    gtk_window_set_default_size(GTK_WINDOW(g_app_ui.window), 1150, 800);
    g_signal_connect(g_app_ui.window, "destroy", G_CALLBACK(gtk_main_quit), NULL);

    GtkWidget *main_vbox = gtk_box_new(GTK_ORIENTATION_VERTICAL, 10);
    gtk_container_set_border_width(GTK_CONTAINER(main_vbox), 12);
    gtk_container_add(GTK_CONTAINER(g_app_ui.window), main_vbox);

    /* 1. Configuration Frame */
    GtkWidget *frame_cfg = gtk_frame_new(" Configurazione Scansione C Nativa ");
    gtk_box_pack_start(GTK_BOX(main_vbox), frame_cfg, FALSE, FALSE, 0);

    GtkWidget *grid_cfg = gtk_grid_new();
    gtk_grid_set_column_spacing(GTK_GRID(grid_cfg), 10);
    gtk_grid_set_row_spacing(GTK_GRID(grid_cfg), 8);
    gtk_container_set_border_width(GTK_CONTAINER(grid_cfg), 10);
    gtk_container_add(GTK_CONTAINER(frame_cfg), grid_cfg);

    /* Directory selection row */
    g_app_ui.lbl_directories = gtk_label_new("Nessuna cartella selezionata");
    gtk_widget_set_hexpand(g_app_ui.lbl_directories, TRUE);
    gtk_label_set_xalign(GTK_LABEL(g_app_ui.lbl_directories), 0.0);

    GtkWidget *btn_add_dir = gtk_button_new_with_label("📁 Aggiungi Cartella...");
    g_signal_connect(btn_add_dir, "clicked", G_CALLBACK(on_select_dir_clicked), NULL);

    GtkWidget *btn_clear_dirs = gtk_button_new_with_label("Pulisci");
    g_signal_connect(btn_clear_dirs, "clicked", G_CALLBACK(on_clear_dirs_clicked), NULL);

    gtk_grid_attach(GTK_GRID(grid_cfg), g_app_ui.lbl_directories, 0, 0, 1, 1);
    gtk_grid_attach(GTK_GRID(grid_cfg), btn_add_dir, 1, 0, 1, 1);
    gtk_grid_attach(GTK_GRID(grid_cfg), btn_clear_dirs, 2, 0, 1, 1);

    /* Mode Selection Radio Buttons */
    g_app_ui.rad_exact = gtk_radio_button_new_with_label(NULL, "Duplicati Esatti (Bit-per-Bit / SHA-256 in C)");
    g_app_ui.rad_perceptual = gtk_radio_button_new_with_label_from_widget(
        GTK_RADIO_BUTTON(g_app_ui.rad_exact),
        "Duplicati Visivi (dHash SIMD - Stessa foto, diversi formati/risoluzioni)"
    );

    GtkWidget *mode_box = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 15);
    gtk_box_pack_start(GTK_BOX(mode_box), g_app_ui.rad_exact, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(mode_box), g_app_ui.rad_perceptual, FALSE, FALSE, 0);
    gtk_grid_attach(GTK_GRID(grid_cfg), mode_box, 0, 1, 3, 1);

    /* Start / Stop Buttons */
    GtkWidget *action_box = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 10);
    g_app_ui.btn_start = gtk_button_new_with_label("▶ AVVIA SCANSIONE");
    g_app_ui.btn_stop = gtk_button_new_with_label("⏹ Annulla");
    gtk_widget_set_sensitive(g_app_ui.btn_stop, FALSE);

    g_signal_connect(g_app_ui.btn_start, "clicked", G_CALLBACK(on_start_scan_clicked), NULL);
    g_signal_connect(g_app_ui.btn_stop, "clicked", G_CALLBACK(on_stop_scan_clicked), NULL);

    gtk_box_pack_start(GTK_BOX(action_box), g_app_ui.btn_start, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(action_box), g_app_ui.btn_stop, FALSE, FALSE, 0);
    gtk_grid_attach(GTK_GRID(grid_cfg), action_box, 0, 2, 3, 1);

    /* 2. Progress Tracker */
    g_app_ui.progress_bar = gtk_progress_bar_new();
    gtk_progress_bar_set_show_text(GTK_PROGRESS_BAR(g_app_ui.progress_bar), TRUE);
    gtk_progress_bar_set_text(GTK_PROGRESS_BAR(g_app_ui.progress_bar), "Pronto per la scansione.");
    gtk_box_pack_start(GTK_BOX(main_vbox), g_app_ui.progress_bar, FALSE, FALSE, 0);

    /* 3. Toolbar Smart Select & Stats */
    GtkWidget *toolbar_box = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 10);
    g_app_ui.lbl_stats = gtk_label_new("Seleziona una cartella e premi Avvia Scansione.");
    gtk_label_set_xalign(GTK_LABEL(g_app_ui.lbl_stats), 0.0);

    GtkWidget *btn_smart_name = gtk_button_new_with_label("🎯 SELEZIONA SOLO STESSO NOME FILE");
    GtkWidget *btn_batch_link = gtk_button_new_with_label("🔗 Link a Selezionati");
    GtkWidget *btn_batch_del = gtk_button_new_with_label("🗑️ Elimina Selezionati");

    g_signal_connect(btn_smart_name, "clicked", G_CALLBACK(on_select_same_filename_clicked), NULL);
    g_signal_connect(btn_batch_link, "clicked", G_CALLBACK(on_batch_link_selected_clicked), NULL);
    g_signal_connect(btn_batch_del, "clicked", G_CALLBACK(on_batch_delete_selected_clicked), NULL);

    gtk_box_pack_start(GTK_BOX(toolbar_box), g_app_ui.lbl_stats, TRUE, TRUE, 0);
    gtk_box_pack_start(GTK_BOX(toolbar_box), btn_smart_name, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(toolbar_box), btn_batch_link, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(toolbar_box), btn_batch_del, FALSE, FALSE, 0);

    gtk_box_pack_start(GTK_BOX(main_vbox), toolbar_box, FALSE, FALSE, 0);

    /* 4. Scrollable Report Container Grid */
    g_app_ui.scroll_report = gtk_scrolled_window_new(NULL, NULL);
    gtk_scrolled_window_set_policy(GTK_SCROLLED_WINDOW(g_app_ui.scroll_report), GTK_POLICY_AUTOMATIC, GTK_POLICY_AUTOMATIC);

    g_app_ui.report_container = gtk_box_new(GTK_ORIENTATION_VERTICAL, 8);
    gtk_container_add(GTK_CONTAINER(g_app_ui.scroll_report), g_app_ui.report_container);
    gtk_box_pack_start(GTK_BOX(main_vbox), g_app_ui.scroll_report, TRUE, TRUE, 0);

    /* 5. Status Bar */
    g_app_ui.statusbar = gtk_statusbar_new();
    char status_text[512] = "Janus C v0.1.0 — Pronto.";
    if (g_app_ui.enable_log) {
        strcat(status_text, " [📄 LOG ATTIVO: janus_debug.log]");
    }
    gtk_statusbar_push(GTK_STATUSBAR(g_app_ui.statusbar), 0, status_text);
    gtk_box_pack_start(GTK_BOX(main_vbox), g_app_ui.statusbar, FALSE, FALSE, 0);

    gtk_widget_show_all(g_app_ui.window);
    gtk_main();

    return 0;
}
