# Nöbetçi Eczane Kiosku
C ile yazılmış, yalnızca test verisi kullanan bir Linux kiosk uygulaması.

`kiosk_ui` → `eczane_srv` → `yazici_srv` (UNIX soketleri)

- Her süreç ayrı, yetkisiz bir kullanıcıyla çalışır
- `SO_PEERCRED` doğrulaması, iş parçacığı havuzu, watchdog, denetim kaydı

## Çalıştırma
```
docker build -t eczane-kiosk .
docker run -d --name eczane eczane-kiosk
docker exec -it -u kiosk_ui eczane /opt/eczane/bin/kiosk_ui
```

Ders projesi olarak yapay zekâ (Claude) desteğiyle geliştirilmiştir.
