#!/bin/bash
set -e

SRC_DIR="src/minimize-ui"
BIN_DIR="/usr/local/bin"
SBIN_DIR="/sbin"
LIBEXEC_DIR="/usr/local/libexec"

mkdir -p "$BIN_DIR" "$SBIN_DIR" "$LIBEXEC_DIR"

GTK_CFLAGS=$(pkg-config --cflags gtk+-3.0)
GTK_LIBS=$(pkg-config --libs gtk+-3.0)

echo "Compiling Minimize OS C + GTK+3 shell components..."

for src in "$SRC_DIR"/*.c; do
    name=$(basename "$src" .c)
    case "$name" in
        minimize-splash)
            echo " -> Building $SBIN_DIR/$name"
            gcc -O2 -Wall "$src" -o "$SBIN_DIR/$name" -lm
            chmod 755 "$SBIN_DIR/$name"
            ;;
        minimize-admin)
            echo " -> Building $LIBEXEC_DIR/$name (SUID)"
            gcc -O2 -Wall "$src" -o "$LIBEXEC_DIR/$name" -lcrypt
            chown root:root "$LIBEXEC_DIR/$name"
            chmod 4755 "$LIBEXEC_DIR/$name"
            ;;
        minimize-lock)
            echo " -> Building $BIN_DIR/$name"
            gcc -O2 -Wall "$src" $GTK_CFLAGS -o "$BIN_DIR/$name" $GTK_LIBS -lcrypt -lm
            chmod 755 "$BIN_DIR/$name"
            ;;
        *)
            echo " -> Building $BIN_DIR/$name"
            gcc -O2 -Wall "$src" $GTK_CFLAGS -o "$BIN_DIR/$name" $GTK_LIBS -lm
            chmod 755 "$BIN_DIR/$name"
            ;;
    esac
done

echo "Done! All Minimize OS binaries compiled and installed."
