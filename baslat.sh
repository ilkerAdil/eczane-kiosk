#!/bin/sh
# root yalnizca dizinleri hazirlar; servisler yetkisiz kullaniciyla calisir
set -e
install -d -m 2750 -o eczane_srv -g kiosk_ipc /run/eczane
install -d -m 2750 -o yazici_srv -g yazici_ipc /run/yazici
B=/opt/eczane/bin
for s in yazici_srv eczane_srv; do
  setpriv --reuid=$s --regid=$s --init-groups $B/watchdog $B/$s &
done
exec setpriv --reuid=misafir --regid=misafir --clear-groups sleep infinity
