#include "ortak.h"

#define SPOOL "/var/spool/eczane"

int main(void) {
    int d = soket(YAZ_SOCK, 1);
    if (d < 0) { perror("yazici_srv baslatilamadi"); return 1; }
    for (;;) {
        int fd = accept(d, NULL, NULL), no, ok = 0;
        if (fd < 0) continue;
        struct timeval t = { 2, 0 };
        setsockopt(fd, SOL_SOCKET, SO_RCVTIMEO, &t, sizeof t);
        char b[MSG], ilac[128], yol[256];
        struct ucred c = {0};
        int izin = yetkili(fd, "eczane_srv", &c);
        if (al(fd, b) && izin && sscanf(b, "FIS %d %127[^\n]", &no, ilac) == 2) {
            snprintf(yol, sizeof yol, SPOOL "/fis_%d.txt", no);
            FILE *f = fopen(yol, "w");       /* her iste yeniden acilir (T06) */
            if (f) {
                fprintf(f, "SIRA NO: %d\nILAC: %s\n", no, ilac);
                ok = !fclose(f);
                snprintf(yol, sizeof yol, SPOOL "/fis_%d.txt", no - 20);
                unlink(yol);                 /* silme: son 20 fis tutulur */
            } else perror(yol);
        } else fprintf(stderr, "RED veya gecersiz istek uid=%u\n", c.uid);
        yolla(fd, ok ? "OK" : "HATA");
        close(fd);
    }
}
