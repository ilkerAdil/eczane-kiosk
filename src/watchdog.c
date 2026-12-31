#include <stdio.h>
#include <unistd.h>
#include <sys/wait.h>

int main(int argc, char **argv) {
    if (argc < 2) return 2;
    setvbuf(stdout, NULL, _IOLBF, 0);
    for (;;) {
        pid_t p = fork();
        if (p == 0) { execv(argv[1], argv + 1); perror("execv"); _exit(127); }
        if (p < 0) perror("fork");
        else {
            printf("watchdog: %s basladi pid=%d\n", argv[1], p);
            int st; waitpid(p, &st, 0); printf("sinyal=%d kod=%d\n", st & 127, st >> 8);
            printf("watchdog: pid=%d durdu, 3 sn sonra yeniden\n", p);
        }
        sleep(3);
    }
}
