#include <dirent.h>
#include <gtk/gtk.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/statvfs.h>
#include <unistd.h>

static GtkWidget *stack, *side_avatar, *card_avatar;
static GtkWidget *pw1, *pw2, *pw_status;
static GtkWidget *new_user_entry, *new_pw_entry, *acc_status;
static GtkWidget *lbl_screentime, *lbl_cpu, *lbl_ram, *lbl_disk;
static GtkWidget *bar_cpu, *bar_ram, *bar_disk;
static unsigned long long prev_idle = 0, prev_total = 0;
static char cpu_model[128] = "Intel x86_64 Processor";
static char disk_type[32] = "HDD";

static void detect_hardware_info(void) {
    FILE *fc = fopen("/proc/cpuinfo", "r");
    if (fc) {
        char line[256];
        while (fgets(line, sizeof(line), fc)) {
            if (strncmp(line, "model name", 10) == 0) {
                char *colon = strchr(line, ':');
                if (colon) {
                    colon++;
                    while (*colon == ' ' || *colon == '\t') colon++;
                    strncpy(cpu_model, colon, sizeof(cpu_model) - 1);
                    cpu_model[strcspn(cpu_model, "\r\n")] = '\0';
                    break;
                }
            }
        }
        fclose(fc);
    }

    DIR *d = opendir("/sys/block");
    if (d) {
        struct dirent *e;
        while ((e = readdir(d)) != NULL) {
            if (strncmp(e->d_name, "sd", 2) == 0 || strncmp(e->d_name, "nvme", 4) == 0 || strncmp(e->d_name, "vd", 2) == 0) {
                char rpath[256];
                snprintf(rpath, sizeof(rpath), "/sys/block/%s/queue/rotational", e->d_name);
                FILE *fr = fopen(rpath, "r");
                if (fr) {
                    int rot = 1;
                    if (fscanf(fr, "%d", &rot) == 1) {
                        snprintf(disk_type, sizeof(disk_type), "%s (%s)", rot == 0 ? "SSD" : "HDD", e->d_name);
                    }
                    fclose(fr);
                    break;
                }
            }
        }
        closedir(d);
    }
}

static gboolean update_resources(gpointer data) {
    /* 1. Screen Time (system uptime) */
    FILE *fu = fopen("/proc/uptime", "r");
    if (fu) {
        double up = 0;
        if (fscanf(fu, "%lf", &up) == 1) {
            int secs = (int)up;
            int h = secs / 3600, m = (secs % 3600) / 60, s = secs % 60;
            char buf[128];
            snprintf(buf, sizeof(buf), "Active Screen Time:  %dh %02dm %02ds", h, m, s);
            gtk_label_set_text(GTK_LABEL(lbl_screentime), buf);
        }
        fclose(fu);
    }

    /* 2. CPU Usage */
    FILE *fs = fopen("/proc/stat", "r");
    if (fs) {
        unsigned long long u, n, sys, idle, iow, irq, sirq, steal;
        if (fscanf(fs, "cpu %llu %llu %llu %llu %llu %llu %llu %llu",
                   &u, &n, &sys, &idle, &iow, &irq, &sirq, &steal) == 8) {
            unsigned long long idle_all = idle + iow;
            unsigned long long total = u + n + sys + idle_all + irq + sirq + steal;
            unsigned long long dt = total - prev_total;
            unsigned long long di = idle_all - prev_idle;
            double pct = (dt > 0) ? (100.0 * (dt - di) / dt) : 0.0;
            prev_total = total;
            prev_idle = idle_all;
            char buf[256];
            snprintf(buf, sizeof(buf), "CPU Usage:  %.1f%%   •   %s", pct, cpu_model);
            gtk_label_set_text(GTK_LABEL(lbl_cpu), buf);
            gtk_progress_bar_set_fraction(GTK_PROGRESS_BAR(bar_cpu), pct / 100.0);
        }
        fclose(fs);
    }

    /* 3. RAM Usage */
    FILE *fm = fopen("/proc/meminfo", "r");
    if (fm) {
        long mem_total = 0, mem_avail = 0;
        char key[64]; long val; char unit[32];
        while (fscanf(fm, "%63s %ld %31s", key, &val, unit) == 3) {
            if (strcmp(key, "MemTotal:") == 0) mem_total = val;
            else if (strcmp(key, "MemAvailable:") == 0) mem_avail = val;
        }
        fclose(fm);
        if (mem_total > 0) {
            long used_mb = (mem_total - mem_avail) / 1024;
            long total_mb = mem_total / 1024;
            double frac = (double)(mem_total - mem_avail) / mem_total;
            char buf[160];
            snprintf(buf, sizeof(buf), "RAM Usage:  %ld MB / %ld MB  (%.0f%%)", used_mb, total_mb, frac * 100.0);
            gtk_label_set_text(GTK_LABEL(lbl_ram), buf);
            gtk_progress_bar_set_fraction(GTK_PROGRESS_BAR(bar_ram), frac);
        }
    }

    /* 4. Storage Type (HDD vs SSD) & Capacity */
    struct statvfs st;
    if (statvfs("/", &st) == 0 && st.f_blocks > 0) {
        double total_gb = (double)st.f_blocks * st.f_frsize / (1024.0 * 1024.0 * 1024.0);
        double free_gb = (double)st.f_bavail * st.f_frsize / (1024.0 * 1024.0 * 1024.0);
        double used_gb = total_gb - free_gb;
        double frac = used_gb / total_gb;
        char buf[160];
        snprintf(buf, sizeof(buf), "Storage (%s):  %.1f GB used / %.1f GB total  (%.0f%%)",
                 disk_type, used_gb, total_gb, frac * 100.0);
        gtk_label_set_text(GTK_LABEL(lbl_disk), buf);
        gtk_progress_bar_set_fraction(GTK_PROGRESS_BAR(bar_disk), frac);
    }
    return TRUE;
}

static void refresh_avatars(void) {
    GdkPixbuf *p1 = gdk_pixbuf_new_from_file_at_scale("/usr/share/icons/minimize-user.png", 42, 42, TRUE, NULL);
    GdkPixbuf *p2 = gdk_pixbuf_new_from_file_at_scale("/usr/share/icons/minimize-user.png", 72, 72, TRUE, NULL);
    if (p1 && side_avatar) gtk_image_set_from_pixbuf(GTK_IMAGE(side_avatar), p1);
    if (p2 && card_avatar) gtk_image_set_from_pixbuf(GTK_IMAGE(card_avatar), p2);
}

static void on_change_avatar(GtkWidget *w, gpointer parent_win) {
    GtkWidget *dlg = gtk_file_chooser_dialog_new("Select Account Picture", GTK_WINDOW(parent_win),
        GTK_FILE_CHOOSER_ACTION_OPEN, "_Cancel", GTK_RESPONSE_CANCEL, "_Select", GTK_RESPONSE_ACCEPT, NULL);
    GtkFileFilter *flt = gtk_file_filter_new();
    gtk_file_filter_set_name(flt, "Images (PNG, JPG)");
    gtk_file_filter_add_pixbuf_formats(flt);
    gtk_file_chooser_add_filter(GTK_FILE_CHOOSER(dlg), flt);

    if (gtk_dialog_run(GTK_DIALOG(dlg)) == GTK_RESPONSE_ACCEPT) {
        char *filename = gtk_file_chooser_get_filename(GTK_FILE_CHOOSER(dlg));
        GdkPixbuf *pb = gdk_pixbuf_new_from_file_at_scale(filename, 128, 128, TRUE, NULL);
        if (pb) {
            gdk_pixbuf_save(pb, "/tmp/new-avatar.png", "png", NULL, NULL);
            system("/usr/local/libexec/minimize-admin set-avatar /tmp/new-avatar.png");
            unlink("/tmp/new-avatar.png");
            refresh_avatars();
            gtk_label_set_text(GTK_LABEL(acc_status), "Account picture updated!");
            g_object_unref(pb);
        }
        g_free(filename);
    }
    gtk_widget_destroy(dlg);
}

static void on_save_pw(GtkWidget *w, gpointer d) {
    const char *a = gtk_entry_get_text(GTK_ENTRY(pw1));
    const char *b = gtk_entry_get_text(GTK_ENTRY(pw2));
    if (strcmp(a, b) != 0) {
        gtk_label_set_text(GTK_LABEL(pw_status), "Passwords do not match.");
        return;
    }
    char cmd[512];
    if (*a == '\0')
        snprintf(cmd, sizeof(cmd), "/usr/local/libexec/minimize-admin clear-pw minimize");
    else
        snprintf(cmd, sizeof(cmd), "/usr/local/libexec/minimize-admin set-pw minimize '%s'", a);
    int rc = system(cmd);
    gtk_label_set_text(GTK_LABEL(pw_status),
        rc == 0 ? (*a ? "Password saved! Lock screen active on next boot."
                      : "Password cleared! Direct autologin active.")
                : "Could not update password.");
    gtk_entry_set_text(GTK_ENTRY(pw1), "");
    gtk_entry_set_text(GTK_ENTRY(pw2), "");
}

static void on_create_account(GtkWidget *w, gpointer d) {
    const char *u = gtk_entry_get_text(GTK_ENTRY(new_user_entry));
    const char *p = gtk_entry_get_text(GTK_ENTRY(new_pw_entry));
    if (!u || !*u || !p || !*p) {
        gtk_label_set_text(GTK_LABEL(acc_status), "Enter a lowercase username and password.");
        return;
    }
    char cmd[512];
    snprintf(cmd, sizeof(cmd), "/usr/local/libexec/minimize-admin add-user '%s' '%s'", u, p);
    int rc = system(cmd);
    gtk_label_set_text(GTK_LABEL(acc_status),
        rc == 0 ? "Local account created successfully!" : "Failed (use lowercase letters/numbers only).");
    gtk_entry_set_text(GTK_ENTRY(new_user_entry), "");
    gtk_entry_set_text(GTK_ENTRY(new_pw_entry), "");
}

static void on_row_sel(GtkListBox *b, GtkListBoxRow *r, gpointer d) {
    if (!r) return;
    const char *pg = g_object_get_data(G_OBJECT(r), "page");
    if (pg) gtk_stack_set_visible_child_name(GTK_STACK(stack), pg);
}

static GtkWidget *make_card(const char *title) {
    GtkWidget *box = gtk_box_new(GTK_ORIENTATION_VERTICAL, 8);
    gtk_style_context_add_class(gtk_widget_get_style_context(box), "mac-card");
    GtkWidget *lbl = gtk_label_new(title);
    gtk_widget_set_halign(lbl, GTK_ALIGN_START);
    gtk_style_context_add_class(gtk_widget_get_style_context(lbl), "mac-card-title");
    gtk_box_pack_start(GTK_BOX(box), lbl, FALSE, FALSE, 0);
    return box;
}

int main(int argc, char **argv) {
    gtk_init(&argc, &argv);
    detect_hardware_info();

    GtkCssProvider *css = gtk_css_provider_new();
    gtk_css_provider_load_from_data(css,
        ".mac-win{background:#181a1f;color:#f3f4f6}"
        ".mac-side{background:#d8dde6;color:#000000;border-right:1px solid rgba(0,0,0,0.15)}"
        ".mac-side label{color:#000000}"
        ".mac-side row{padding:10px 14px;border-radius:10px;margin:2px 8px;background:transparent}"
        ".mac-side row label{color:#000000;font-weight:600}"
        ".mac-side row:selected{background:#2563eb}"
        ".mac-side row:selected label{color:#ffffff}"
        ".mac-card{background:#20232a;border:1px solid rgba(255,255,255,0.08);border-radius:12px;padding:14px;margin-bottom:10px}"
        ".mac-card-title{font-size:15px;font-weight:700;color:#ffffff}"
        ".mac-h1{font-size:22px;font-weight:700;color:#ffffff;margin-bottom:8px}"
        ".stat-lbl{color:#e2e8f0;font-size:13px}"
        ".time-lbl{color:#60a5fa;font-size:15px;font-weight:700}", -1, NULL);
    gtk_style_context_add_provider_for_screen(gdk_screen_get_default(), GTK_STYLE_PROVIDER(css), 800);

    GtkWidget *win = gtk_window_new(GTK_WINDOW_TOPLEVEL);
    gtk_window_set_title(GTK_WINDOW(win), "Settings");
    gtk_window_set_default_size(GTK_WINDOW(win), 840, 580);
    gtk_style_context_add_class(gtk_widget_get_style_context(win), "mac-win");
    g_signal_connect(win, "destroy", G_CALLBACK(gtk_main_quit), NULL);

    GtkWidget *hb = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 0);
    gtk_container_add(GTK_CONTAINER(win), hb);

    /* Sidebar */
    GtkWidget *sb = gtk_box_new(GTK_ORIENTATION_VERTICAL, 8);
    gtk_widget_set_size_request(sb, 220, -1);
    gtk_style_context_add_class(gtk_widget_get_style_context(sb), "mac-side");
    gtk_box_pack_start(GTK_BOX(hb), sb, FALSE, FALSE, 0);

    GtkWidget *hdr = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 10);
    gtk_container_set_border_width(GTK_CONTAINER(hdr), 14);
    side_avatar = gtk_image_new();
    gtk_box_pack_start(GTK_BOX(hdr), side_avatar, FALSE, FALSE, 0);
    GtkWidget *ut = gtk_label_new("Minimize\nAdministrator");
    gtk_box_pack_start(GTK_BOX(hdr), ut, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(sb), hdr, FALSE, FALSE, 0);

    GtkWidget *lb = gtk_list_box_new();
    gtk_box_pack_start(GTK_BOX(sb), lb, TRUE, TRUE, 0);
    const char *items[][2] = {
        {"Users & Accounts", "user"},
        {"Appearance & Dock", "app"},
        {"Display", "disp"},
        {"Network & Bluetooth", "net"},
        {"System & Advanced", "sys"},
        {"About Minimize OS", "about"}
    };
    for (int i = 0; i < 6; i++) {
        GtkWidget *r = gtk_list_box_row_new(), *l = gtk_label_new(items[i][0]);
        gtk_widget_set_halign(l, GTK_ALIGN_START);
        gtk_container_add(GTK_CONTAINER(r), l);
        g_object_set_data(G_OBJECT(r), "page", (gpointer)items[i][1]);
        gtk_container_add(GTK_CONTAINER(lb), r);
    }

    stack = gtk_stack_new();
    gtk_container_set_border_width(GTK_CONTAINER(stack), 20);
    gtk_box_pack_start(GTK_BOX(hb), stack, TRUE, TRUE, 0);

    /* PAGE 1: Detailed Users, Accounts, Avatar, Screen Time & System Resources */
    GtkWidget *sc_user = gtk_scrolled_window_new(NULL, NULL);
    gtk_scrolled_window_set_policy(GTK_SCROLLED_WINDOW(sc_user), GTK_POLICY_NEVER, GTK_POLICY_AUTOMATIC);
    GtkWidget *p_user = gtk_box_new(GTK_ORIENTATION_VERTICAL, 8);
    gtk_container_add(GTK_CONTAINER(sc_user), p_user);

    GtkWidget *tu = gtk_label_new("Users & Accounts");
    gtk_widget_set_halign(tu, GTK_ALIGN_START);
    gtk_style_context_add_class(gtk_widget_get_style_context(tu), "mac-h1");
    gtk_box_pack_start(GTK_BOX(p_user), tu, FALSE, FALSE, 0);

    /* Card A: Screen Time & Live Hardware Resources (CPU, RAM, HDD/SSD) */
    GtkWidget *c_res = make_card("Screen Time & Live System Resources");
    lbl_screentime = gtk_label_new("Active Screen Time:  0h 00m 00s");
    gtk_widget_set_halign(lbl_screentime, GTK_ALIGN_START);
    gtk_style_context_add_class(gtk_widget_get_style_context(lbl_screentime), "time-lbl");

    lbl_cpu = gtk_label_new("CPU Usage:  --");
    gtk_widget_set_halign(lbl_cpu, GTK_ALIGN_START);
    gtk_style_context_add_class(gtk_widget_get_style_context(lbl_cpu), "stat-lbl");
    bar_cpu = gtk_progress_bar_new();

    lbl_ram = gtk_label_new("RAM Usage:  --");
    gtk_widget_set_halign(lbl_ram, GTK_ALIGN_START);
    gtk_style_context_add_class(gtk_widget_get_style_context(lbl_ram), "stat-lbl");
    bar_ram = gtk_progress_bar_new();

    lbl_disk = gtk_label_new("Storage:  --");
    gtk_widget_set_halign(lbl_disk, GTK_ALIGN_START);
    gtk_style_context_add_class(gtk_widget_get_style_context(lbl_disk), "stat-lbl");
    bar_disk = gtk_progress_bar_new();

    gtk_box_pack_start(GTK_BOX(c_res), lbl_screentime, FALSE, FALSE, 2);
    gtk_box_pack_start(GTK_BOX(c_res), lbl_cpu, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(c_res), bar_cpu, FALSE, FALSE, 2);
    gtk_box_pack_start(GTK_BOX(c_res), lbl_ram, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(c_res), bar_ram, FALSE, FALSE, 2);
    gtk_box_pack_start(GTK_BOX(c_res), lbl_disk, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(c_res), bar_disk, FALSE, FALSE, 2);
    gtk_box_pack_start(GTK_BOX(p_user), c_res, FALSE, FALSE, 0);

    /* Card B: Account Profile & Picture */
    GtkWidget *c_prof = make_card("Current Account & Picture");
    GtkWidget *prof_row = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 14);
    card_avatar = gtk_image_new();
    GtkWidget *prof_info = gtk_box_new(GTK_ORIENTATION_VERTICAL, 6);
    GtkWidget *uname_lbl = gtk_label_new("Minimize  (Local Administrator • UID 1000)");
    gtk_widget_set_halign(uname_lbl, GTK_ALIGN_START);
    GtkWidget *pic_btn = gtk_button_new_with_label("Change Account Picture...");
    g_signal_connect(pic_btn, "clicked", G_CALLBACK(on_change_avatar), win);
    gtk_box_pack_start(GTK_BOX(prof_info), uname_lbl, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(prof_info), pic_btn, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(prof_row), card_avatar, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(prof_row), prof_info, TRUE, TRUE, 0);
    gtk_box_pack_start(GTK_BOX(c_prof), prof_row, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(p_user), c_prof, FALSE, FALSE, 0);

    /* Card C: Set or Change Password */
    GtkWidget *c_pw = make_card("Change or Create Sign-In Password");
    pw1 = gtk_entry_new(); gtk_entry_set_visibility(GTK_ENTRY(pw1), FALSE); gtk_entry_set_placeholder_text(GTK_ENTRY(pw1), "New password (leave empty to remove password)");
    pw2 = gtk_entry_new(); gtk_entry_set_visibility(GTK_ENTRY(pw2), FALSE); gtk_entry_set_placeholder_text(GTK_ENTRY(pw2), "Confirm new password");
    GtkWidget *b_pw = gtk_button_new_with_label("Save Password");
    pw_status = gtk_label_new("");
    gtk_widget_set_halign(pw_status, GTK_ALIGN_START);
    g_signal_connect(b_pw, "clicked", G_CALLBACK(on_save_pw), NULL);
    gtk_box_pack_start(GTK_BOX(c_pw), pw1, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(c_pw), pw2, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(c_pw), b_pw, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(c_pw), pw_status, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(p_user), c_pw, FALSE, FALSE, 0);

    /* Card D: Create New Local Account */
    GtkWidget *c_acc = make_card("Create New Local Account");
    new_user_entry = gtk_entry_new(); gtk_entry_set_placeholder_text(GTK_ENTRY(new_user_entry), "New username (e.g. guest)");
    new_pw_entry = gtk_entry_new(); gtk_entry_set_visibility(GTK_ENTRY(new_pw_entry), FALSE); gtk_entry_set_placeholder_text(GTK_ENTRY(new_pw_entry), "Account password");
    GtkWidget *b_acc = gtk_button_new_with_label("Create Local Account");
    acc_status = gtk_label_new("");
    gtk_widget_set_halign(acc_status, GTK_ALIGN_START);
    g_signal_connect(b_acc, "clicked", G_CALLBACK(on_create_account), NULL);
    gtk_box_pack_start(GTK_BOX(c_acc), new_user_entry, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(c_acc), new_pw_entry, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(c_acc), b_acc, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(c_acc), acc_status, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(p_user), c_acc, FALSE, FALSE, 0);

    gtk_stack_add_named(GTK_STACK(stack), sc_user, "user");

    /* PAGE 2: Appearance */
    GtkWidget *p1 = gtk_box_new(GTK_ORIENTATION_VERTICAL, 8), *t1 = gtk_label_new("Appearance & Dock");
    gtk_widget_set_halign(t1, GTK_ALIGN_START); gtk_style_context_add_class(gtk_widget_get_style_context(t1), "mac-h1");
    gtk_box_pack_start(GTK_BOX(p1), t1, FALSE, FALSE, 0);
    GtkWidget *c1 = make_card("Desktop Wallpaper & Theme"), *b1 = gtk_button_new_with_label("Reload Desktop Wallpaper");
    g_signal_connect_swapped(b1, "clicked", G_CALLBACK(system), "xfdesktop --reload >/dev/null 2>&1 &");
    gtk_box_pack_start(GTK_BOX(c1), gtk_label_new("Monochrome Slate Dark • Floating 76px Pill Dock"), FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(c1), b1, FALSE, FALSE, 0); gtk_box_pack_start(GTK_BOX(p1), c1, FALSE, FALSE, 0);
    gtk_stack_add_named(GTK_STACK(stack), p1, "app");

    /* PAGE 3: Display */
    GtkWidget *p2 = gtk_box_new(GTK_ORIENTATION_VERTICAL, 8), *t2 = gtk_label_new("Display");
    gtk_widget_set_halign(t2, GTK_ALIGN_START); gtk_style_context_add_class(gtk_widget_get_style_context(t2), "mac-h1");
    gtk_box_pack_start(GTK_BOX(p2), t2, FALSE, FALSE, 0);
    GtkWidget *c2 = make_card("Auto-Adapting Screen Resolution"), *b2 = gtk_button_new_with_label("Open Xfce Display Settings");
    g_signal_connect_swapped(b2, "clicked", G_CALLBACK(system), "xfce4-display-settings &");
    gtk_box_pack_start(GTK_BOX(c2), gtk_label_new("Resolution automatically scales to your screen or QEMU window."), FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(c2), b2, FALSE, FALSE, 0); gtk_box_pack_start(GTK_BOX(p2), c2, FALSE, FALSE, 0);
    gtk_stack_add_named(GTK_STACK(stack), p2, "disp");

    /* PAGE 4: Network & Bluetooth */
    GtkWidget *p3 = gtk_box_new(GTK_ORIENTATION_VERTICAL, 8), *t3 = gtk_label_new("Network & Bluetooth");
    gtk_widget_set_halign(t3, GTK_ALIGN_START); gtk_style_context_add_class(gtk_widget_get_style_context(t3), "mac-h1");
    gtk_box_pack_start(GTK_BOX(p3), t3, FALSE, FALSE, 0);
    GtkWidget *c3 = make_card("Wireless & Bluetooth Panels");
    GtkWidget *bw = gtk_button_new_with_label("Open Wi-Fi Manager"), *bb = gtk_button_new_with_label("Open Bluetooth Manager");
    g_signal_connect_swapped(bw, "clicked", G_CALLBACK(system), "/usr/local/bin/minimize-wifi &");
    g_signal_connect_swapped(bb, "clicked", G_CALLBACK(system), "/usr/local/bin/minimize-bt &");
    gtk_box_pack_start(GTK_BOX(c3), bw, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(c3), bb, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(p3), c3, FALSE, FALSE, 0);
    gtk_stack_add_named(GTK_STACK(stack), p3, "net");

        /* PAGE 5: System & Advanced Tools */
    GtkWidget *p_sys = gtk_box_new(GTK_ORIENTATION_VERTICAL, 8), *t_sys = gtk_label_new("System & Advanced");
    gtk_widget_set_halign(t_sys, GTK_ALIGN_START); gtk_style_context_add_class(gtk_widget_get_style_context(t_sys), "mac-h1");
    gtk_box_pack_start(GTK_BOX(p_sys), t_sys, FALSE, FALSE, 0);

    GtkWidget *c_sys1 = make_card("Desktop & Startup Controls");
    GtkWidget *b_sess = gtk_button_new_with_label("Session & Startup");
    GtkWidget *b_wmt  = gtk_button_new_with_label("Window Manager Tweaks");
    g_signal_connect_swapped(b_sess, "clicked", G_CALLBACK(system), "xfce4-session-settings &");
    g_signal_connect_swapped(b_wmt,  "clicked", G_CALLBACK(system), "xfwm4-tweaks-settings &");
    gtk_box_pack_start(GTK_BOX(c_sys1), b_sess, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(c_sys1), b_wmt,  FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(p_sys), c_sys1, FALSE, FALSE, 0);

    GtkWidget *c_sys2 = make_card("Diagnostics & Configuration");
    GtkWidget *b_task = gtk_button_new_with_label("Task Manager");
    GtkWidget *b_edit = gtk_button_new_with_label("Settings Editor (Xfconf)");
    g_signal_connect_swapped(b_task, "clicked", G_CALLBACK(system), "xfce4-taskmanager &");
    g_signal_connect_swapped(b_edit, "clicked", G_CALLBACK(system), "xfce4-settings-editor &");
    gtk_box_pack_start(GTK_BOX(c_sys2), b_task, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(c_sys2), b_edit, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(p_sys), c_sys2, FALSE, FALSE, 0);
    gtk_stack_add_named(GTK_STACK(stack), p_sys, "sys");

    /* PAGE 6: About */
    GtkWidget *p5 = gtk_box_new(GTK_ORIENTATION_VERTICAL, 8), *t5 = gtk_label_new("About Minimize OS");
    gtk_widget_set_halign(t5, GTK_ALIGN_START); gtk_style_context_add_class(gtk_widget_get_style_context(t5), "mac-h1");
    gtk_box_pack_start(GTK_BOX(p5), t5, FALSE, FALSE, 0);
    GtkWidget *c5 = make_card("Minimize OS x86_64");
    gtk_box_pack_start(GTK_BOX(c5), gtk_label_new("Kernel: Linux 6.16.1 • Desktop: Xfce 4.20 + Custom GTK3 Shell\nPackage Manager: x (Flatpak-backed)"), FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(p5), c5, FALSE, FALSE, 0);
    gtk_stack_add_named(GTK_STACK(stack), p5, "about");

    g_signal_connect(lb, "row-selected", G_CALLBACK(on_row_sel), NULL);
    refresh_avatars();
    update_resources(NULL);
    g_timeout_add_seconds(1, update_resources, NULL);

    if (argc > 1) gtk_stack_set_visible_child_name(GTK_STACK(stack), argv[1]);
    gtk_widget_show_all(win);
    gtk_main();
    return 0;
}
