#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>
#include <sys/wait.h>

/*
 * Lab 4: obrabotka na narachki so tri procesi povrzani so pipe (P1 | P2 | P3),
 * a potvrdite od P3 se vrakjaat do P1 preku tret pipe.
 *
 *   ./Z1 0 naracki.txt zaliha.txt     glaven proces (gi kreira pipe-ovite i P1, P2, P3)
 *   ./Z1 1|2|3 naracki.txt zaliha.txt P1, P2, P3 (gi startuva glavniot proces so exec)
 *
 *   pipe A: P1 -> P2   narachki
 *   pipe B: P2 -> P3   narachki vo paketi od najmnogu 8
 *   pipe C: P3 -> P1   potvrdi "OK <id>" / "NEMA <id>"
 *
 * Standardniot izlez na sekoj proces e pipe, pa porakite za korisnikot
 * se pechatat na stderr (toj ostanuva na ekranot).
 */

#define MAX 100
#define BAFER 8

struct naracka {
    int id;
    char kupuvach[64];
    int id_artikl;
    char ime[64];
    int kolichina;
    char datum[16];
    int status;            /* 0 chekame potvrda, 1 OK, 2 NEMA, 3 datum vo idnina */
};

struct artikl {
    int id;
    char ime[64];
    int kolichina;
};

/* "dd/mm/YYYY" -> YYYYmmdd, za da mozhe datumite da se sporeduvaat kako broevi */
int datum_broj(char *datum){
    int d, m, g;
    sscanf(datum, "%d/%d/%d", &d, &m, &g);
    return g * 10000 + m * 100 + d;
}

int denes(){
    time_t t = time(NULL);
    struct tm *lt = localtime(&t);
    return (lt->tm_year + 1900) * 10000 + (lt->tm_mon + 1) * 100 + lt->tm_mday;
}

/* ja prezapishuva naracki.txt so narachkite za koi seushte nema potvrda */
int zapishi_ostanati(char *ime_dat, struct naracka *n, int broj){
    FILE *f = fopen(ime_dat, "w");
    if(f == NULL){
        fprintf(stderr, "P1: ne mozham da ja otvoram %s\n", ime_dat);
        exit(1);
    }
    int ostanati = 0;
    for(int i = 0; i < broj; i++){
        if(n[i].status == 0){
            fprintf(f, "%d %s %d %s %d %s\n", n[i].id, n[i].kupuvach, n[i].id_artikl,
                    n[i].ime, n[i].kolichina, n[i].datum);
            ostanati++;
        }
    }
    fclose(f);
    return ostanati;
}

void dodaj_vo_odbieni(struct naracka *n){
    FILE *f = fopen("odbieni.txt", "a");
    if(f == NULL){
        fprintf(stderr, "P1: ne mozham da ja otvoram odbieni.txt\n");
        exit(1);
    }
    fprintf(f, "%d %s %d %s %d %s\n", n->id, n->kupuvach, n->id_artikl, n->ime, n->kolichina, n->datum);
    fclose(f);
}

void proces1(char *naracki_dat){
    struct naracka n[MAX];
    int broj = 0;

    FILE *f = fopen(naracki_dat, "r");
    if(f == NULL){
        fprintf(stderr, "P1: ne mozham da ja otvoram %s\n", naracki_dat);
        exit(1);
    }
    while(broj < MAX && fscanf(f, "%d %63s %d %63s %d %15s", &n[broj].id, n[broj].kupuvach,
                               &n[broj].id_artikl, n[broj].ime, &n[broj].kolichina, n[broj].datum) == 6){
        n[broj].status = 0;
        broj++;
    }
    fclose(f);

    /* narachkite so datum vo idnina se otfrlaat vednash, ostanatite odat kon P2 */
    int dnes = denes();
    for(int i = 0; i < broj; i++){
        if(datum_broj(n[i].datum) > dnes){
            fprintf(stderr, "P1: naracka %d ima datum vo idnina (%s), otfrlena\n", n[i].id, n[i].datum);
            n[i].status = 3;
            dodaj_vo_odbieni(&n[i]);
        } else {
            printf("%d %s %d %s %d %s\n", n[i].id, n[i].kupuvach, n[i].id_artikl,
                   n[i].ime, n[i].kolichina, n[i].datum);
        }
    }
    zapishi_ostanati(naracki_dat, n, broj);

    /* go zatvorame izlezot za P2 da dobie kraj na vlez (EOF) */
    fflush(stdout);
    close(1);

    /* potvrdite od P3: narachkata se brishe od naracki.txt duri koga kje stigne potvrdata */
    char tip[8];
    int id;
    while(scanf("%7s %d", tip, &id) == 2){
        for(int i = 0; i < broj; i++){
            if(n[i].id == id && n[i].status == 0){
                if(strcmp(tip, "OK") == 0){
                    n[i].status = 1;
                } else {
                    n[i].status = 2;
                    dodaj_vo_odbieni(&n[i]);
                }
                zapishi_ostanati(naracki_dat, n, broj);
                break;
            }
        }
    }

    int ostanati = zapishi_ostanati(naracki_dat, n, broj);
    fprintf(stderr, "P1: vo %s ostanuvaat %d naracki\n", naracki_dat, ostanati);
}

void isprati_paket(char bafer[][256], int broj){
    fprintf(stderr, "P2: isprakjam paket od %d naracki\n", broj);
    for(int i = 0; i < broj; i++){
        printf("%s", bafer[i]);
    }
    fflush(stdout);
}

void proces2(){
    char bafer[BAFER][256];
    int vo_bafer = 0;
    char linija[256];

    while(fgets(linija, sizeof(linija), stdin) != NULL){
        strcpy(bafer[vo_bafer], linija);
        vo_bafer++;
        if(vo_bafer == BAFER){
            isprati_paket(bafer, vo_bafer);
            vo_bafer = 0;
        }
    }
    /* ostatokot (pomalku od 8) na kraj */
    if(vo_bafer > 0){
        isprati_paket(bafer, vo_bafer);
    }
}

void proces3(char *zaliha_dat){
    struct artikl a[MAX];
    int broj = 0;

    FILE *f = fopen(zaliha_dat, "r");
    if(f == NULL){
        fprintf(stderr, "P3: ne mozham da ja otvoram %s\n", zaliha_dat);
        exit(1);
    }
    while(broj < MAX && fscanf(f, "%d %63s %d", &a[broj].id, a[broj].ime, &a[broj].kolichina) == 3){
        broj++;
    }
    fclose(f);

    struct naracka n;
    while(scanf("%d %63s %d %63s %d %15s", &n.id, n.kupuvach, &n.id_artikl, n.ime, &n.kolichina, n.datum) == 6){
        int najden = -1;
        for(int i = 0; i < broj; i++){
            if(a[i].id == n.id_artikl && strcmp(a[i].ime, n.ime) == 0){
                najden = i;
                break;
            }
        }

        if(najden == -1){
            fprintf(stderr, "P3: naracka %d: artiklot %d %s go nema vo zalihata\n", n.id, n.id_artikl, n.ime);
            printf("NEMA %d\n", n.id);
        } else if(a[najden].kolichina < n.kolichina){
            fprintf(stderr, "P3: naracka %d: nedovolna zaliha za %s (ima %d, se baraat %d)\n",
                    n.id, n.ime, a[najden].kolichina, n.kolichina);
            printf("NEMA %d\n", n.id);
        } else {
            a[najden].kolichina -= n.kolichina;
            fprintf(stderr, "P3: naracka %d (%d x %s) e obrabotena, zapochnuva podgotovka\n",
                    n.id, n.kolichina, n.ime);
            printf("OK %d\n", n.id);
        }
        fflush(stdout);    /* potvrdata da stigne do P1 vednash */
    }

    /* namalenata zaliha se zapishuva nazad */
    f = fopen(zaliha_dat, "w");
    if(f == NULL){
        fprintf(stderr, "P3: ne mozham da ja zapisham %s\n", zaliha_dat);
        exit(1);
    }
    for(int i = 0; i < broj; i++){
        fprintf(f, "%d %s %d\n", a[i].id, a[i].ime, a[i].kolichina);
    }
    fclose(f);
}

int main(int argc, char *argv[]){
    if(argc != 4){
        printf("Nachin na povikuvanje: ./Z1 0 naracki.txt zaliha.txt\n");
        return 1;
    }

    int tip = atoi(argv[1]);

    if(tip == 1){
        proces1(argv[2]);
    } else if(tip == 2){
        proces2();
    } else if(tip == 3){
        proces3(argv[3]);
    } else if(tip == 0){
        int pA[2], pB[2], pC[2];
        if(pipe(pA) == -1 || pipe(pB) == -1 || pipe(pC) == -1){
            printf("Neuspeshno kreiranje na pipe\n");
            return 1;
        }

        for(int i = 1; i <= 3; i++){
            pid_t pid = fork();
            if(pid == -1){
                printf("Neuspeshen fork\n");
                return 1;
            }
            if(pid == 0){
                /* stdin i stdout na detето se prenasochuvaat kon negovite pipe-ovi */
                if(i == 1){
                    dup2(pC[0], 0);    /* P1 chita potvrdi od P3 */
                    dup2(pA[1], 1);    /* P1 pishuva narachki do P2 */
                } else if(i == 2){
                    dup2(pA[0], 0);
                    dup2(pB[1], 1);
                } else {
                    dup2(pB[0], 0);
                    dup2(pC[1], 1);
                }
                /* site originalni krajevi se zatvoraat, inaku nikoj nema da dobie EOF */
                close(pA[0]); close(pA[1]);
                close(pB[0]); close(pB[1]);
                close(pC[0]); close(pC[1]);

                char tip_str[2];
                sprintf(tip_str, "%d", i);
                execl(argv[0], argv[0], tip_str, argv[2], argv[3], NULL);
                fprintf(stderr, "Neuspeshen exec\n");
                exit(1);
            }
        }

        close(pA[0]); close(pA[1]);
        close(pB[0]); close(pB[1]);
        close(pC[0]); close(pC[1]);
        for(int i = 0; i < 3; i++){
            wait(NULL);
        }
    } else {
        printf("Nevaliden tip na proces: %d\n", tip);
        return 1;
    }

    return 0;
}
