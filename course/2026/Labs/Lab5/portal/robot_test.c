/*
 * Lab 5: test programa za /dev/robot
 *
 *   ./robot_test "rame 20"     ja zapishuva naredbata, pechati shto vratil write,
 *                              pa ja chita i ja pechati sostojbata
 *   ./robot_test               samo ja chita i ja pechati sostojbata
 *
 * Preveduvanje: gcc -Wall -o robot_test robot_test.c
 */
#include <stdio.h>
#include <string.h>
#include <fcntl.h>
#include <unistd.h>

#define URED "/dev/robot"

int main(int argc, char *argv[])
{
    char sostojba[1024];
    int fd, n;

    fd = open(URED, O_RDWR);
    if (fd == -1) {
        perror("Ne mozhe da se otvori " URED);
        return 1;
    }

    if (argc > 1) {
        n = write(fd, argv[1], strlen(argv[1]));
        printf("write: %d\n", n);
    }

    n = read(fd, sostojba, sizeof(sostojba) - 1);
    if (n < 0) {
        printf("read: %d\n", n);
        close(fd);
        return 1;
    }
    sostojba[n] = '\0';
    printf("%s", sostojba);

    close(fd);
    return 0;
}
