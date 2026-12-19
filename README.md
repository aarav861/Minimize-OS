# Minimize OS

A lightweight, custom x86_64 Linux distribution built from scratch using **Linux From Scratch (LFS 13.0)**, **Beyond Linux From Scratch (BLFS)**, **System V init**, **Linux Kernel 6.16.1**, **Xorg**, **Mesa 25.3.6**, and **Xfce 4.20**, paired with a custom native **C + GTK+3 desktop shell**.

## Key Features
- **Custom Native C + GTK+3 Shell (`src/minimize-ui/`):**
  - `minimize-splash`: Framebuffer (`/dev/fb0`) boot splash screen.
  - `minimize-lock`: Lock screen with clock curtain, circular avatar, and `/etc/shadow` password authentication.
  - `minimize-drawer`: Translucent app launcher with live search.
  - `minimize-settings`: Unified Settings panel (Users & Accounts with live Screen Time, CPU/RAM monitor, storage detection, Appearance & Dock, Display, Network & Bluetooth, System & Advanced).
  - `minimize-files`: File manager with navigation, Trash support, bookmarks, and file operations.
  - `minimize-wifi` & `minimize-bt`: Dedicated Wi-Fi (`wpa_supplicant`/`wpa_cli`) and Bluetooth (`bluez`/`bluetoothctl`) managers.
  - `minimize-battery`, `minimize-notepad`, `minimize-snip`, `minimize-calc`, `minimize-run`, `minimize-action`, `minimize-power`, and SUID helper `minimize-admin`.
- **Fast App Management (`x`):** `apt`-style CLI wrapper for Flatpak (`--user` Flathub) alongside native Mozilla Firefox.
- **Hardware Support:** Built-in drivers for Intel integrated graphics, I2C HID touchpads, HDA/Realtek audio, and Qualcomm Atheros AR9565 Wi-Fi + AR3K Bluetooth.

## Repository Structure
- `src/minimize-ui/` — Native C source files for all desktop utilities and boot splash
- `usr/local/bin/` — Prebuilt x86_64 binaries and the `x` CLI package wrapper
- `sbin/` — Boot splash and autologin init binaries
- `etc/` — SysVinit `inittab` and `bluetooth` init script
- `config/` — Xfce 4.20 panel/desktop configurations, `.xinitrc`, and GTK+3 CSS
- `assets/` — System icons and monochrome silk wallpaper

## Building from Source
Requires `gcc`, `pkg-config`, `gtk+-3.0`, and `libcrypt` (`-lcrypt`) development headers on an x86_64 Linux system:

    chmod +x build.sh
    sudo ./build.sh
