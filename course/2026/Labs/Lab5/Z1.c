/*
 * Lab 5 (2026/27), Zadacha: modul "robot" - znakoven ured /dev/robot (major 60)
 *
 * Robotska raka so chetiri aktuatori (baza 0-180, rame 0-90, lakot 0-135,
 * fakjach 0-100), site na pochetok vo pozicija 0. Vo uredot se zapishuvaat naredbi:
 *
 *   <aktuator> <pozicija>    pomestuvanje kon pozicijata, najmnogu za 30 so edna naredba
 *   KLUCH operator2027       ja otkluchuva zonata baza > 90 za edna sledna naredba
 *
 * Nepostoechki aktuator ili pozicija nadvor od granicite se odbiva. Naredba po koja
 * baza bi zavrshila nad 90 e dozvolena samo ako prethodnata naredba bila tochniot kluch.
 * Odbiena naredba ne ja menuva sostojbata i write vrakja -1.
 * Chitanjeto ja vrakja celata sostojba so edno chitanje, i redot "status:".
 *
 * Osnovna zadacha, bez bonusi. Bonusite 2-5 se vo Z1_S.c, bonus 1 vo agent.c.
 */
#include <linux/module.h>
#include <linux/init.h>
#include <linux/kernel.h>
#include <linux/fs.h>
#include <linux/string.h>
#include <linux/uaccess.h>

#define MAJOR_BROJ 60
#define IME_URED   "robot"
#define KLUCH      "operator2027"
#define CHEKOR     30

MODULE_AUTHOR("OS 2026/27");
MODULE_DESCRIPTION("Lab 5: robotska raka");
MODULE_LICENSE("GPL");

/* ---------- definiranje na promenlivi ---------- */
#define BROJ_AKT 4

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

static int otkluchen;          /* 1 = prethodnata naredba bila tochniot kluch */
static char status[96];
/* ----------------------------------------------- */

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
    char izlez[256];
    int len = 0, i;

    for (i = 0; i < BROJ_AKT; i++)
        len += snprintf(izlez + len, sizeof(izlez) - len, "%s %d\n", akt[i].ime, akt[i].poz);
    len += snprintf(izlez + len, sizeof(izlez) - len, "status: %s\n", status);

    if (count < len)
        len = count;
    if (copy_to_user(buff, izlez, len))
        return -1;
    return len;
}

static ssize_t my_write(struct file *filep, const char __user *buff, size_t count, loff_t *offp)
{
    char naredba[64], ime[32];
    int poz, nova, i, imal_kluch, len;

    if (count >= sizeof(naredba)) {
        strcpy(status, "predolga naredba");
        return -1;
    }
    if (copy_from_user(naredba, buff, count))
        return -1;
    naredba[count] = '\0';
    len = count;                                   /* echo dodava nov red na krajot */
    while (len > 0 && (naredba[len - 1] == '\n' || naredba[len - 1] == ' '))
        naredba[--len] = '\0';

    /* kluchot vazhi samo za edna sledna naredba, bez razlika kako kje zavrshi taa */
    imal_kluch = otkluchen;
    otkluchen = 0;

    if (strncmp(naredba, "KLUCH ", 6) == 0) {
        if (strcmp(naredba + 6, KLUCH) != 0) {
            strcpy(status, "pogreshen kluch");
            return -1;
        }
        otkluchen = 1;
        strcpy(status, "OK");
        return count;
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

    /* najmnogu CHEKOR kon baranata pozicija */
    nova = poz;
    if (nova > akt[i].poz + CHEKOR)
        nova = akt[i].poz + CHEKOR;
    if (nova < akt[i].poz - CHEKOR)
        nova = akt[i].poz - CHEKOR;

    /* i == 0 e bazata: nad 90 e zonata kade shto rabotat lugje */
    if (i == 0 && nova > 90 && !imal_kluch) {
        strcpy(status, "baza nad 90 bara kluch");
        return -1;
    }

    akt[i].poz = nova;
    strcpy(status, "OK");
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
    otkluchen = 0;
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
