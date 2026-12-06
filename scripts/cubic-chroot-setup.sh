#!/usr/bin/env bash
set -e

# Tahap 1: Hapus paket bawaan yang tidak relevan
apt purge -y rhythmbox libreoffice-impress libreoffice-draw transmission-gtk
apt autoremove -y

# Tahap 2: Pasang 11 paket inti pendukung aplikasi keuangan Bubbleloons OS
apt update
apt install -y build-essential g++ qt6-base-dev qt6-tools-dev \
  libsqlite3-dev sqlite3 libqt6sql6-sqlite cron libnotify-bin \
  libxlsxwriter-dev libpoppler-cpp-dev

# Tahap 3: Terapkan Plymouth boot splash & wallpaper kustom
if [ -f /root/logo.png ]; then
  cp /root/logo.png /usr/share/plymouth/ubuntu-logo.png
  cp /root/logo.png /usr/share/plymouth/themes/spinner/bgrt-fallback.png
  : > /usr/share/plymouth/themes/spinner/watermark.png
  cp /root/logo.png /usr/share/pixmaps/ubuntu-logo-icon.png
fi

if [ -f /root/wallpaper.png ]; then
  cp /root/wallpaper.png /usr/share/backgrounds/warty-final-ubuntu.png
fi

update-initramfs -u
rm -f /root/logo.png /root/wallpaper.png
apt clean
