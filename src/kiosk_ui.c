#include "ortak.h"

static int istek(const char *m, char *cevap) {
    int fd = soket(ECZ_SOCK, 0);
    if (fd < 0) { snprintf(cevap, MSG, "HATA servise ulasilamadi: %s", strerror(errno)); return 0; }
    yolla(fd, m);
    if (!al(fd, cevap)) strcpy(cevap, "HATA cevap alinamadi");
    close(fd);
    return cevap[0] == 'O';
}

static int tekrar;
static void *yuk(void *a) {
    char c[MSG]; long hata = 0; (void)a;
    for (int i = 0; i < tekrar; i++) hata += !istek("NOBETCI", c);
    return (void *)hata;
}

int main(int argc, char **argv) {
    char c[MSG], s[64], m[128];
    if (argc == 4 && !strcmp(argv[1], "yuk")) {   /* kiosk_ui yuk <thread> <tekrar> */
        int n = atoi(argv[2]), k = 0; tekrar = atoi(argv[3]);
        if (n < 1 || n > 64 || tekrar < 1) return 2;
        pthread_t th[64]; long toplam = 0; void *r;
        while (k < n && !pthread_create(&th[k], NULL, yuk, NULL)) k++;
        for (int i = 0; i < k; i++) { pthread_join(th[i], &r); toplam += (long)r; }
        printf("thread=%d istek=%d hata=%ld\n", k, k * tekrar, toplam);
        return toplam != 0;
    }
    if (argc > 1) {                               /* tek komut: NOBETCI | "SIRA RX1001" */
        int ok = istek(argv[1], c); puts(c); return !ok;
    }
    for (;;) {
        printf("\n1) Nobetci eczane  2) Sira al  0) Cikis\nSecim: ");
        if (!fgets(s, sizeof s, stdin) || s[0] == '0') break;
        if (s[0] == '1') strcpy(m, "NOBETCI");
        else if (s[0] == '2') {
            printf("Recete kodu: ");
            if (!fgets(s, sizeof s, stdin)) break;
            s[strcspn(s, "\r\n")] = 0;
            snprintf(m, sizeof m, "SIRA %s", s);
        } else continue;
        istek(m, c); puts(c);
    }
}
