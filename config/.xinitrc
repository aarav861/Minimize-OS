#!/bin/sh
(amixer sset Master 85% unmute; amixer sset PCM 90% unmute; amixer sset Speaker 85% unmute) >/dev/null 2>&1 &
export PATH="/usr/local/bin:/usr/bin:/bin"
export SSL_CERT_FILE=/etc/ssl/certs/ca-certificates.crt
export CURL_CA_BUNDLE=/etc/ssl/certs/ca-certificates.crt
export XDG_RUNTIME_DIR="/tmp/runtime-$(id -u)"
mkdir -p "$XDG_RUNTIME_DIR" && chmod 700 "$XDG_RUNTIME_DIR"
xrdb -merge /home/minimize/.Xresources 2>/dev/null

OUT=$(xrandr | awk '/ connected/ {print $1; exit}')
if [ -n "$OUT" ]; then
  xrandr --output "$OUT" --mode 1280x768 2>/dev/null || xrandr --output "$OUT" --preferred 2>/dev/null || xrandr --output "$OUT" --auto 2>/dev/null
fi
feh --bg-fill /usr/share/backgrounds/minimize-wallpaper.png &

/usr/local/bin/minimize-lock

(
  LAST=""
  while true; do
    OUT=$(xrandr | awk '/ connected/ {print $1; exit}')
    CUR=$(xrandr | awk '/\*/ {print $1; exit}')
    if [ -n "$CUR" ] && [ "$CUR" != "$LAST" ]; then
      LAST="$CUR"
      W=$(echo "$CUR" | cut -dx -f1)
      H=$(echo "$CUR" | cut -dx -f2)
      xfconf-query -c xfce4-panel -p /panels/panel-1/position -s "p=10;x=$((W / 2));y=$((H - 36))" 2>/dev/null
      for p in $(xfconf-query -c xfce4-desktop -l 2>/dev/null | grep "last-image"); do
        xfconf-query -c xfce4-desktop -p "$p" -s "/usr/share/backgrounds/minimize-wallpaper.png" 2>/dev/null
      done
      xfdesktop --reload 2>/dev/null
    fi
    sleep 2
  done
) &

exec dbus-run-session startxfce4
