#include <gtk/gtk.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

static GtkWidget *win, *text_view, *status_lbl;
static GtkTextBuffer *buf;
static char cur_file[512] = "";

static void update_title(void) {
    char title[600];
    const char *name = cur_file[0] ? (strrchr(cur_file, '/') ? strrchr(cur_file, '/') + 1 : cur_file) : "Untitled";
    snprintf(title, sizeof(title), "%s - Notes", name);
    gtk_window_set_title(GTK_WINDOW(win), title);
}

static void update_cursor_pos(GtkTextBuffer *b, GtkTextIter *loc, GtkTextMark *mark, gpointer d) {
    GtkTextIter iter;
    gtk_text_buffer_get_iter_at_mark(buf, &iter, gtk_text_buffer_get_insert(buf));
    int ln = gtk_text_iter_get_line(&iter) + 1;
    int col = gtk_text_iter_get_line_offset(&iter) + 1;
    char st[128];
    snprintf(st, sizeof(st), "  Ln %d, Col %d   |   UTF-8", ln, col);
    gtk_label_set_text(GTK_LABEL(status_lbl), st);
}

static void load_file(const char *path) {
    gchar *contents = NULL;
    gsize len = 0;
    if (g_file_get_contents(path, &contents, &len, NULL)) {
        gtk_text_buffer_set_text(buf, contents, len);
        g_free(contents);
        strncpy(cur_file, path, sizeof(cur_file) - 1);
        update_title();
    }
}

static void save_to_path(const char *path) {
    GtkTextIter s, e;
    gtk_text_buffer_get_bounds(buf, &s, &e);
    gchar *txt = gtk_text_buffer_get_text(buf, &s, &e, FALSE);
    if (g_file_set_contents(path, txt, -1, NULL)) {
        strncpy(cur_file, path, sizeof(cur_file) - 1);
        update_title();
    }
    g_free(txt);
}

static void on_new(GtkWidget *w, gpointer d) {
    gtk_text_buffer_set_text(buf, "", 0);
    cur_file[0] = '\0';
    update_title();
}

static void on_open(GtkWidget *w, gpointer d) {
    GtkWidget *dlg = gtk_file_chooser_dialog_new("Open", GTK_WINDOW(win),
        GTK_FILE_CHOOSER_ACTION_OPEN, "_Cancel", GTK_RESPONSE_CANCEL, "_Open", GTK_RESPONSE_ACCEPT, NULL);
    if (gtk_dialog_run(GTK_DIALOG(dlg)) == GTK_RESPONSE_ACCEPT) {
        char *fn = gtk_file_chooser_get_filename(GTK_FILE_CHOOSER(dlg));
        load_file(fn);
        g_free(fn);
    }
    gtk_widget_destroy(dlg);
}

static void on_save_as(GtkWidget *w, gpointer d) {
    GtkWidget *dlg = gtk_file_chooser_dialog_new("Save As", GTK_WINDOW(win),
        GTK_FILE_CHOOSER_ACTION_SAVE, "_Cancel", GTK_RESPONSE_CANCEL, "_Save", GTK_RESPONSE_ACCEPT, NULL);
    gtk_file_chooser_set_do_overwrite_confirmation(GTK_FILE_CHOOSER(dlg), TRUE);
    if (gtk_dialog_run(GTK_DIALOG(dlg)) == GTK_RESPONSE_ACCEPT) {
        char *fn = gtk_file_chooser_get_filename(GTK_FILE_CHOOSER(dlg));
        save_to_path(fn);
        g_free(fn);
    }
    gtk_widget_destroy(dlg);
}

static void on_save(GtkWidget *w, gpointer d) {
    if (cur_file[0]) save_to_path(cur_file);
    else on_save_as(w, d);
}

static void on_timedate(GtkWidget *w, gpointer d) {
    time_t now = time(NULL);
    char tbuf[64];
    strftime(tbuf, sizeof(tbuf), "%H:%M %d-%m-%Y", localtime(&now));
    gtk_text_buffer_insert_at_cursor(buf, tbuf, -1);
}

static void on_wrap(GtkCheckMenuItem *item, gpointer d) {
    gtk_text_view_set_wrap_mode(GTK_TEXT_VIEW(text_view),
        gtk_check_menu_item_get_active(item) ? GTK_WRAP_WORD : GTK_WRAP_NONE);
}

static gboolean on_key(GtkWidget *w, GdkEventKey *ev, gpointer d) {
    if ((ev->state & GDK_CONTROL_MASK) && ev->keyval == GDK_KEY_s) { on_save(NULL, NULL); return TRUE; }
    if ((ev->state & GDK_CONTROL_MASK) && ev->keyval == GDK_KEY_o) { on_open(NULL, NULL); return TRUE; }
    if ((ev->state & GDK_CONTROL_MASK) && ev->keyval == GDK_KEY_n) { on_new(NULL, NULL); return TRUE; }
    if (ev->keyval == GDK_KEY_F5) { on_timedate(NULL, NULL); return TRUE; }
    return FALSE;
}

int main(int argc, char **argv) {
    gtk_init(&argc, &argv);
    GtkCssProvider *css = gtk_css_provider_new();
    gtk_css_provider_load_from_data(css,
        "textview text{background:#181b20;color:#f3f4f6;font-family:Monospace;font-size:13px}"
        ".np-bar{background:#121418;color:#9ca3af;padding:4px 8px;font-size:12px}", -1, NULL);
    gtk_style_context_add_provider_for_screen(gdk_screen_get_default(), GTK_STYLE_PROVIDER(css), 800);

    win = gtk_window_new(GTK_WINDOW_TOPLEVEL);
    gtk_window_set_default_size(GTK_WINDOW(win), 720, 480);
    g_signal_connect(win, "destroy", G_CALLBACK(gtk_main_quit), NULL);
    g_signal_connect(win, "key-press-event", G_CALLBACK(on_key), NULL);

    GtkWidget *vb = gtk_box_new(GTK_ORIENTATION_VERTICAL, 0);
    gtk_container_add(GTK_CONTAINER(win), vb);

    GtkWidget *mb = gtk_menu_bar_new();
    GtkWidget *m_file = gtk_menu_item_new_with_label("File"), *sm_file = gtk_menu_new();
    gtk_menu_item_set_submenu(GTK_MENU_ITEM(m_file), sm_file);
    GtkWidget *mi_new = gtk_menu_item_new_with_label("New (Ctrl+N)");
    GtkWidget *mi_opn = gtk_menu_item_new_with_label("Open... (Ctrl+O)");
    GtkWidget *mi_sav = gtk_menu_item_new_with_label("Save (Ctrl+S)");
    GtkWidget *mi_sas = gtk_menu_item_new_with_label("Save As...");
    GtkWidget *mi_ext = gtk_menu_item_new_with_label("Exit");
    g_signal_connect(mi_new, "activate", G_CALLBACK(on_new), NULL);
    g_signal_connect(mi_opn, "activate", G_CALLBACK(on_open), NULL);
    g_signal_connect(mi_sav, "activate", G_CALLBACK(on_save), NULL);
    g_signal_connect(mi_sas, "activate", G_CALLBACK(on_save_as), NULL);
    g_signal_connect(mi_ext, "activate", G_CALLBACK(gtk_main_quit), NULL);
    gtk_menu_shell_append(GTK_MENU_SHELL(sm_file), mi_new);
    gtk_menu_shell_append(GTK_MENU_SHELL(sm_file), mi_opn);
    gtk_menu_shell_append(GTK_MENU_SHELL(sm_file), mi_sav);
    gtk_menu_shell_append(GTK_MENU_SHELL(sm_file), mi_sas);
    gtk_menu_shell_append(GTK_MENU_SHELL(sm_file), mi_ext);

    GtkWidget *m_edit = gtk_menu_item_new_with_label("Edit"), *sm_edit = gtk_menu_new();
    gtk_menu_item_set_submenu(GTK_MENU_ITEM(m_edit), sm_edit);
    GtkWidget *mi_td = gtk_menu_item_new_with_label("Time/Date (F5)");
    g_signal_connect(mi_td, "activate", G_CALLBACK(on_timedate), NULL);
    gtk_menu_shell_append(GTK_MENU_SHELL(sm_edit), mi_td);

    GtkWidget *m_fmt = gtk_menu_item_new_with_label("Format"), *sm_fmt = gtk_menu_new();
    gtk_menu_item_set_submenu(GTK_MENU_ITEM(m_fmt), sm_fmt);
    GtkWidget *mi_wr = gtk_check_menu_item_new_with_label("Word Wrap");
    gtk_check_menu_item_set_active(GTK_CHECK_MENU_ITEM(mi_wr), TRUE);
    g_signal_connect(mi_wr, "toggled", G_CALLBACK(on_wrap), NULL);
    gtk_menu_shell_append(GTK_MENU_SHELL(sm_fmt), mi_wr);

    gtk_menu_shell_append(GTK_MENU_SHELL(mb), m_file);
    gtk_menu_shell_append(GTK_MENU_SHELL(mb), m_edit);
    gtk_menu_shell_append(GTK_MENU_SHELL(mb), m_fmt);
    gtk_box_pack_start(GTK_BOX(vb), mb, FALSE, FALSE, 0);

    GtkWidget *sc = gtk_scrolled_window_new(NULL, NULL);
    text_view = gtk_text_view_new();
    gtk_text_view_set_wrap_mode(GTK_TEXT_VIEW(text_view), GTK_WRAP_WORD);
    gtk_text_view_set_left_margin(GTK_TEXT_VIEW(text_view), 10);
    gtk_text_view_set_top_margin(GTK_TEXT_VIEW(text_view), 8);
    buf = gtk_text_view_get_buffer(GTK_TEXT_VIEW(text_view));
    g_signal_connect(buf, "mark-set", G_CALLBACK(update_cursor_pos), NULL);
    gtk_container_add(GTK_CONTAINER(sc), text_view);
    gtk_box_pack_start(GTK_BOX(vb), sc, TRUE, TRUE, 0);

    status_lbl = gtk_label_new("  Ln 1, Col 1   |   UTF-8");
    gtk_widget_set_halign(status_lbl, GTK_ALIGN_START);
    gtk_style_context_add_class(gtk_widget_get_style_context(status_lbl), "np-bar");
    gtk_box_pack_start(GTK_BOX(vb), status_lbl, FALSE, FALSE, 0);

    update_title();
    if (argc > 1) load_file(argv[1]);
    gtk_widget_show_all(win);
    gtk_main();
    return 0;
}
