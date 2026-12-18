#include <dirent.h>
#include <gtk/gtk.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void read_str(const char *path, char *out, size_t sz) {
    FILE *f = fopen(path, "r");
    if (!f) { strncpy(out, "Unknown", sz); return; }
    if (!fgets(out, sz, f)) strncpy(out, "Unknown", sz);
    fclose(f);
    out[strcspn(out, "\r\n")] = '\0';
}

int main(int argc, char **argv) {
    gtk_init(&argc, &argv);
    char bat_path[256] = "", cap[32] = "100", status[64] = "AC Power (Desktop/VM)";
    DIR *d = opendir("/sys/class/power_supply");
    if (d) {
        struct dirent *e;
        while ((e = readdir(d)) != NULL) {
            if (strncmp(e->d_name, "BAT", 3) == 0) {
                snprintf(bat_path, sizeof(bat_path), "/sys/class/power_supply/%s", e->d_name);
                break;
            }
        }
        closedir(d);
    }
    if (bat_path[0]) {
        char p1[300], p2[300];
        snprintf(p1, sizeof(p1), "%s/capacity", bat_path);
        snprintf(p2, sizeof(p2), "%s/status", bat_path);
        read_str(p1, cap, sizeof(cap));
        read_str(p2, status, sizeof(status));
    }

    GtkCssProvider *css = gtk_css_provider_new();
    gtk_css_provider_load_from_data(css,
        ".bat-win{background:#181b20;color:#f3f4f6;border:1px solid rgba(255,255,255,0.14);border-radius:14px}"
        ".bat-pct{font-size:34px;font-weight:700;color:#4ade80}"
        ".bat-st{font-size:14px;color:#cbd5e1}", -1, NULL);
    gtk_style_context_add_provider_for_screen(gdk_screen_get_default(), GTK_STYLE_PROVIDER(css), 800);

    GtkWidget *win = gtk_window_new(GTK_WINDOW_TOPLEVEL);
    gtk_window_set_title(GTK_WINDOW(win), "Battery");
    gtk_window_set_decorated(GTK_WINDOW(win), FALSE);
    gtk_window_set_default_size(GTK_WINDOW(win), 260, 150);
    gtk_window_set_position(GTK_WINDOW(win), GTK_WIN_POS_MOUSE);
    gtk_style_context_add_class(gtk_widget_get_style_context(win), "bat-win");

    GtkWidget *vb = gtk_box_new(GTK_ORIENTATION_VERTICAL, 8);
    gtk_container_set_border_width(GTK_CONTAINER(vb), 18);
    gtk_container_add(GTK_CONTAINER(win), vb);

    char pct_txt[64];
    snprintf(pct_txt, sizeof(pct_txt), "%s%%", cap);
    GtkWidget *l1 = gtk_label_new(pct_txt);
    GtkWidget *l2 = gtk_label_new(status);
    GtkWidget *bar = gtk_progress_bar_new();
    gtk_progress_bar_set_fraction(GTK_PROGRESS_BAR(bar), atof(cap) / 100.0);
    GtkWidget *cls = gtk_button_new_with_label("Close");

    gtk_style_context_add_class(gtk_widget_get_style_context(l1), "bat-pct");
    gtk_style_context_add_class(gtk_widget_get_style_context(l2), "bat-st");
    g_signal_connect(cls, "clicked", G_CALLBACK(gtk_main_quit), NULL);

    gtk_box_pack_start(GTK_BOX(vb), l1, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(vb), bar, FALSE, FALSE, 4);
    gtk_box_pack_start(GTK_BOX(vb), l2, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(vb), cls, FALSE, FALSE, 4);

    gtk_widget_show_all(win);
    gtk_main();
    return 0;
}
