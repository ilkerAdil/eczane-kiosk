#include "ortak.h"
#include <time.h>

#define STOK "/var/lib/eczane/stok.csv"
#define SIRA "/var/lib/eczane/sira.dat"
#define LOG  "/var/log/eczane/audit.log"

static pthread_mutex_t veri = PTHREAD_MUTEX_INITIALIZER;  /* stok, sira, getpwnam */
static pthread_mutex_t kayit = PTHREAD_MUTEX_INITIALIZER;

static void logla(const char *durum, const char *olay, struct ucred c) {
    pthread_mutex_lock(&kayit);
    FILE *f = fopen(LOG, "a");
    if (f) {
        char z[32]; time_t t = time(NULL); struct tm tm;
        strftime(z, sizeof z, "%F %T", localtime_r(&t, &tm));
        fprintf(f, "%s %s uid=%u pid=%d %s\n", z, durum, c.uid, c.pid, olay);
        fclose(f);
    } else perror("audit.log");
    pthread_mutex_unlock(&kayit);
}

/* dosyada "anahtar,deger" satirini bulur */
static int bul(const char *dosya, const char *anahtar, char *deger) {
    char s[256]; int ok = 0;
    FILE *f = fopen(dosya, "r");
    if (!f) return -1;
    while (!ok && fgets(s, sizeof s, f)) {
        s[strcspn(s, "\r\n")] = 0;
        char *v = strchr(s, ',');
        if (!v) continue;
        *v++ = 0;
        if (!strcmp(s, anahtar)) { strcpy(deger, v); ok = 1; }
    }
    fclose(f);
    return ok;
}

/* stoktan 1 duser: gecici dosyaya yazip rename ile degistirir */
static int stok_dus(const char *ilac) {
    char s[256];
    FILE *g = fopen(STOK, "r"), *y = fopen(STOK ".tmp", "w");
    if (!g || !y) { if (g) fclose(g); if (y) fclose(y); return -1; }
    while (fgets(s, sizeof s, g)) {
        char ad[128]; int n;
        if (sscanf(s, "%127[^,],%d", ad, &n) == 2)
            fprintf(y, "%s,%d\n", ad, n - !strcmp(ad, ilac));
    }
    fclose(g);
    int hata = fchmod(fileno(y), 0640);
    if (fclose(y) || hata) return -1;
    return rename(STOK ".tmp", STOK);
}

static const char *sira_al(const char *kod, char *cevap) {
    char ilac[256], adet[256], b[MSG];
    if (bul("/etc/eczane/receteler.csv", kod, ilac) != 1) return "HATA recete bulunamadi";
    if (bul(STOK, ilac, adet) != 1) return "HATA stok okunamadi";
    if (atoi(adet) <= 0) return "HATA stok tukendi";

    int no = 0;
    FILE *f = fopen(SIRA, "r");
    if (f) { if (fscanf(f, "%d", &no) != 1) no = 0; fclose(f); }
    no++;

    /* once fis basilir, basarisizsa stok ve sira degismez */
    int y = soket(YAZ_SOCK, 0);
    if (y < 0) return "HATA yazici servisine ulasilamadi";
    snprintf(b, sizeof b, "FIS %d %.100s", no, ilac);
    yolla(y, b);
    int ok = al(y, b) && !strncmp(b, "OK", 2);
    close(y);
    if (!ok) return "HATA fis basilamadi";

    f = fopen(SIRA, "w");
    if (!f) return "HATA sira yazilamadi";
    fprintf(f, "%d\n", no);
    if (fclose(f) || stok_dus(ilac)) return "HATA kayit guncellenemedi";
    snprintf(cevap, MSG, "OK sira=%d ilac=%.100s", no, ilac);
    return cevap;
}

static void *isle(void *arg) {
    int fd = (int)(long)arg;
    char istek[MSG], cevap[MSG], olay[MSG * 2 + 64];
    const char *s = "HATA gecersiz istek";
    struct ucred c = {0};
    struct timeval t = { 5, 0 };
    setsockopt(fd, SOL_SOCKET, SO_RCVTIMEO, &t, sizeof t);

    pthread_mutex_lock(&veri);
    int izin = yetkili(fd, "kiosk_ui", &c);
    pthread_mutex_unlock(&veri);

    int geldi = al(fd, istek);
    if (!izin) {
        yolla(fd, "HATA yetkisiz");
        logla("RED", "yetkisiz istemci", c);
    } else if (geldi) {
        if (!strcmp(istek, "NOBETCI")) {
            char ad[256];
            if (bul("/etc/eczane/nobetci.csv", "bugun", ad) == 1) {
                snprintf(cevap, sizeof cevap, "OK %.200s", ad); s = cevap;
            } else s = "HATA nobetci verisi okunamadi";
        } else if (!strncmp(istek, "SIRA ", 5)) {
            pthread_mutex_lock(&veri);
            s = sira_al(istek + 5, cevap);
            pthread_mutex_unlock(&veri);
        }
        yolla(fd, s);
        snprintf(olay, sizeof olay, "istek=\"%s\" cevap=\"%s\"", istek, s);
        logla(s[0] == 'O' ? "BASARILI" : "HATALI", olay, c);
    }
    close(fd);
    return NULL;
}

static int dinleyici;

/* sabit is parcacigi havuzu: her biri sirayla baglanti kabul eder */
static void *isci(void *a) {
    (void)a;
    for (;;) {
        int fd = accept(dinleyici, NULL, NULL);
        if (fd >= 0) isle((void *)(long)fd);
    }
    return NULL;
}

int main(void) {
    pthread_t th[7];
    dinleyici = soket(ECZ_SOCK, 1);
    if (dinleyici < 0) { perror("eczane_srv baslatilamadi"); return 1; }
    for (int i = 0; i < 7; i++)
        if (pthread_create(&th[i], NULL, isci, NULL)) return 1;
    isci(NULL);
}
