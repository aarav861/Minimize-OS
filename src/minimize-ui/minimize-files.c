#include <dirent.h>
#include <gtk/gtk.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

static GtkWidget *win, *flow, *path_entry, *status_lbl;
static char cur_dir[512] = "/home/minimize";
static char clip_path[600] = "";
static int clip_cut = 0;

static void load_dir(const char *dir);

static const char *get_selected_path(void) {
    GList *sel = gtk_flow_box_get_selected_children(GTK_FLOW_BOX(flow));
    if (!sel) return NULL;
    const char *p = g_object_get_data(G_OBJECT(sel->data), "full-path");
    g_list_free(sel);
    return p;
}

static void on_item_act(GtkFlowBox *b, GtkFlowBoxChild *c, gpointer d) {
    const char *target = g_object_get_data(G_OBJECT(c), "full-path");
    int is_dir = GPOINTER_TO_INT(g_object_get_data(G_OBJECT(c), "is-dir"));
    if (!target) return;
    if (is_dir) load_dir(target);
    else {
        char cmd[650];
        snprintf(cmd, sizeof(cmd), "xdg-open '%s' >/dev/null 2>&1 &", target);
        system(cmd);
    }
}

static void on_path_act(GtkEntry *e, gpointer d) { load_dir(gtk_entry_get_text(e)); }

static void on_copy(GtkWidget *w, gpointer d) {
    const char *p = get_selected_path();
    if (!p) { gtk_label_set_text(GTK_LABEL(status_lbl), "Select an item to copy."); return; }
    strncpy(clip_path, p, sizeof(clip_path) - 1);
    clip_cut = 0;
    gtk_label_set_text(GTK_LABEL(status_lbl), "Copied to clipboard.");
}

static void on_cut(GtkWidget *w, gpointer d) {
    const char *p = get_selected_path();
    if (!p) { gtk_label_set_text(GTK_LABEL(status_lbl), "Select an item to cut."); return; }
    strncpy(clip_path, p, sizeof(clip_path) - 1);
    clip_cut = 1;
    gtk_label_set_text(GTK_LABEL(status_lbl), "Cut to clipboard.");
}

static void on_paste(GtkWidget *w, gpointer d) {
    if (!clip_path[0]) { gtk_label_set_text(GTK_LABEL(status_lbl), "Clipboard is empty."); return; }
    char cmd[1400];
    if (clip_cut)
        snprintf(cmd, sizeof(cmd), "mv -f '%s' '%s/' >/dev/null 2>&1", clip_path, cur_dir);
    else
        snprintf(cmd, sizeof(cmd), "cp -rf '%s' '%s/' >/dev/null 2>&1", clip_path, cur_dir);
    int rc = system(cmd);
    if (rc == 0 && clip_cut) clip_path[0] = '\0';
    load_dir(cur_dir);
    gtk_label_set_text(GTK_LABEL(status_lbl), rc == 0 ? "Pasted successfully." : "Paste failed.");
}

static void on_delete(GtkWidget *w, gpointer d) {
    const char *p = get_selected_path();
    if (!p) { gtk_label_set_text(GTK_LABEL(status_lbl), "Select an item to delete."); return; }
    system("mkdir -p /home/minimize/.local/share/Trash/files");
    char cmd[800];
    if (strstr(cur_dir, "/.local/share/Trash/files")) {
        snprintf(cmd, sizeof(cmd), "rm -rf '%s' >/dev/null 2>&1", p);
        gtk_label_set_text(GTK_LABEL(status_lbl), "Permanently deleted.");
    } else {
        snprintf(cmd, sizeof(cmd), "mv -f '%s' /home/minimize/.local/share/Trash/files/ >/dev/null 2>&1", p);
        gtk_label_set_text(GTK_LABEL(status_lbl), "Moved to Trash.");
    }
    system(cmd);
    load_dir(cur_dir);
}

static void on_props(GtkWidget *w, gpointer d) {
    const char *p = get_selected_path();
    if (!p) { gtk_label_set_text(GTK_LABEL(status_lbl), "Select an item for Properties."); return; }
    struct stat st;
    if (stat(p, &st) != 0) return;
    char info[512];
    snprintf(info, sizeof(info), "Path: %s\nType: %s\nSize: %lld bytes\nPermissions: %o",
             p, S_ISDIR(st.st_mode) ? "Folder" : "File", (long long)st.st_size, st.st_mode & 0777);
    GtkWidget *dlg = gtk_message_dialog_new(GTK_WINDOW(win), GTK_DIALOG_MODAL, GTK_MESSAGE_INFO, GTK_BUTTONS_OK, "%s", info);
    gtk_window_set_title(GTK_WINDOW(dlg), "Properties");
    gtk_dialog_run(GTK_DIALOG(dlg));
    gtk_widget_destroy(dlg);
}

static void on_rename(GtkWidget *w, gpointer d) {
    const char *p = get_selected_path();
    if (!p) { gtk_label_set_text(GTK_LABEL(status_lbl), "Select an item to rename."); return; }
    const char *base_name = strrchr(p, '/');
    base_name = base_name ? base_name + 1 : p;

    GtkWidget *dlg = gtk_dialog_new_with_buttons("Rename", GTK_WINDOW(win), GTK_DIALOG_MODAL,
        "_Cancel", GTK_RESPONSE_CANCEL, "_Save", GTK_RESPONSE_ACCEPT, NULL);
    GtkWidget *ent = gtk_entry_new();
    gtk_entry_set_text(GTK_ENTRY(ent), base_name);
    gtk_box_pack_start(GTK_BOX(gtk_dialog_get_content_area(GTK_DIALOG(dlg))), ent, FALSE, FALSE, 10);
    gtk_widget_show_all(dlg);
    if (gtk_dialog_run(GTK_DIALOG(dlg)) == GTK_RESPONSE_ACCEPT) {
        const char *nn = gtk_entry_get_text(GTK_ENTRY(ent));
        if (nn && *nn) {
            char dst[650];
            snprintf(dst, sizeof(dst), "%s/%s", cur_dir, nn);
            rename(p, dst);
            load_dir(cur_dir);
            gtk_label_set_text(GTK_LABEL(status_lbl), "Renamed.");
        }
    }
    gtk_widget_destroy(dlg);
}

static void on_new_file(GtkWidget *w, gpointer d) {
    GtkWidget *dlg = gtk_dialog_new_with_buttons("Save New File", GTK_WINDOW(win), GTK_DIALOG_MODAL,
        "_Cancel", GTK_RESPONSE_CANCEL, "_Save", GTK_RESPONSE_ACCEPT, NULL);
    GtkWidget *ca = gtk_dialog_get_content_area(GTK_DIALOG(dlg));
    GtkWidget *fn_ent = gtk_entry_new();
    gtk_entry_set_placeholder_text(GTK_ENTRY(fn_ent), "Filename (e.g. notes.txt)");
    GtkWidget *txt = gtk_text_view_new();
    gtk_widget_set_size_request(txt, 360, 160);
    gtk_box_pack_start(GTK_BOX(ca), fn_ent, FALSE, FALSE, 6);
    gtk_box_pack_start(GTK_BOX(ca), txt, TRUE, TRUE, 6);
    gtk_widget_show_all(dlg);

    if (gtk_dialog_run(GTK_DIALOG(dlg)) == GTK_RESPONSE_ACCEPT) {
        const char *fn = gtk_entry_get_text(GTK_ENTRY(fn_ent));
        if (fn && *fn) {
            char full[650];
            snprintf(full, sizeof(full), "%s/%s", cur_dir, fn);
            GtkTextBuffer *buf = gtk_text_view_get_buffer(GTK_TEXT_VIEW(txt));
            GtkTextIter s, e;
            gtk_text_buffer_get_bounds(buf, &s, &e);
            char *content = gtk_text_buffer_get_text(buf, &s, &e, FALSE);
            FILE *fp = fopen(full, "w");
            if (fp) { fputs(content, fp); fclose(fp); }
            g_free(content);
            load_dir(cur_dir);
            gtk_label_set_text(GTK_LABEL(status_lbl), "File saved.");
        }
    }
    gtk_widget_destroy(dlg);
}

static void on_new_folder(GtkWidget *w, gpointer d) {
    char nf[600];
    snprintf(nf, sizeof(nf), "%s/New Folder", cur_dir);
    mkdir(nf, 0755);
    load_dir(cur_dir);
}

static void on_up(GtkWidget *w, gpointer d) {
    char tmp[512];
    strncpy(tmp, cur_dir, sizeof(tmp) - 1);
    char *sl = strrchr(tmp, '/');
    if (sl && sl != tmp) *sl = '\0'; else strcpy(tmp, "/");
    load_dir(tmp);
}

static void load_dir(const char *dir) {
    strncpy(cur_dir, dir, sizeof(cur_dir) - 1);
    gtk_entry_set_text(GTK_ENTRY(path_entry), cur_dir);
    GList *kids = gtk_container_get_children(GTK_CONTAINER(flow));
    for (GList *l = kids; l; l = l->next) gtk_widget_destroy(GTK_WIDGET(l->data));
    g_list_free(kids);

    DIR *d = opendir(cur_dir);
    if (!d) return;
    struct dirent *ent;
    GtkIconTheme *th = gtk_icon_theme_get_default();
    int count = 0;
    while ((ent = readdir(d)) != NULL) {
        if (ent->d_name[0] == '.') continue;
        char full[600];
        snprintf(full, sizeof(full), "%s/%s", cur_dir, ent->d_name);
        struct stat st;
        int is_dir = (stat(full, &st) == 0 && S_ISDIR(st.st_mode));
        GtkWidget *vb = gtk_box_new(GTK_ORIENTATION_VERTICAL, 4);
        gtk_widget_set_size_request(vb, 108, 92);
        GdkPixbuf *pb = gtk_icon_theme_load_icon(th, is_dir ? "folder" : "text-x-generic", 44, GTK_ICON_LOOKUP_FORCE_SIZE, NULL);
        GtkWidget *img = pb ? gtk_image_new_from_pixbuf(pb) : gtk_image_new_from_icon_name(is_dir ? "folder" : "text-x-generic", GTK_ICON_SIZE_DIALOG);
        GtkWidget *lbl = gtk_label_new(ent->d_name);
        gtk_label_set_ellipsize(GTK_LABEL(lbl), PANGO_ELLIPSIZE_END);
        gtk_label_set_max_width_chars(GTK_LABEL(lbl), 13);
        gtk_box_pack_start(GTK_BOX(vb), img, FALSE, FALSE, 2);
        gtk_box_pack_start(GTK_BOX(vb), lbl, FALSE, FALSE, 0);
        GtkWidget *ch = gtk_flow_box_child_new();
        gtk_container_add(GTK_CONTAINER(ch), vb);
        g_object_set_data_full(G_OBJECT(ch), "full-path", g_strdup(full), g_free);
        g_object_set_data(G_OBJECT(ch), "is-dir", GINT_TO_POINTER(is_dir));
        gtk_container_add(GTK_CONTAINER(flow), ch);
        count++;
    }
    closedir(d);
    char st_txt[128];
    snprintf(st_txt, sizeof(st_txt), "%d items", count);
    gtk_label_set_text(GTK_LABEL(status_lbl), st_txt);
    gtk_widget_show_all(flow);
}

static void on_side_sel(GtkListBox *b, GtkListBoxRow *r, gpointer d) {
    if (!r) return;
    const char *p = g_object_get_data(G_OBJECT(r), "nav-path");
    if (p) load_dir(p);
}

int main(int argc, char **argv) {
    gtk_init(&argc, &argv);
    system("mkdir -p /home/minimize/.local/share/Trash/files");
    GtkCssProvider *css = gtk_css_provider_new();
    gtk_css_provider_load_from_data(css,
        ".w7-win{background:#191b20;color:#f3f4f6}"
        ".w7-cmd{background:#20232a;border-bottom:1px solid rgba(255,255,255,0.08);padding:6px 10px}"
        ".w7-side{background:#14161a;border-right:1px solid rgba(255,255,255,0.08);padding-top:8px}"
        ".w7-side row{padding:8px 14px;border-radius:6px;margin:2px 8px;color:#e5e7eb}"
        ".w7-side row:selected{background:rgba(59,130,246,0.32);color:#fff}"
        ".w7-bar{background:#14161a;border-top:1px solid rgba(255,255,255,0.08);padding:4px 12px;color:#9ca3af;font-size:12px}", -1, NULL);
    gtk_style_context_add_provider_for_screen(gdk_screen_get_default(), GTK_STYLE_PROVIDER(css), 800);

    win = gtk_window_new(GTK_WINDOW_TOPLEVEL);
    gtk_window_set_title(GTK_WINDOW(win), "Files");
    gtk_window_set_default_size(GTK_WINDOW(win), 900, 540);
    gtk_style_context_add_class(gtk_widget_get_style_context(win), "w7-win");
    g_signal_connect(win, "destroy", G_CALLBACK(gtk_main_quit), NULL);

    GtkWidget *vb = gtk_box_new(GTK_ORIENTATION_VERTICAL, 0);
    gtk_container_add(GTK_CONTAINER(win), vb);

    GtkWidget *cmd = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 6);
    gtk_style_context_add_class(gtk_widget_get_style_context(cmd), "w7-cmd");
    GtkWidget *b_up = gtk_button_new_with_label("↑ Up");
    GtkWidget *b_nf = gtk_button_new_with_label("+ Folder");
    GtkWidget *b_sv = gtk_button_new_with_label("+ Save File");
    GtkWidget *b_cp = gtk_button_new_with_label("Copy");
    GtkWidget *b_ct = gtk_button_new_with_label("Cut");
    GtkWidget *b_ps = gtk_button_new_with_label("Paste");
    GtkWidget *b_rn = gtk_button_new_with_label("Rename");
    GtkWidget *b_dl = gtk_button_new_with_label("Delete");
    GtkWidget *b_pr = gtk_button_new_with_label("Properties");
    path_entry = gtk_entry_new();

    g_signal_connect(b_up, "clicked", G_CALLBACK(on_up), NULL);
    g_signal_connect(b_nf, "clicked", G_CALLBACK(on_new_folder), NULL);
    g_signal_connect(b_sv, "clicked", G_CALLBACK(on_new_file), NULL);
    g_signal_connect(b_cp, "clicked", G_CALLBACK(on_copy), NULL);
    g_signal_connect(b_ct, "clicked", G_CALLBACK(on_cut), NULL);
    g_signal_connect(b_ps, "clicked", G_CALLBACK(on_paste), NULL);
    g_signal_connect(b_rn, "clicked", G_CALLBACK(on_rename), NULL);
    g_signal_connect(b_dl, "clicked", G_CALLBACK(on_delete), NULL);
    g_signal_connect(b_pr, "clicked", G_CALLBACK(on_props), NULL);
    g_signal_connect(path_entry, "activate", G_CALLBACK(on_path_act), NULL);

    gtk_box_pack_start(GTK_BOX(cmd), b_up, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(cmd), b_nf, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(cmd), b_sv, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(cmd), b_cp, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(cmd), b_ct, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(cmd), b_ps, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(cmd), b_rn, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(cmd), b_dl, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(cmd), b_pr, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(cmd), path_entry, TRUE, TRUE, 4);
    gtk_box_pack_start(GTK_BOX(vb), cmd, FALSE, FALSE, 0);

    GtkWidget *hb = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 0);
    gtk_box_pack_start(GTK_BOX(vb), hb, TRUE, TRUE, 0);

    GtkWidget *lb = gtk_list_box_new();
    gtk_widget_set_size_request(lb, 180, -1);
    gtk_style_context_add_class(gtk_widget_get_style_context(lb), "w7-side");
    const char *places[][2] = {
        {"Home", "/home/minimize"},
        {"Desktop", "/home/minimize/Desktop"},
        {"Documents", "/home/minimize/Documents"},
        {"Downloads", "/home/minimize/Downloads"},
        {"Pictures", "/home/minimize/Pictures"},
        {"Trash", "/home/minimize/.local/share/Trash/files"},
        {"System (/)", "/"}
    };
    for (int i = 0; i < 7; i++) {
        mkdir(places[i][1], 0755);
        GtkWidget *r = gtk_list_box_row_new(), *l = gtk_label_new(places[i][0]);
        gtk_widget_set_halign(l, GTK_ALIGN_START);
        gtk_container_add(GTK_CONTAINER(r), l);
        g_object_set_data(G_OBJECT(r), "nav-path", (gpointer)places[i][1]);
        gtk_container_add(GTK_CONTAINER(lb), r);
    }
    g_signal_connect(lb, "row-selected", G_CALLBACK(on_side_sel), NULL);
    gtk_box_pack_start(GTK_BOX(hb), lb, FALSE, FALSE, 0);

    GtkWidget *sc = gtk_scrolled_window_new(NULL, NULL);
    flow = gtk_flow_box_new();
    gtk_flow_box_set_max_children_per_line(GTK_FLOW_BOX(flow), 6);
    g_signal_connect(flow, "child-activated", G_CALLBACK(on_item_act), NULL);
    gtk_container_add(GTK_CONTAINER(sc), flow);
    gtk_box_pack_start(GTK_BOX(hb), sc, TRUE, TRUE, 0);

    status_lbl = gtk_label_new("Ready");
    gtk_widget_set_halign(status_lbl, GTK_ALIGN_START);
    gtk_style_context_add_class(gtk_widget_get_style_context(status_lbl), "w7-bar");
    gtk_box_pack_start(GTK_BOX(vb), status_lbl, FALSE, FALSE, 0);

    load_dir("/home/minimize");
    gtk_widget_show_all(win);
    gtk_main();
    return 0;
}
