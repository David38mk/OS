/*
 * Lab 5 (2026/27), Zadacha so bonusite 2-5: modul "robot" - /dev/robot (major 60)
 *
 * Osnovnata zadacha e vo Z1.c. Ovde se dodadeni:
 *
 *   BONUS2  STOP     go prazni redot i gi odbiva site naredbi dodeka ne se zapishe kluchot
 *           DOMA     sekoj aktuator se pomestuva najmnogu za 30 kon 0 (ne bara kluch)
 *   BONUS3  naredbite se stavaat vo kruzhen bafer od 16 naredbi; so sekoe chitanje
 *           se izvrshuva najstarata, pa se vrakja sostojbata. Poln bafer: write vrakja -1.
 *           Dali naredbata e odbiena se gleda vo "status:" otkako kje se izvrshi.
 *   BONUS4  DNEVNIK  slednoto chitanje gi vrakja poslednite 10 nastani namesto sostojbata
 *   BONUS5  chuvar: ako od poslednata naredba pominale povekje od 5 sekundi, a rakata
 *           ne e vo pozicija 0, slednata naredba se odbiva i rakata se pomestuva kon 0
 *
 * STOP, DNEVNIK i kluchot shto go prekinuva stopiranjeto se izvrshuvaat vednash,
 * ne odat vo redot.
 */
#include <linux/module.h>
#include <linux/init.h>
#include <linux/kernel.h>
#include <linux/fs.h>
#include <linux/string.h>
#include <linux/uaccess.h>
#include <linux/timekeeping.h>     /* ktime_get_seconds */

#define MAJOR_BROJ 60
#define IME_URED   "robot"
#define KLUCH      "operator2027"
#define CHEKOR     30

MODULE_AUTHOR("OS 2026/27");
MODULE_DESCRIPTION("Lab 5: robotska raka so bonusi");
MODULE_LICENSE("GPL");

/* ---------- definiranje na promenlivi ---------- */
#define BROJ_AKT 4
#define DOLZHINA 64            /* najdolga naredba */
#define RED      16            /* naredbi vo redot */
#define NASTANI  10            /* nastani vo dnevnikot */
#define CHUVAR   5             /* sekundi bez naredba */

struct aktuator {
    char ime[16];
    int poz;
    int max;
};

static struct aktuator akt[BROJ_AKT] = {
    { "baza",    0, 180 },
    { "rame",    0,  90 },
    { "lakot",   0, 135 },
    { "fakjach", 0, 100 },
};

static int otkluchen;
static char status[96];

static char red[RED][DOLZHINA];        /* kruzhen bafer so naredbi */
static int red_r, red_w, red_n;

static char dnevnik[NASTANI][100];      /* kruzhen bafer so nastani */
static int dn_w, dn_n;
static int pokazhi_dnevnik;

static int stopirana;
static time64_t posledna;              /* vreme na poslednata naredba, 0 = nemalo */

static char izlez[1024];               /* golem e, pa ne e na stekot */
/* ----------------------------------------------- */

static void nastan(const char *tip, const char *naredba)
{
    char *n = dnevnik[dn_w];

    /* shirinite se ogranicheni za nastanot da sobere vo 100 znaci */
    if (naredba[0] == '\0')
        snprintf(n, sizeof(dnevnik[0]), "%.8s", tip);
    else if (strcmp(status, "OK") == 0)
        snprintf(n, sizeof(dnevnik[0]), "%.8s %.60s", tip, naredba);
    else
        snprintf(n, sizeof(dnevnik[0]), "%.8s %.26s: %.60s", tip, naredba, status);
    dn_w = (dn_w + 1) % NASTANI;
    if (dn_n < NASTANI)
        dn_n++;
}

static int e_doma(void)
{
    int i;

    for (i = 0; i < BROJ_AKT; i++)
        if (akt[i].poz != 0)
            return 0;
    return 1;
}

static void doma(void)
{
    int i;

    for (i = 0; i < BROJ_AKT; i++)
        akt[i].poz = akt[i].poz > CHEKOR ? akt[i].poz - CHEKOR : 0;
}

/* Ja izvrshuva naredbata. Vrakja 0 ako e prifatena, -1 ako e odbiena; go postavuva status. */
static int izvrshi(const char *naredba)
{
    char ime[32];
    int poz, nova, i, imal_kluch;

    imal_kluch = otkluchen;
    otkluchen = 0;

    if (strncmp(naredba, "KLUCH ", 6) == 0) {
        if (strcmp(naredba + 6, KLUCH) != 0) {
            strcpy(status, "pogreshen kluch");
            return -1;
        }
        otkluchen = 1;
        strcpy(status, "OK");
        return 0;
    }
    if (strcmp(naredba, "DOMA") == 0) {
        doma();
        strcpy(status, "OK");
        return 0;
    }
    if (sscanf(naredba, "%31s %d", ime, &poz) != 2) {
        strcpy(status, "nevalidna naredba");
        return -1;
    }
    for (i = 0; i < BROJ_AKT; i++)
        if (strcmp(akt[i].ime, ime) == 0)
            break;
    if (i == BROJ_AKT) {
        snprintf(status, sizeof(status), "nepoznat aktuator %s", ime);
        return -1;
    }
    if (poz < 0 || poz > akt[i].max) {
        snprintf(status, sizeof(status), "pozicijata %d e nadvor od granicite na %s (0-%d)",
                 poz, ime, akt[i].max);
        return -1;
    }
    nova = poz;
    if (nova > akt[i].poz + CHEKOR)
        nova = akt[i].poz + CHEKOR;
    if (nova < akt[i].poz - CHEKOR)
        nova = akt[i].poz - CHEKOR;
    if (i == 0 && nova > 90 && !imal_kluch) {
        strcpy(status, "baza nad 90 bara kluch");
        return -1;
    }
    akt[i].poz = nova;
    strcpy(status, "OK");
    return 0;
}

static int my_open(struct inode *inode, struct file *filep)
{
    return 0;
}

static int my_release(struct inode *inode, struct file *filep)
{
    return 0;
}

static ssize_t my_read(struct file *filep, char __user *buff, size_t count, loff_t *offp)
{
    int len = 0, i;

    if (pokazhi_dnevnik) {
        /* BONUS4: nastanite od najstariot kon najnoviot, bez da se izvrshi naredba */
        pokazhi_dnevnik = 0;
        for (i = 0; i < dn_n; i++)
            len += snprintf(izlez + len, sizeof(izlez) - len, "%s\n",
                            dnevnik[(dn_w - dn_n + i + NASTANI) % NASTANI]);
    } else {
        /* BONUS3: najstarata naredba od redot */
        if (red_n > 0) {
            const char *naredba = red[red_r];

            red_r = (red_r + 1) % RED;
            red_n--;
            if (izvrshi(naredba) == 0)
                nastan("OK", naredba);
            else
                nastan("ODBIENA", naredba);
        }
        for (i = 0; i < BROJ_AKT; i++)
            len += snprintf(izlez + len, sizeof(izlez) - len, "%s %d\n", akt[i].ime, akt[i].poz);
        len += snprintf(izlez + len, sizeof(izlez) - len, "status: %s\n", status);
    }

    if (count < len)
        len = count;
    if (copy_to_user(buff, izlez, len))
        return -1;
    return len;
}

static ssize_t my_write(struct file *filep, const char __user *buff, size_t count, loff_t *offp)
{
    char naredba[DOLZHINA];
    int len;
    time64_t sega = ktime_get_seconds();

    if (count >= sizeof(naredba)) {
        strcpy(status, "predolga naredba");
        return -1;
    }
    if (copy_from_user(naredba, buff, count))
        return -1;
    naredba[count] = '\0';
    len = count;
    while (len > 0 && (naredba[len - 1] == '\n' || naredba[len - 1] == ' '))
        naredba[--len] = '\0';

    /* BONUS4 */
    if (strcmp(naredba, "DNEVNIK") == 0) {
        pokazhi_dnevnik = 1;
        return count;
    }

    /* BONUS2: STOP vazhi vednash i go prazni redot */
    if (strcmp(naredba, "STOP") == 0) {
        stopirana = 1;
        otkluchen = 0;
        red_r = red_w = red_n = 0;
        strcpy(status, "rakata e stopirana");
        nastan("STOP", "");
        return count;
    }
    if (stopirana) {
        if (strcmp(naredba, "KLUCH " KLUCH) == 0) {
            stopirana = 0;
            posledna = sega;
            strcpy(status, "OK");
            nastan("OK", naredba);
            return count;
        }
        strcpy(status, "rakata e stopirana");
        nastan("ODBIENA", naredba);
        return -1;
    }

    /* BONUS5: modelot se zaglavil, rakata si odi doma namesto da ja izvrshi naredbata */
    if (posledna != 0 && sega - posledna > CHUVAR && !e_doma()) {
        doma();
        posledna = sega;
        strcpy(status, "chuvar: nema naredba 5 sekundi, rakata se vrakja kon 0");
        nastan("ODBIENA", naredba);
        return -1;
    }
    posledna = sega;

    /* BONUS3: vo redot */
    if (red_n == RED) {
        strcpy(status, "redot e poln");
        nastan("ODBIENA", naredba);
        return -1;
    }
    strcpy(red[red_w], naredba);
    red_w = (red_w + 1) % RED;
    red_n++;
    return count;
}

static const struct file_operations my_fops = {
    .owner   = THIS_MODULE,
    .open    = my_open,
    .release = my_release,
    .read    = my_read,
    .write   = my_write,
};

static int __init r_init(void)
{
    int i;

    if (register_chrdev(MAJOR_BROJ, IME_URED, &my_fops)) {
        printk(KERN_ERR "robot: ne mozhe da se registrira major %d\n", MAJOR_BROJ);
        return -EBUSY;
    }
    /* inicijalizacija na promenlivi */
    for (i = 0; i < BROJ_AKT; i++)
        akt[i].poz = 0;
    otkluchen = stopirana = pokazhi_dnevnik = 0;
    red_r = red_w = red_n = 0;
    dn_w = dn_n = 0;
    posledna = 0;
    strcpy(status, "OK");

    printk(KERN_INFO "robot: modulot e vkluchen\n");
    return 0;
}

static void __exit r_cleanup(void)
{
    unregister_chrdev(MAJOR_BROJ, IME_URED);
    printk(KERN_INFO "robot: modulot e iskluchen\n");
}

module_init(r_init);
module_exit(r_cleanup);
