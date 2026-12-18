#include <gtk/gtk.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static GtkWidget *disp;
static double acc = 0.0;
static char op = 0;
static int reset_next = 1;

static void on_btn(GtkWidget *w, gpointer data) {
    const char *k = (const char *)data;
    const char *cur = gtk_entry_get_text(GTK_ENTRY(disp));
    if (strcmp(k, "C") == 0) {
        acc = 0; op = 0; reset_next = 1;
        gtk_entry_set_text(GTK_ENTRY(disp), "0");
    } else if (strcmp(k, "←") == 0) {
        int len = strlen(cur);
        if (len <= 1) gtk_entry_set_text(GTK_ENTRY(disp), "0");
        else { char tmp[64]; strncpy(tmp, cur, len - 1); tmp[len - 1] = '\0'; gtk_entry_set_text(GTK_ENTRY(disp), tmp); }
    } else if (strchr("+-×÷", k[0]) && k[1] == '\0') {
        acc = atof(cur); op = k[0]; reset_next = 1;
    } else if (strcmp(k, "=") == 0) {
        double val = atof(cur), res = val;
        if (op == '+') res = acc + val;
        else if (op == '-') res = acc - val;
        else if (op == '\xc3') res = acc * val;
        else if (op == '/') res = (val != 0) ? acc / val : 0;
        char out[64]; snprintf(out, sizeof(out), "%.10g", res);
        gtk_entry_set_text(GTK_ENTRY(disp), out);
        op = 0; reset_next = 1;
    } else {
        if (reset_next || strcmp(cur, "0") == 0) {
            gtk_entry_set_text(GTK_ENTRY(disp), strcmp(k, ".") == 0 ? "0." : k);
            reset_next = 0;
        } else {
            char tmp[64]; snprintf(tmp, sizeof(tmp), "%s%s", cur, k);
            gtk_entry_set_text(GTK_ENTRY(disp), tmp);
        }
    }
}

int main(int argc, char **argv) {
    gtk_init(&argc, &argv);
    GtkCssProvider *css = gtk_css_provider_new();
    gtk_css_provider_load_from_data(css,
        ".calc-win{background:#181b20;color:#fff}"
        ".calc-disp{font-size:28px;font-weight:700;padding:12px;background:#121418;color:#fff;border-radius:8px}"
        ".calc-btn{font-size:16px;font-weight:600;border-radius:8px}", -1, NULL);
    gtk_style_context_add_provider_for_screen(gdk_screen_get_default(), GTK_STYLE_PROVIDER(css), 800);

    GtkWidget *win = gtk_window_new(GTK_WINDOW_TOPLEVEL);
    gtk_window_set_title(GTK_WINDOW(win), "Calculator");
    gtk_window_set_default_size(GTK_WINDOW(win), 300, 390);
    gtk_style_context_add_class(gtk_widget_get_style_context(win), "calc-win");
    g_signal_connect(win, "destroy", G_CALLBACK(gtk_main_quit), NULL);

    GtkWidget *vb = gtk_box_new(GTK_ORIENTATION_VERTICAL, 8);
    gtk_container_set_border_width(GTK_CONTAINER(vb), 12);
    gtk_container_add(GTK_CONTAINER(win), vb);

    disp = gtk_entry_new();
    gtk_entry_set_text(GTK_ENTRY(disp), "0");
    gtk_entry_set_alignment(GTK_ENTRY(disp), 1.0);
    gtk_editable_set_editable(GTK_EDITABLE(disp), FALSE);
    gtk_style_context_add_class(gtk_widget_get_style_context(disp), "calc-disp");
    gtk_box_pack_start(GTK_BOX(vb), disp, FALSE, FALSE, 4);

    GtkWidget *grid = gtk_grid_new();
    gtk_grid_set_row_spacing(GTK_GRID(grid), 6);
    gtk_grid_set_column_spacing(GTK_GRID(grid), 6);
    gtk_grid_set_row_homogeneous(GTK_GRID(grid), TRUE);
    gtk_grid_set_column_homogeneous(GTK_GRID(grid), TRUE);

    const char *keys[5][4] = {
        {"C", "←", "/", "*"},
        {"7", "8", "9", "-"},
        {"4", "5", "6", "+"},
        {"1", "2", "3", "="},
        {"0", ".", "00", "="}
    };
    for (int r = 0; r < 5; r++) {
        for (int c = 0; c < 4; c++) {
            const char *lbl = keys[r][c];
            const char *act = (strcmp(lbl, "*") == 0) ? "\xc3" : lbl;
            GtkWidget *b = gtk_button_new_with_label(lbl);
            gtk_style_context_add_class(gtk_widget_get_style_context(b), "calc-btn");
            g_signal_connect(b, "clicked", G_CALLBACK(on_btn), (gpointer)act);
            gtk_grid_attach(GTK_GRID(grid), b, c, r, 1, 1);
        }
    }
    gtk_box_pack_start(GTK_BOX(vb), grid, TRUE, TRUE, 0);
    gtk_widget_show_all(win);
    gtk_main();
    return 0;
}
