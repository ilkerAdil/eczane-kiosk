#!/bin/bash
# Kullanim: bash testler.sh   (ciktilar kanit/ klasorune yazilir)
mkdir -p kanit
u() { docker exec -u "$1" eczane sh -c "$2" 2>&1; }
t() { echo; echo "=== $1 ===" ; }
ui=/opt/eczane/bin/kiosk_ui
olc='ps -eLo user,pid,tid,nlwp,pcpu,rss,comm | grep -E "USER|eczane|yazici|kiosk|watchdog"'
yukle() { u kiosk_ui "$ui yuk $1 $2" & sleep 1; u root "$olc" | head -15; docker stats --no-stream eczane; wait; }
{
t "T01 surecler"; u root "ps -eo user,pid,ppid,nlwp,comm"
t "T02-T03 bosta"; u root "$olc"; docker stats --no-stream eczane
t "T02-T03 orta yuk"; yukle 4 20000
t "T02-T03 agir yuk (T07)"; yukle 32 20000
t "T04 servis okur/yazar/siler"; u eczane_srv "cd /var/lib/eczane && echo x > deneme && cat deneme && rm deneme && echo TAMAM"
t "T05 yetkisiz"; u kiosk_ui "cat /var/lib/eczane/stok.csv"; u misafir "$ui NOBETCI"; u test_ipc "$ui NOBETCI"
t "T06 kaynak izni kaldirildi"; u root "chmod u-w /var/spool/eczane"; u kiosk_ui "$ui 'SIRA RX1001'"
t "T06 kaynak izni verildi"; u root "chmod u+w /var/spool/eczane"; u kiosk_ui "$ui 'SIRA RX1001'"
t "T08 servis durduruldu"; u root "pkill -x eczane_srv"; u kiosk_ui "$ui NOBETCI"; sleep 4; u kiosk_ui "$ui NOBETCI"; docker logs eczane
t "T10 iletisim"; u kiosk_ui "$ui NOBETCI"; u kiosk_ui "$ui 'SIRA RX1001'"; u yazici_srv "tail -n 2 /var/spool/eczane/*.txt"
t "T09 loglar"; u kiosk_ui "$ui 'SIRA RX1002'"; u kiosk_ui "$ui 'SIRA YOK'"; u eczane_srv "grep -E 'RED|HATALI' /var/log/eczane/audit.log; tail -n 3 /var/log/eczane/audit.log"
} 2>&1 | tee kanit/test_ciktisi.txt
