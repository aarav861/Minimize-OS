#include <gtk/gtk.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static GtkWidget *list_box, *pw_entry, *status_lbl;

static int rssi_to_pct(int dbm) {
    if (dbm >= -50) return 100;
    if (dbm <= -100) return 10;
    return 2 * (dbm + 100);
}

static void scan_wifi(GtkWidget *w, gpointer d) {
    gtk_label_set_text(GTK_LABEL(status_lbl), "Scanning...");
    while (gtk_events_pending()) gtk_main_iteration();

    GList *kids = gtk_container_get_children(GTK_CONTAINER(list_box));
    for (GList *l = kids; l; l = l->next) gtk_widget_destroy(GTK_WIDGET(l->data));
    g_list_free(kids);

    FILE *fp = popen("/usr/local/libexec/minimize-admin wifi-scan", "r");
    int count = 0, no_hw = 0;
    if (fp) {
        char line[512];
        while (fgets(line, sizeof(line), fp)) {
            line[strcspn(line, "\r\n")] = '\0';
            if (strcmp(line, "NO_ADAPTER") == 0) { no_hw = 1; break; }
            if (strncmp(line, "bssid", 5) == 0) continue;
            /* wpa_cli scan_results format: bssid \t freq \t signal \t flags \t ssid */
            char *bssid = strtok(line, "\t");
            char *freq  = strtok(NULL, "\t");
            char *sig   = strtok(NULL, "\t");
            char *flags = strtok(NULL, "\t");
            char *ssid  = strtok(NULL, "\t");
            (void)bssid; (void)freq; (void)flags;
            if (!ssid || !*ssid || strncmp(ssid, "\\x00", 4) == 0) continue;

            int pct = sig ? rssi_to_pct(atoi(sig)) : 75;
            char row_txt[300];
            snprintf(row_txt, sizeof(row_txt), "  %s   (%d%%)", ssid, pct);
            GtkWidget *row = gtk_list_box_row_new();
            GtkWidget *lbl = gtk_label_new(row_txt);
            gtk_widget_set_halign(lbl, GTK_ALIGN_START);
            gtk_container_add(GTK_CONTAINER(row), lbl);
            g_object_set_data_full(G_OBJECT(row), "ssid", g_strdup(ssid), g_free);
            gtk_container_add(GTK_CONTAINER(list_box), row);
            count++;
        }
        pclose(fp);
    }

    if (no_hw) {
        GtkWidget *row = gtk_list_box_row_new();
        GtkWidget *lbl = gtk_label_new("  No Wi-Fi hardware detected (QEMU uses wired NAT; bare metal uses QCA9565)");
        gtk_widget_set_halign(lbl, GTK_ALIGN_START);
        gtk_container_add(GTK_CONTAINER(row), lbl);
        gtk_container_add(GTK_CONTAINER(list_box), row);
        gtk_label_set_text(GTK_LABEL(status_lbl), "Wired Ethernet / VM mode active.");
    } else if (count == 0) {
        GtkWidget *row = gtk_list_box_row_new();
        GtkWidget *lbl = gtk_label_new("  No Wi-Fi networks in range. Click Scan to retry.");
        gtk_widget_set_halign(lbl, GTK_ALIGN_START);
        gtk_container_add(GTK_CONTAINER(row), lbl);
        gtk_container_add(GTK_CONTAINER(list_box), row);
        gtk_label_set_text(GTK_LABEL(status_lbl), "");
    } else {
        gtk_label_set_text(GTK_LABEL(status_lbl), "Select a network and click Connect.");
    }
    gtk_widget_show_all(list_box);
}

static void on_connect(GtkWidget *w, gpointer d) {
    GtkListBoxRow *row = gtk_list_box_get_selected_row(GTK_LIST_BOX(list_box));
    if (!row) { gtk_label_set_text(GTK_LABEL(status_lbl), "Select a Wi-Fi network first."); return; }
    const char *ssid = g_object_get_data(G_OBJECT(row), "ssid");
    if (!ssid) return;
    const char *pw = gtk_entry_get_text(GTK_ENTRY(pw_entry));
    gtk_label_set_text(GTK_LABEL(status_lbl), "Connecting...");
    while (gtk_events_pending()) gtk_main_iteration();

    char cmd[512];
    snprintf(cmd, sizeof(cmd), "/usr/local/libexec/minimize-admin wifi-connect '%s' '%s'", ssid, pw ? pw : "");
    int rc = system(cmd);
    gtk_label_set_text(GTK_LABEL(status_lbl), rc == 0 ? "Connected & IP requested!" : "Failed to connect.");
}

int main(int argc, char **argv) {
    gtk_init(&argc, &argv);
    GtkCssProvider *css = gtk_css_provider_new();
    gtk_css_provider_load_from_data(css,
        ".net-win{background:#181b20;color:#f3f4f6}"
        ".net-h1{font-size:18px;font-weight:700;color:#ffffff}"
        ".net-list{background:#121418;border-radius:10px;border:1px solid rgba(255,255,255,0.1)}"
        ".net-list row{padding:10px;color:#e5e7eb}"
        ".net-list row:selected{background:#2563eb;color:#ffffff}", -1, NULL);
    gtk_style_context_add_provider_for_screen(gdk_screen_get_default(), GTK_STYLE_PROVIDER(css), 800);

    GtkWidget *win = gtk_window_new(GTK_WINDOW_TOPLEVEL);
    gtk_window_set_title(GTK_WINDOW(win), "Wi-Fi Networks");
    gtk_window_set_default_size(GTK_WINDOW(win), 380, 430);
    gtk_window_set_position(GTK_WINDOW(win), GTK_WIN_POS_CENTER);
    gtk_style_context_add_class(gtk_widget_get_style_context(win), "net-win");
    g_signal_connect(win, "destroy", G_CALLBACK(gtk_main_quit), NULL);

    GtkWidget *vb = gtk_box_new(GTK_ORIENTATION_VERTICAL, 10);
    gtk_container_set_border_width(GTK_CONTAINER(vb), 16);
    gtk_container_add(GTK_CONTAINER(win), vb);

    GtkWidget *top = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 8);
    GtkWidget *title = gtk_label_new("Wi-Fi");
    gtk_style_context_add_class(gtk_widget_get_style_context(title), "net-h1");
    GtkWidget *rescan = gtk_button_new_with_label("Scan");
    g_signal_connect(rescan, "clicked", G_CALLBACK(scan_wifi), NULL);
    gtk_box_pack_start(GTK_BOX(top), title, TRUE, TRUE, 0);
    gtk_widget_set_halign(title, GTK_ALIGN_START);
    gtk_box_pack_start(GTK_BOX(top), rescan, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(vb), top, FALSE, FALSE, 0);

    GtkWidget *sc = gtk_scrolled_window_new(NULL, NULL);
    list_box = gtk_list_box_new();
    gtk_style_context_add_class(gtk_widget_get_style_context(list_box), "net-list");
    gtk_container_add(GTK_CONTAINER(sc), list_box);
    gtk_box_pack_start(GTK_BOX(vb), sc, TRUE, TRUE, 0);

    pw_entry = gtk_entry_new();
    gtk_entry_set_visibility(GTK_ENTRY(pw_entry), FALSE);
    gtk_entry_set_placeholder_text(GTK_ENTRY(pw_entry), "Wi-Fi Password");
    gtk_box_pack_start(GTK_BOX(vb), pw_entry, FALSE, FALSE, 0);

    GtkWidget *cbtn = gtk_button_new_with_label("Connect");
    g_signal_connect(cbtn, "clicked", G_CALLBACK(on_connect), NULL);
    gtk_box_pack_start(GTK_BOX(vb), cbtn, FALSE, FALSE, 0);

    status_lbl = gtk_label_new("");
    gtk_box_pack_start(GTK_BOX(vb), status_lbl, FALSE, FALSE, 0);

    scan_wifi(NULL, NULL);
    gtk_widget_show_all(win);
    gtk_main();
    return 0;
}
