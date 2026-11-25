#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <string.h>
#include <sys/ipc.h>
#include <sys/shm.h>
#include <sys/wait.h>
#include <unistd.h>

#define mem_size 1024

/*
 * Lab 3, Zadacha 1: lichen asistent so tri tipa procesi preku shared memory.
 *
 *   ./Z1 1 <kluc>              sekretar  (chita zadachi od tastatura)
 *   ./Z1 2 <kluc>              dispecher (gi prezema zadachite, startuva agenti)
 *   ./Z1 3 <tip> "<argument>"  agent-izvrshitel (go startuva samo dispecherot)
 *
 * Memorijata: 8 slota x 128 bajti.
 *   bajt 0   = signal (0 prazen, 1 ima zadacha)
 *   bajt 1   = tip na zadacha (1 read, 2 write, 3 calendar, 4 exit)
 *   bajt 2.. = argument (string)
 */

int main(int argc, char *argv[]){
    if(argc < 3){
        printf("Nevaliden broj na argumenti! Nachin na povikuvanje: ./Z1 <tip_proces> <kluc>\n");
        return 1;
    }

    int tip = atoi(argv[1]);
    srand(getpid());

    /* ---------------- AGENT-IZVRSHITEL ----------------
     * ne ja dopira memorijata, se shto mu treba e vo argumentite */
    if(tip == 3){
        if(argc != 4){
            printf("Agentot se startuva kako: ./Z1 3 <tip> <argument>\n");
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
                FILE *file2 = fopen(cel, "a");       /* "a" = dodavanje na kraj, "w" bi ja izbrishal */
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
        printf("Nevaliden broj na argumenti! Nachin na povikuvanje: ./Z1 <tip_proces> <kluc>\n");
        return 1;
    }

    key_t kluc = atoi(argv[2]);
    int memID = shmget(kluc, mem_size, 0666 | IPC_CREAT);
    if(memID == -1){
        printf("Memorijata NE e kreirana: Greshka!\n");
        return 1;
    }

    char *dmem = (char*)shmat(memID, NULL, 0);
    if(dmem == (char*) -1){
        printf("Pointerot ne uspea da ja pristapi memorijata: Greshka!\n");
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
        shmdt(dmem);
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
                    execl("./Z1", "./Z1", "3", tip_str, arg, (char*)NULL);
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

    shmdt(dmem);
    shmctl(memID, IPC_RMID, NULL);
    printf("Dispecher: kraj, memorijata e oslobodena\n");
    return 0;
}
