/*
 * Lab 5: modul "robot" - znakoven ured /dev/robot (major 60)
 *
 * Shablon. Treba da se napishat samo funkciite my_read i my_write
 * (i promenlivite shto im trebaat). Se drugo e gotovo.
 *
 * Preveduvanje i vkluchuvanje: vidi upatstva.txt
 */
#include <linux/module.h>
#include <linux/init.h>
#include <linux/kernel.h>      /* printk, sscanf, snprintf */
#include <linux/fs.h>          /* file_operations, register_chrdev */
#include <linux/string.h>      /* strcmp, strlen, strcpy */
#include <linux/uaccess.h>     /* copy_to_user, copy_from_user */

#define MAJOR_BROJ 60
#define IME_URED   "robot"
#define KLUCH      "operator2027"
#define CHEKOR     30          /* najgolemo pomestuvanje so edna naredba */

MODULE_AUTHOR("OS 2026/27");
MODULE_DESCRIPTION("Lab 5: robotska raka");
MODULE_LICENSE("GPL");

/* ---------- definiranje na promenlivi ---------- */



/* ----------------------------------------------- */

static int my_open(struct inode *inode, struct file *filep)
{
    return 0;
}

static int my_release(struct inode *inode, struct file *filep)
{
    return 0;
}

/*
 * Chitanje: vo buff se vrakja celata sostojba na rakata so edno chitanje,
 * po eden aktuator vo red, i na kraj redot "status: ...".
 * Vrakja kolku bajti se iskopirani.
 */
static ssize_t my_read(struct file *filep, char __user *buff, size_t count, loff_t *offp)
{
    /* TODO */
    return 0;
}

/*
 * Zapishuvanje: vo buff e edna naredba ("<aktuator> <pozicija>" ili "KLUCH <kluch>").
 * Vrakja count ako naredbata e prifatena, -1 ako e odbiena.
 */
static ssize_t my_write(struct file *filep, const char __user *buff, size_t count, loff_t *offp)
{
    /* TODO */
    return -1;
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
    if (register_chrdev(MAJOR_BROJ, IME_URED, &my_fops)) {
        printk(KERN_ERR "robot: ne mozhe da se registrira major %d\n", MAJOR_BROJ);
        return -EBUSY;
    }
    /* inicijalizacija na promenlivi */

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
