/*
 * Gi izvrshuva argumentite eden po eden vrz lazhniot ured:
 *   "naredba"  write + pechati "write: N"        "?"   read + pechati ja sostojbata
 *   "+N"       chasovnikot odi N sekundi napred
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/types.h>

int sim_open(const char *pat, int znaminja, ...);
ssize_t sim_read(int fd, void *buf, size_t n);
ssize_t sim_write(int fd, const void *buf, size_t n);
extern long long sim_chasovnik;

int main(int argc, char *argv[])
{
    char buf[1024];
    int i, n, fd = sim_open("/dev/robot", 2);

    for (i = 1; i < argc; i++) {
        if (argv[i][0] == '+') {
            sim_chasovnik += atoi(argv[i] + 1);
        } else if (strcmp(argv[i], "?") == 0) {
            n = sim_read(fd, buf, sizeof(buf) - 1);
            buf[n < 0 ? 0 : n] = '\0';
            printf("%s", buf);
        } else {
            printf("write: %d\n", (int)sim_write(fd, argv[i], strlen(argv[i])));
        }
    }
    return 0;
}
