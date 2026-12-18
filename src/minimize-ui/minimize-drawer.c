#include <dirent.h>
#include <gtk/gtk.h>
#include <math.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
static GtkWidget *flowbox, *search_entry;
static gboolean on_draw_bg(GtkWidget *w, cairo_t *cr, gpointer d) {
    int width = gtk_widget_get_allocated_width(w), height = gtk_widget_get_allocated_height(w);
    double r = 20.0;
    cairo_set_operator(cr, CAIRO_OPERATOR_SOURCE); cairo_set_source_rgba(cr, 0, 0, 0, 0); cairo_paint(cr);
    cairo_set_operator(cr, CAIRO_OPERATOR_OVER);
    cairo_new_sub_path(cr);
    cairo_arc(cr, width - r, r, r, -M_PI/2, 0); cairo_arc(cr, width - r, height - r, r, 0, M_PI/2);
    cairo_arc(cr, r, height - r, r, M_PI/2, M_PI); cairo_arc(cr, r, r, r, M_PI, 3*M_PI/2);
    cairo_close_path(cr);
    cairo_set_source_rgba(cr, 0.10, 0.11, 0.13, 0.88); cairo_fill_preserve(cr);
    cairo_set_source_rgba(cr, 1.0, 1.0, 1.0, 0.14); cairo_set_line_width(cr, 1.2); cairo_stroke(cr);
    return FALSE;
}
static gboolean filter_fn(GtkFlowBoxChild *c, gpointer d) {
    const char *q = gtk_entry_get_text(GTK_ENTRY(search_entry)); if (!q || !*q) return TRUE;
    const char *n = g_object_get_data(G_OBJECT(c), "app-name"); if (!n) return FALSE;
    char *lq = g_ascii_strdown(q, -1), *ln = g_ascii_strdown(n, -1);
    gboolean m = (strstr(ln, lq) != NULL); g_free(lq); g_free(ln); return m;
}
static void on_search(GtkSearchEntry *e, gpointer d) { gtk_flow_box_invalidate_filter(GTK_FLOW_BOX(flowbox)); }
static void on_act(GtkFlowBox *b, GtkFlowBoxChild *c, gpointer d) {
    const char *ex = g_object_get_data(G_OBJECT(c), "app-exec");
    if (ex && *ex) { g_spawn_command_line_async(ex, NULL); unlink("/tmp/minimize-drawer.pid"); gtk_main_quit(); }
}
static gboolean on_key(GtkWidget *w, GdkEventKey *ev, gpointer d) {
    if (ev->keyval == GDK_KEY_Escape) { unlink("/tmp/minimize-drawer.pid"); gtk_main_quit(); return TRUE; }
    return FALSE;
}
static void scan_dir(const char *dp) {
    DIR *d = opendir(dp); if (!d) return;
    struct dirent *ent; GtkIconTheme *th = gtk_icon_theme_get_default();
    while ((ent = readdir(d)) != NULL) {
        if (!g_str_has_suffix(ent->d_name, ".desktop")) continue;
        char full[512]; snprintf(full, sizeof(full), "%s/%s", dp, ent->d_name);
        GKeyFile *kf = g_key_file_new();
        if (!g_key_file_load_from_file(kf, full, G_KEY_FILE_NONE, NULL)) { g_key_file_free(kf); continue; }
        if (g_key_file_get_boolean(kf, "Desktop Entry", "NoDisplay", NULL)) { g_key_file_free(kf); continue; }
        char *name = g_key_file_get_string(kf, "Desktop Entry", "Name", NULL);
        char *exec = g_key_file_get_string(kf, "Desktop Entry", "Exec", NULL);
        char *icon = g_key_file_get_string(kf, "Desktop Entry", "Icon", NULL);
        if (name && exec) {
            char *p = strstr(exec, " %"); if (p) *p = '\0';
            GtkWidget *vb = gtk_box_new(GTK_ORIENTATION_VERTICAL, 6); gtk_widget_set_size_request(vb, 118, 96);
            GdkPixbuf *pb = NULL;
            if (icon && icon[0] == '/') pb = gdk_pixbuf_new_from_file_at_scale(icon, 48, 48, TRUE, NULL);
            else if (icon) pb = gtk_icon_theme_load_icon(th, icon, 48, GTK_ICON_LOOKUP_FORCE_SIZE, NULL);
            if (!pb) pb = gtk_icon_theme_load_icon(th, "application-x-executable", 48, GTK_ICON_LOOKUP_FORCE_SIZE, NULL);
            GtkWidget *img = pb ? gtk_image_new_from_pixbuf(pb) : gtk_image_new_from_icon_name("application-x-executable", GTK_ICON_SIZE_DIALOG);
            GtkWidget *lbl = gtk_label_new(name); gtk_label_set_ellipsize(GTK_LABEL(lbl), PANGO_ELLIPSIZE_END); gtk_label_set_max_width_chars(GTK_LABEL(lbl), 14);
            gtk_style_context_add_class(gtk_widget_get_style_context(lbl), "drawer-lbl");
            gtk_box_pack_start(GTK_BOX(vb), img, FALSE, FALSE, 4); gtk_box_pack_start(GTK_BOX(vb), lbl, FALSE, FALSE, 0);
            GtkWidget *ch = gtk_flow_box_child_new(); gtk_container_add(GTK_CONTAINER(ch), vb);
            g_object_set_data_full(G_OBJECT(ch), "app-name", g_strdup(name), g_free);
            g_object_set_data_full(G_OBJECT(ch), "app-exec", g_strdup(exec), g_free);
            gtk_container_add(GTK_CONTAINER(flowbox), ch);
        }
        g_free(name); g_free(exec); g_free(icon); g_key_file_free(kf);
    }
    closedir(d);
}
int main(int argc, char **argv) {
    FILE *pf = fopen("/tmp/minimize-drawer.pid", "r");
    if (pf) {
        int old = 0;
        if (fscanf(pf, "%d", &old) == 1 && old > 0 && kill(old, 0) == 0) { kill(old, SIGTERM); fclose(pf); unlink("/tmp/minimize-drawer.pid"); return 0; }
        fclose(pf);
    }
    pf = fopen("/tmp/minimize-drawer.pid", "w"); if (pf) { fprintf(pf, "%d\n", getpid()); fclose(pf); }
    gtk_init(&argc, &argv);
    GtkCssProvider *css = gtk_css_provider_new();
    gtk_css_provider_load_from_data(css,
        ".drawer-search{background:rgba(255,255,255,0.09);color:#f3f4f6;border:1px solid rgba(255,255,255,0.16);border-radius:10px;padding:8px 14px;font-size:14px}"
        ".drawer-lbl{color:#e5e7eb;font-size:12px}flowboxchild{border-radius:12px;padding:6px}flowboxchild:hover,flowboxchild:selected{background:rgba(255,255,255,0.12)}", -1, NULL);
    gtk_style_context_add_provider_for_screen(gdk_screen_get_default(), GTK_STYLE_PROVIDER(css), 800);
    GtkWidget *win = gtk_window_new(GTK_WINDOW_TOPLEVEL);
    gtk_window_set_decorated(GTK_WINDOW(win), FALSE); gtk_window_set_skip_taskbar_hint(GTK_WINDOW(win), TRUE); gtk_window_set_skip_pager_hint(GTK_WINDOW(win), TRUE);
    gtk_window_set_keep_above(GTK_WINDOW(win), TRUE); gtk_window_set_default_size(GTK_WINDOW(win), 740, 480); gtk_window_set_position(GTK_WINDOW(win), GTK_WIN_POS_CENTER);
    gtk_widget_set_app_paintable(win, TRUE);
    GdkVisual *vis = gdk_screen_get_rgba_visual(gtk_widget_get_screen(win)); if (vis) gtk_widget_set_visual(win, vis);
    g_signal_connect(win, "draw", G_CALLBACK(on_draw_bg), NULL); g_signal_connect(win, "key-press-event", G_CALLBACK(on_key), NULL);
    g_signal_connect(win, "focus-out-event", G_CALLBACK(gtk_main_quit), NULL);
    GtkWidget *mb = gtk_box_new(GTK_ORIENTATION_VERTICAL, 14); gtk_container_set_border_width(GTK_CONTAINER(mb), 22); gtk_container_add(GTK_CONTAINER(win), mb);
    search_entry = gtk_search_entry_new(); gtk_entry_set_placeholder_text(GTK_ENTRY(search_entry), "Type to search apps...");
    gtk_style_context_add_class(gtk_widget_get_style_context(search_entry), "drawer-search"); gtk_box_pack_start(GTK_BOX(mb), search_entry, FALSE, FALSE, 0);
    GtkWidget *sc = gtk_scrolled_window_new(NULL, NULL); gtk_scrolled_window_set_policy(GTK_SCROLLED_WINDOW(sc), GTK_POLICY_NEVER, GTK_POLICY_AUTOMATIC);
    flowbox = gtk_flow_box_new(); gtk_flow_box_set_max_children_per_line(GTK_FLOW_BOX(flowbox), 5); gtk_flow_box_set_filter_func(GTK_FLOW_BOX(flowbox), filter_fn, NULL, NULL);
    gtk_container_add(GTK_CONTAINER(sc), flowbox); gtk_box_pack_start(GTK_BOX(mb), sc, TRUE, TRUE, 0);
    scan_dir("/usr/share/applications"); scan_dir("/home/minimize/.local/share/applications");
    g_signal_connect(search_entry, "search-changed", G_CALLBACK(on_search), NULL); g_signal_connect(flowbox, "child-activated", G_CALLBACK(on_act), NULL);
    gtk_widget_show_all(win); gtk_widget_grab_focus(search_entry); gtk_main(); return 0;
}
