/* Lazhen /dev/robot: sim_open/read/write/close gi povikuvaat funkciite na modulot. */
#include <stdarg.h>
#include "kshim/kshim.h"

int sim_module_init(void);
time64_t sim_chasovnik = 1000;
static const struct file_operations *fops;
static struct file f;
static struct inode ino;
static int vkluchen;

int register_chrdev(unsigned int major, const char *ime, const struct file_operations *o)
{ (void)major; (void)ime; fops = o; return 0; }
void unregister_chrdev(unsigned int major, const char *ime) { (void)major; (void)ime; }

int sim_open(const char *pat, int znaminja, ...)
{
    (void)pat; (void)znaminja;
    if (!vkluchen) { sim_module_init(); vkluchen = 1; }
    fops->open(&ino, &f);
    return 3;
}
ssize_t sim_read(int fd, void *buf, size_t n)        { loff_t o = 0; (void)fd; return fops->read(&f, buf, n, &o); }
ssize_t sim_write(int fd, const void *buf, size_t n) { loff_t o = 0; (void)fd; return fops->write(&f, buf, n, &o); }
int sim_close(int fd) { (void)fd; return fops->release(&ino, &f); }
