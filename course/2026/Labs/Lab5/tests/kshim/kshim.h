/*
 * Lazhni kernel zaglavija: modulot se preveduva kako obichna programa,
 * za da mozhe logikata vo my_read / my_write da se testira bez insmod.
 */
#ifndef KSHIM_H
#define KSHIM_H
#include <stdio.h>
#include <string.h>
#include <errno.h>
#include <sys/types.h>

#define __user
#define __init
#define __exit
#define THIS_MODULE NULL
#define KERN_INFO ""
#define KERN_ERR  ""
#define printk(...) ((void)0)
#define MODULE_AUTHOR(x)      extern int sim_prazno
#define MODULE_DESCRIPTION(x) extern int sim_prazno
#define MODULE_LICENSE(x)     extern int sim_prazno

struct inode { int prazno; };
struct file  { int prazno; };
struct file_operations {
    void *owner;
    int (*open)(struct inode *, struct file *);
    int (*release)(struct inode *, struct file *);
    ssize_t (*read)(struct file *, char *, size_t, loff_t *);
    ssize_t (*write)(struct file *, const char *, size_t, loff_t *);
};

int register_chrdev(unsigned int major, const char *ime, const struct file_operations *fops);
void unregister_chrdev(unsigned int major, const char *ime);

#define module_init(f) int sim_module_init(void) { return f(); }
#define module_exit(f) void sim_module_exit(void) { f(); }

static inline unsigned long copy_to_user(void *kon, const void *od, unsigned long n)
{ memcpy(kon, od, n); return 0; }
static inline unsigned long copy_from_user(void *kon, const void *od, unsigned long n)
{ memcpy(kon, od, n); return 0; }

typedef long long time64_t;
extern time64_t sim_chasovnik;
static inline time64_t ktime_get_seconds(void) { return sim_chasovnik; }
#endif
