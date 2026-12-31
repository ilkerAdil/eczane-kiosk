#!/bin/sh
# Imaj olusturulurken bir kez root ile calisir
set -e
groupadd kiosk_ipc; groupadd yazici_ipc
for u in eczane_srv yazici_srv kiosk_ui misafir test_ipc; do
  useradd -r -U -s /usr/sbin/nologin $u
done
usermod -aG kiosk_ipc kiosk_ui
usermod -aG kiosk_ipc test_ipc      # sadece SO_PEERCRED testi icin
usermod -aG yazici_ipc eczane_srv
install -d -m 750  -o root -g eczane_srv /etc/eczane
install -d -m 750  -o eczane_srv -g eczane_srv /var/lib/eczane /var/log/eczane
install -d -m 750  -o yazici_srv -g yazici_srv /var/spool/eczane
printf 'bugun,Test Eczanesi - Ornek Mah. No:1\n' > /etc/eczane/nobetci.csv
printf 'RX1001,TestIlacA\nRX1002,TestIlacB\n' > /etc/eczane/receteler.csv
printf 'TestIlacA,50\nTestIlacB,0\n' > /var/lib/eczane/stok.csv
chgrp eczane_srv /etc/eczane/*; chmod 640 /etc/eczane/* /var/lib/eczane/stok.csv
chown eczane_srv:eczane_srv /var/lib/eczane/stok.csv
