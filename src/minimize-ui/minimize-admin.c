#include <dirent.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/types.h>
#include <unistd.h>

static int valid_ident(const char *s) {
    if (!s || !*s || strlen(s) > 32) return 0;
    for (const char *p = s; *p; p++)
        if (!((*p >= 'a' && *p <= 'z') || (*p >= '0' && *p <= '9') || *p == '_' || *p == '-')) return 0;
    return 1;
}

static void find_wlan(char *iface, size_t sz) {
    iface[0] = '\0';
    DIR *d = opendir("/sys/class/net");
    if (!d) return;
    struct dirent *e;
    while ((e = readdir(d)) != NULL) {
        if (strncmp(e->d_name, "wl", 2) == 0) {
            strncpy(iface, e->d_name, sz - 1);
            iface[sz - 1] = '\0';
            break;
        }
    }
    closedir(d);
}

static void ensure_wpa(const char *iface) {
    system("rfkill unblock wifi >/dev/null 2>&1");
    char cmd[256];
    snprintf(cmd, sizeof(cmd), "ip link set %s up >/dev/null 2>&1", iface);
    system(cmd);
    if (system("pgrep -x wpa_supplicant >/dev/null 2>&1") != 0) {
        FILE *f = fopen("/etc/wpa_supplicant.conf", "a+");
        if (f) {
            fseek(f, 0, SEEK_END);
            if (ftell(f) == 0)
                fprintf(f, "ctrl_interface=/run/wpa_supplicant\nupdate_config=1\n");
            fclose(f);
        }
        snprintf(cmd, sizeof(cmd), "wpa_supplicant -B -i %s -c /etc/wpa_supplicant.conf >/dev/null 2>&1", iface);
        system(cmd);
        sleep(1);
    }
}

int main(int argc, char **argv) {
    if (argc < 2 || setuid(0) != 0) return 1;

    if (strcmp(argv[1], "clear-pw") == 0 && argc >= 3 && valid_ident(argv[2])) {
        char cmd[128]; snprintf(cmd, sizeof(cmd), "passwd -d %s >/dev/null 2>&1", argv[2]);
        return system(cmd) == 0 ? 0 : 1;
    }
    if (strcmp(argv[1], "set-pw") == 0 && argc >= 4 && valid_ident(argv[2])) {
        FILE *fp = popen("chpasswd", "w"); if (!fp) return 1;
        fprintf(fp, "%s:%s\n", argv[2], argv[3]);
        return pclose(fp) == 0 ? 0 : 1;
    }
    if (strcmp(argv[1], "add-user") == 0 && argc >= 4 && valid_ident(argv[2])) {
        char cmd[256]; snprintf(cmd, sizeof(cmd), "useradd -m -s /bin/bash -G input,video,tty,audio %s >/dev/null 2>&1", argv[2]);
        if (system(cmd) != 0) return 1;
        FILE *fp = popen("chpasswd", "w"); if (!fp) return 1;
        fprintf(fp, "%s:%s\n", argv[2], argv[3]);
        return pclose(fp) == 0 ? 0 : 1;
    }
    if (strcmp(argv[1], "set-avatar") == 0 && argc >= 3) {
        FILE *in = fopen(argv[2], "rb"); if (!in) return 1;
        FILE *out = fopen("/usr/share/icons/minimize-user.png", "wb"); if (!out) { fclose(in); return 1; }
        char buf[4096]; size_t n;
        while ((n = fread(buf, 1, sizeof(buf), in)) > 0) fwrite(buf, 1, n, out);
        fclose(in); fclose(out); return 0;
    }
    if (strcmp(argv[1], "wifi-scan") == 0) {
        char iface[64]; find_wlan(iface, sizeof(iface));
        if (!iface[0]) { printf("NO_ADAPTER\n"); return 0; }
        ensure_wpa(iface);
        char cmd[256];
        snprintf(cmd, sizeof(cmd), "wpa_cli -i %s scan >/dev/null 2>&1; sleep 2; wpa_cli -i %s scan_results 2>/dev/null", iface, iface);
        return system(cmd) == 0 ? 0 : 1;
    }
    if (strcmp(argv[1], "wifi-connect") == 0 && argc >= 3) {
        char iface[64]; find_wlan(iface, sizeof(iface));
        if (!iface[0]) return 1;
        ensure_wpa(iface);
        const char *ssid = argv[2];
        const char *psk = (argc >= 4) ? argv[3] : "";
        char cmd[512];
        snprintf(cmd, sizeof(cmd),
            "ID=$(wpa_cli -i %s add_network | tail -n1); "
            "wpa_cli -i %s set_network $ID ssid '\"%s\"' >/dev/null; "
            "%s "
            "wpa_cli -i %s enable_network $ID >/dev/null; "
            "wpa_cli -i %s select_network $ID >/dev/null; "
            "wpa_cli -i %s save_config >/dev/null; "
            "(dhcpcd -b %s || dhclient %s) >/dev/null 2>&1",
            iface, iface, ssid,
            (*psk ? "wpa_cli -i $IFACE set_network $ID psk '\"PSK\"' >/dev/null;" : "wpa_cli -i $IFACE set_network $ID key_mgmt NONE >/dev/null;"),
            iface, iface, iface, iface, iface);
        /* Build clean parameterized wpa_cli commands without shell injection */
        FILE *sh = popen("/bin/sh", "w");
        if (!sh) return 1;
        fprintf(sh, "ID=$(wpa_cli -i '%s' add_network | tail -n1)\n", iface);
        fprintf(sh, "wpa_cli -i '%s' set_network \"$ID\" ssid '\"%s\"' >/dev/null\n", iface, ssid);
        if (*psk)
            fprintf(sh, "wpa_cli -i '%s' set_network \"$ID\" psk '\"%s\"' >/dev/null\n", iface, psk);
        else
            fprintf(sh, "wpa_cli -i '%s' set_network \"$ID\" key_mgmt NONE >/dev/null\n", iface);
        fprintf(sh, "wpa_cli -i '%s' enable_network \"$ID\" >/dev/null\n", iface);
        fprintf(sh, "wpa_cli -i '%s' select_network \"$ID\" >/dev/null\n", iface);
        fprintf(sh, "wpa_cli -i '%s' save_config >/dev/null\n", iface);
        fprintf(sh, "(dhcpcd -b '%s' || dhclient '%s') >/dev/null 2>&1\n", iface, iface);
        return pclose(sh) == 0 ? 0 : 1;
    }
    if (strcmp(argv[1], "bt-scan") == 0) {
        system("rfkill unblock bluetooth >/dev/null 2>&1");
        if (system("pgrep -x bluetoothd >/dev/null 2>&1") != 0) {
            system("(/usr/libexec/bluetooth/bluetoothd || /usr/sbin/bluetoothd) >/dev/null 2>&1 &");
            sleep(1);
        }
        system("bluetoothctl power on >/dev/null 2>&1; timeout 3 bluetoothctl scan on >/dev/null 2>&1");
        return system("bluetoothctl devices 2>/dev/null") == 0 ? 0 : 1;
    }
    if (strcmp(argv[1], "bt-pair") == 0 && argc >= 3) {
        char cmd[256];
        snprintf(cmd, sizeof(cmd), "bluetoothctl pair '%s' >/dev/null 2>&1; bluetoothctl trust '%s' >/dev/null 2>&1; bluetoothctl connect '%s' >/dev/null 2>&1", argv[2], argv[2], argv[2]);
        return system(cmd) == 0 ? 0 : 1;
    }
    return 1;
}
