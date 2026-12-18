#include <gtk/gtk.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static GtkWidget *list_box, *status_lbl;

static void load_bt(GtkWidget *w, gpointer d) {
    GList *kids = gtk_container_get_children(GTK_CONTAINER(list_box));
    for (GList *l = kids; l; l = l->next) gtk_widget_destroy(GTK_WIDGET(l->data));
    g_list_free(kids);

    system("bluetoothctl power on >/dev/null 2>&1; timeout 3 bluetoothctl scan on >/dev/null 2>&1 &");
    FILE *fp = popen("bluetoothctl devices 2>/dev/null", "r");
    int count = 0;
    if (fp) {
        char line[256];
        while (fgets(line, sizeof(line), fp)) {
            line[strcspn(line, "\r\n")] = '\0';
            if (strncmp(line, "Device ", 7) != 0) continue;
            char mac[32] = "", name[180] = "";
            if (sscanf(line + 7, "%31s %179[^\n]", mac, name) >= 1) {
                char row_txt[256];
                snprintf(row_txt, sizeof(row_txt), "  %s  [%s]", name[0] ? name : "Unknown Device", mac);
                GtkWidget *row = gtk_list_box_row_new();
                GtkWidget *lbl = gtk_label_new(row_txt);
                gtk_widget_set_halign(lbl, GTK_ALIGN_START);
                gtk_container_add(GTK_CONTAINER(row), lbl);
                g_object_set_data_full(G_OBJECT(row), "mac", g_strdup(mac), g_free);
                gtk_container_add(GTK_CONTAINER(list_box), row);
                count++;
            }
        }
        pclose(fp);
    }
    if (count == 0) {
        GtkWidget *row = gtk_list_box_row_new();
        GtkWidget *lbl = gtk_label_new("  No Bluetooth devices found (click Scan to search)");
        gtk_widget_set_halign(lbl, GTK_ALIGN_START);
        gtk_container_add(GTK_CONTAINER(row), lbl);
        gtk_container_add(GTK_CONTAINER(list_box), row);
    }
    gtk_widget_show_all(list_box);
}

static void on_pair(GtkWidget *w, gpointer d) {
    GtkListBoxRow *row = gtk_list_box_get_selected_row(GTK_LIST_BOX(list_box));
    if (!row) { gtk_label_set_text(GTK_LABEL(status_lbl), "Select a Bluetooth device first."); return; }
    const char *mac = g_object_get_data(G_OBJECT(row), "mac");
    if (!mac) return;
    char cmd[256];
    snprintf(cmd, sizeof(cmd), "bluetoothctl pair %s >/dev/null 2>&1; bluetoothctl trust %s >/dev/null 2>&1; bluetoothctl connect %s >/dev/null 2>&1", mac, mac, mac);
    int rc = system(cmd);
    gtk_label_set_text(GTK_LABEL(status_lbl), rc == 0 ? "Paired & Connected!" : "Could not connect to device.");
}

int main(int argc, char **argv) {
    gtk_init(&argc, &argv);
    GtkCssProvider *css = gtk_css_provider_new();
    gtk_css_provider_load_from_data(css,
        ".bt-win{background:#181b20;color:#f3f4f6}"
        ".bt-h1{font-size:18px;font-weight:700;color:#ffffff}"
        ".bt-list{background:#121418;border-radius:10px;border:1px solid rgba(255,255,255,0.1)}"
        ".bt-list row{padding:10px;color:#e5e7eb}"
        ".bt-list row:selected{background:#2563eb;color:#ffffff}", -1, NULL);
    gtk_style_context_add_provider_for_screen(gdk_screen_get_default(), GTK_STYLE_PROVIDER(css), 800);

    GtkWidget *win = gtk_window_new(GTK_WINDOW_TOPLEVEL);
    gtk_window_set_title(GTK_WINDOW(win), "Bluetooth");
    gtk_window_set_default_size(GTK_WINDOW(win), 360, 400);
    gtk_window_set_position(GTK_WINDOW(win), GTK_WIN_POS_CENTER);
    gtk_style_context_add_class(gtk_widget_get_style_context(win), "bt-win");
    g_signal_connect(win, "destroy", G_CALLBACK(gtk_main_quit), NULL);

    GtkWidget *vb = gtk_box_new(GTK_ORIENTATION_VERTICAL, 10);
    gtk_container_set_border_width(GTK_CONTAINER(vb), 16);
    gtk_container_add(GTK_CONTAINER(win), vb);

    GtkWidget *top = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 8);
    GtkWidget *title = gtk_label_new("Bluetooth");
    gtk_style_context_add_class(gtk_widget_get_style_context(title), "bt-h1");
    GtkWidget *scan = gtk_button_new_with_label("Scan");
    g_signal_connect(scan, "clicked", G_CALLBACK(load_bt), NULL);
    gtk_box_pack_start(GTK_BOX(top), title, TRUE, TRUE, 0);
    gtk_widget_set_halign(title, GTK_ALIGN_START);
    gtk_box_pack_start(GTK_BOX(top), scan, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(vb), top, FALSE, FALSE, 0);

    GtkWidget *sc = gtk_scrolled_window_new(NULL, NULL);
    list_box = gtk_list_box_new();
    gtk_style_context_add_class(gtk_widget_get_style_context(list_box), "bt-list");
    gtk_container_add(GTK_CONTAINER(sc), list_box);
    gtk_box_pack_start(GTK_BOX(vb), sc, TRUE, TRUE, 0);

    GtkWidget *cbtn = gtk_button_new_with_label("Pair & Connect");
    g_signal_connect(cbtn, "clicked", G_CALLBACK(on_pair), NULL);
    gtk_box_pack_start(GTK_BOX(vb), cbtn, FALSE, FALSE, 0);

    status_lbl = gtk_label_new("");
    gtk_box_pack_start(GTK_BOX(vb), status_lbl, FALSE, FALSE, 0);

    load_bt(NULL, NULL);
    gtk_widget_show_all(win);
    gtk_main();
    return 0;
}
