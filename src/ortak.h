#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <pwd.h>
#include <pthread.h>
#include <errno.h>
#include <sys/socket.h>
#include <sys/un.h>
#include <sys/stat.h>

#define ECZ_SOCK "/run/eczane/eczane.sock"
#define YAZ_SOCK "/run/yazici/yazici.sock"
#define MSG 512

/* UNIX soketi acar: dinle=1 sunucu, dinle=0 istemci */
static int soket(const char *yol, int dinle) {
    struct sockaddr_un a = { .sun_family = AF_UNIX };
    struct timeval t = { 5, 0 };
    int fd = socket(AF_UNIX, SOCK_SEQPACKET, 0);
    if (fd < 0) return -1;
    snprintf(a.sun_path, sizeof a.sun_path, "%s", yol);
    if (dinle) {
        unlink(yol);
        umask(0007);                      /* soket 0660 olusur */
        if (bind(fd, (void *)&a, sizeof a) || listen(fd, 64)) { close(fd); return -1; }
    } else {
        setsockopt(fd, SOL_SOCKET, SO_RCVTIMEO, &t, sizeof t);
        if (connect(fd, (void *)&a, sizeof a)) { close(fd); return -1; }
    }
    return fd;
}

static inline int al(int fd, char *b) {
    ssize_t n = recv(fd, b, MSG - 1, 0);
    b[n > 0 ? n : 0] = 0;
    return n > 0;
}

static inline void yolla(int fd, const char *s) { send(fd, s, strlen(s), MSG_NOSIGNAL); }

/* Baglanan surecin UID'si beklenen kullanici mi? (SO_PEERCRED) */
static inline int yetkili(int fd, const char *kullanici, struct ucred *c) {
    socklen_t l = sizeof *c;
    if (getsockopt(fd, SOL_SOCKET, SO_PEERCRED, c, &l)) return 0;
    struct passwd *p = getpwnam(kullanici);
    return p && c->uid == p->pw_uid;
}
