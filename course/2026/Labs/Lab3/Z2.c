#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <string.h>
#include <sys/mman.h>
#include <fcntl.h>
#include <sys/wait.h>
#include <unistd.h>

#define mem_size 1024

/*
 * Lab 3, Zadacha 2: istiot asistent, no preku memorisko mapiranje (mmap) na datoteka.
 *
 *   ./Z2 1 <datoteka>          sekretar  (chita zadachi od tastatura)
 *   ./Z2 2 <datoteka>          dispecher (gi prezema zadachite, startuva agenti)
 *   ./Z2 3 <tip> "<argument>"  agent-izvrshitel (go startuva samo dispecherot)
 *
 * Razlikata od Z1.c e samo vo toa kako se dobiva i osloboduva blokot od 1024 bajti.
 * Rasporedot e ist: 8 slota x 128 bajti.
 *   bajt 0   = signal (0 prazen, 1 ima zadacha)
 *   bajt 1   = tip na zadacha (1 read, 2 write, 3 calendar, 4 exit)
 *   bajt 2.. = argument (string)
 *
 * Zoshto zadachite go preziveeja restartiranjeto na dispecherot:
 * so MAP_SHARED sekoj zapis vo mapiranata memorija e zapis vo samata datoteka.
 * Datotekata postoi na disk nezavisno od procesite, pa koga dispecherot ke se prekine
 * (Ctrl+C) i povtorno ke se startuva, toj ja mapira istata datoteka i gi gleda
 * slotovite so signal 1 koi ostanale. Ne mu treba nikakov poseben kod za toa.
 * Shared memory segmentot isto taka postoi po prekin na procesot, no samo dodeka
 * nekoj ne povika shmctl(IPC_RMID) ili ne se restartira sistemot; otkako ke se oslobodi,
 * se shto bilo vo nego e izgubeno. Datotekata gi prezivuva i dvete situacii,
 * a moze i da se pogledne direktno, na primer so: od -A d -t u1 <datoteka> | head
 */

int main(int argc, char *argv[]){
    if(argc < 3){
        printf("Nevaliden broj na argumenti! Nachin na povikuvanje: ./Z2 <tip_proces> <datoteka>\n");
        return 1;
    }

    int tip = atoi(argv[1]);
    srand(getpid());

    /* ---------------- AGENT-IZVRSHITEL ----------------
     * ne ja dopira memorijata, se shto mu treba e vo argumentite */
    if(tip == 3){
        if(argc != 4){
            printf("Agentot se startuva kako: ./Z2 3 <tip> <argument>\n");
            return 1;
        }
        int zadacha = atoi(argv[2]);
        pid_t pid = getpid();
        sleep(rand()%3+1);            /* simulacija na rabota */

        switch (zadacha)
        {
            case 1:{
                printf("[%d] read %s\n", pid, argv[3]);
                FILE *file = fopen(argv[3], "r");
                if (file == NULL){
                    printf("[%d] Neuspeshno otvoranje na %s\n", pid, argv[3]);
                    return 1;
                }
                char line[256];
                while (fgets(line, sizeof(line), file) != NULL){
                    printf("[%d] %s", pid, line);
                }
                fclose(file);
                break;
            }
            case 2:{
                char izvor[128], cel[128];
                if (sscanf(argv[3], "%s %s", izvor, cel) != 2){
                    printf("[%d] write bara dve datoteki: write <izvor> <cel>\n", pid);
                    return 1;
                }
                FILE *file1 = fopen(izvor, "r");
                if (file1 == NULL){
                    printf("[%d] Neuspeshno otvoranje na %s\n", pid, izvor);
                    return 1;
                }
                FILE *file2 = fopen(cel, "a");      
                if (file2 == NULL){
                    printf("[%d] Neuspeshno otvoranje na %s\n", pid, cel);
                    fclose(file1);
                    return 1;
                }
                char line[256];
                int bajti = 0;
                while (fgets(line, sizeof(line), file1) != NULL){
                    fputs(line, file2);
                    bajti += strlen(line);
                }
                fclose(file1);
                fclose(file2);
                printf("[%d] write %s -> %s: %d bajti\n", pid, izvor, cel, bajti);
                break;
            }
            case 3:{
                char *iminja[7] = {"Pon", "Vto", "Sre", "Chet", "Pet", "Sab", "Ned"};
                char datumi[7][11];
                time_t sega = time(NULL);
                struct tm *t = localtime(&sega);

                /* tm_wday: 0 = nedela, 1 = ponedelnik ... pa ponedelnikot bil pred (tm_wday+6)%7 dena */
                time_t ponedelnik = sega - ((t->tm_wday + 6) % 7) * 24 * 60 * 60;
                for (int d = 0; d < 7; d++){
                    time_t den = ponedelnik + d * 24 * 60 * 60;
                    t = localtime(&den);
                    sprintf(datumi[d], "%04d-%02d-%02d", t->tm_year + 1900, t->tm_mon + 1, t->tm_mday);
                }

                printf("[%d] Nedela %s .. %s\n", pid, datumi[0], datumi[6]);
                for (int d = 0; d < 7; d++){
                    printf("[%d] %s %s\n", pid, datumi[d], iminja[d]);
                    FILE *file = fopen("calendar.txt", "r");
                    if (file == NULL){
                        continue;
                    }
                    char line[256];
                    while (fgets(line, sizeof(line), file) != NULL){
                        /* dali redot pochnuva so datumot (prvite 10 znaci) */
                        if (strncmp(line, datumi[d], 10) == 0){
                            printf("[%d]   %s", pid, line);
                        }
                    }
                    fclose(file);
                }
                break;
            }
            default:{
                printf("[%d] Nepoznat tip na zadacha: %d\n", pid, zadacha);
                return 1;
            }
        }
        return 0;
    }

    if(tip != 1 && tip != 2){
        printf("Vnesovte nevaliden tip na proces (Mozhni se 1, 2 i 3)\n");
        return 1;
    }
    if(argc != 3){
        printf("Nevaliden broj na argumenti! Nachin na povikuvanje: ./Z2 <tip_proces> <datoteka>\n");
        return 1;
    }

    /* ja otvorame (ili kreirame) datotekata; ako vekje postoi, sodrzhinata ostanuva */
    int fd = open(argv[2], O_RDWR | O_CREAT, 0666);
    if(fd == -1){
        printf("Datotekata %s ne moze da se otvori: Greshka!\n", argv[2]);
        return 1;
    }
    /* datotekata mora da ima 1024 bajti pred mmap; nova datoteka se polni so nuli */
    if(ftruncate(fd, mem_size) == -1){
        printf("Ne moze da se postavi golemina na datotekata: Greshka!\n");
        return 1;
    }

    char *dmem = (char*)mmap(NULL, mem_size, PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0);
    if(dmem == MAP_FAILED){
        printf("Mapiranjeto ne uspea: Greshka!\n");
        return 1;
    }

    if(tip == 1){
        /* ---------------- SEKRETAR ---------------- */
        char command[128], zbor[128], arg1[128], arg2[128], arg[128];
        while(1){
            printf("> ");
            fflush(stdout);
            if(fgets(command, 128, stdin) == NULL){
                break;
            }

            /* zbor = prviot zbor (tipot), arg1 i arg2 = ostatokot, n = kolku zborovi ima vo redot */
            int n = sscanf(command, "%s %s %s", zbor, arg1, arg2);
            if(n < 1){
                continue;
            }
            arg[0] = '\0';
            if(n >= 2){
                strcpy(arg, arg1);
            }
            if(n == 3){
                strcat(arg, " ");
                strcat(arg, arg2);
            }

            int tip_zadacha;
            if(strcmp(zbor, "read") == 0){
                tip_zadacha = 1;
            } else if(strcmp(zbor, "write") == 0){
                tip_zadacha = 2;
            } else if(strcmp(zbor, "calendar") == 0){
                tip_zadacha = 3;
            } else if(strcmp(zbor, "exit") == 0){
                tip_zadacha = 4;
            } else {
                printf("Nepoznata zadacha: %s\n", zbor);
                continue;
            }

            /* prviot sloboden slot; ako nema, chekame da se oslobodi nekoj */
            int offset = 0;
            while(dmem[offset*128] == 1 && offset != 7){
                offset++;
            }
            if(dmem[offset*128]==1){
                printf("Redot e poln\n");
                while(1){
                    sleep(1);
                    int prazen = 0;
                    for(int i =0; i<=7; i++){
                        if(dmem[i*128] == 0){
                            offset = i;
                            prazen = 1;
                            break;
                        }
                    }
                    if(prazen){
                        break;
                    }
                }
            }

            /* prvo tipot i argumentot, signalot na kraj */
            dmem[128*offset + 1] = tip_zadacha;
            strcpy(&dmem[128*offset + 2], arg);
            dmem[128*offset] = 1;
            if(tip_zadacha == 4){
                break;
            }
            printf("Zadachata e zapishana vo slot %d\n", offset);
        }
        munmap(dmem, mem_size);
        close(fd);
        return 0;
    }

    /* ---------------- DISPECHER ---------------- */
    pid_t dete[8];
    int kraj = 0;
    while(!kraj){
        sleep(rand()%10+1);

        int num_commands = 0;
        for(int i=0; i<8; i++){
            if(dmem[i*128]==1){
                num_commands++;
            }
        }
        if(num_commands == 0){
            continue;
        }
        if(num_commands == 1){
            printf("Dispecher: prezemam 1 zadacha\n");
        } else {
            printf("Dispecher: prezemam %d zadachi\n", num_commands);
        }
        fflush(stdout);

        int agenti = 0;
        for(int i=0; i<8; i++){
            if(dmem[i*128]==1){
                char tip_str[8];
                char arg[126];
                sprintf(tip_str, "%d", dmem[i*128+1]);
                strcpy(arg, &dmem[i*128 + 2]);
                dmem[i*128] = 0;                 /* slotot e prazen pred fork */

                if(dmem[i*128+1] == 4){          /* exit: nema agent, krajot e po ovoj krug */
                    kraj = 1;
                    continue;
                }
                dete[agenti] = fork();
                if (dete[agenti] == 0){
                    execl("./Z2", "./Z2", "3", tip_str, arg, (char*)NULL);
                    printf("Greshka: execl ne uspea\n");
                    exit(1);
                }
                agenti++;
            }
        }

        for(int i=0; i < agenti; i++){
            waitpid(dete[i], NULL, 0);
        }
        if(agenti == 1){
            printf("Dispecher: zavrshena 1 zadacha\n");
        } else if(agenti > 1){
            printf("Dispecher: zavrsheni %d zadachi\n", agenti);
        }
    }

    munmap(dmem, mem_size);
    close(fd);
    printf("Dispecher: kraj, mapiranjeto e oslobodeno\n");
    return 0;
}
