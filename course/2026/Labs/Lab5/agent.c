/*
 * Lab 5 (2026/27), BONUS1: agent shto go izvrshuva planot dobien od modelot
 *
 *   ./agent plan.txt
 *
 * Za sekoja naredba od planot: ja zapishuva vo /dev/robot, ja chita sostojbata i,
 * ako aktuatorot seushte ne stignal do baranata pozicija, ja povtoruva naredbata.
 * Ako pred naredbata vo planot imalo kluch, i toj se povtoruva (vazhi za edna naredba).
 * Odbienite naredbi gi preskoknuva. Na kraj pechati kolku se izvrsheni, a kolku odbieni.
 *
 * Preveduvanje: gcc -Wall -o agent agent.c
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <fcntl.h>
#include <unistd.h>

#define URED     "/dev/robot"
#define MAX_POVT 10            /* najmnogu povtoruvanja na edna naredba */

int fd;
char sostojba[1024];

/* Ja zapishuva naredbata i ja chita sostojbata. Vrakja 1 ako e prifatena, 0 ako e odbiena. */
int isprati(char *naredba){
    int w, n;
    char *s;

    w = write(fd, naredba, strlen(naredba));
    n = read(fd, sostojba, sizeof(sostojba) - 1);
    if(n < 0)
        n = 0;
    sostojba[n] = '\0';

    s = strstr(sostojba, "status: ");
    if(w < 0 || s == NULL || strncmp(s, "status: OK", 10) != 0)
        return 0;
    return 1;
}

/* prichinata od redot "status:", bez noviot red */
char *prichina(){
    static char p[128];
    char *s = strstr(sostojba, "status: ");

    if(s == NULL)
        return "nema status";
    strncpy(p, s + 8, sizeof(p) - 1);
    p[sizeof(p) - 1] = '\0';
    p[strcspn(p, "\n")] = '\0';
    return p;
}

/* pozicijata na aktuatorot spored poslednata prochitana sostojba, -1 ako go nema */
int pozicija(char *ime){
    char red[64], *p = sostojba;
    int poz;

    while(*p != '\0'){
        char i[32];
        int dolzhina = strcspn(p, "\n");

        if(dolzhina < (int)sizeof(red)){
            strncpy(red, p, dolzhina);
            red[dolzhina] = '\0';
            if(sscanf(red, "%31s %d", i, &poz) == 2 && strcmp(i, ime) == 0)
                return poz;
        }
        p += dolzhina;
        if(*p == '\n')
            p++;
    }
    return -1;
}

int main(int argc, char *argv[]){
    FILE *plan;
    char naredba[128], kluch[128] = "", ime[32];
    int izvrsheni = 0, odbieni = 0, cel, chekori, ok;

    if(argc != 2){
        fprintf(stderr, "Upotreba: %s plan.txt\n", argv[0]);
        return 1;
    }
    plan = fopen(argv[1], "r");
    if(plan == NULL){
        fprintf(stderr, "Ne mozham da ja otvoram %s\n", argv[1]);
        return 1;
    }
    fd = open(URED, O_RDWR);
    if(fd == -1){
        fprintf(stderr, "Ne mozham da go otvoram %s\n", URED);
        return 1;
    }

    while(fgets(naredba, sizeof(naredba), plan) != NULL){
        naredba[strcspn(naredba, "\r\n")] = '\0';
        if(naredba[0] == '\0')
            continue;

        ok = isprati(naredba);
        chekori = 1;

        if(ok && strncmp(naredba, "KLUCH ", 6) == 0){
            /* kluchot se pameti, kje treba ako slednata naredba se povtoruva */
            strcpy(kluch, naredba);
            printf("agent: %s -> izvrshena\n", naredba);
            izvrsheni++;
            continue;
        }

        /* povtoruvaj dodeka aktuatorot ne stigne do celta */
        if(ok && sscanf(naredba, "%31s %d", ime, &cel) == 2){
            while(ok && pozicija(ime) != cel && chekori < MAX_POVT){
                if(kluch[0] != '\0')
                    ok = isprati(kluch);
                if(ok)
                    ok = isprati(naredba);
                chekori++;
            }
            if(ok && pozicija(ime) != cel)
                ok = 0;
        }
        kluch[0] = '\0';

        if(ok){
            printf("agent: %s -> izvrshena (%d chekori)\n", naredba, chekori);
            izvrsheni++;
        }else{
            printf("agent: %s -> odbiena: %s\n", naredba, prichina());
            odbieni++;
        }
    }

    printf("agent: %d izvrsheni, %d odbieni\n", izvrsheni, odbieni);

    /* krajnata sostojba na rakata, bez redot "status:" */
    cel = read(fd, sostojba, sizeof(sostojba) - 1);
    if(cel < 0)
        cel = 0;
    sostojba[cel] = '\0';
    if(strstr(sostojba, "status: ") != NULL)
        *strstr(sostojba, "status: ") = '\0';
    printf("%s", sostojba);

    fclose(plan);
    close(fd);
    return 0;
}
