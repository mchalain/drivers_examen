#include <linux/module.h>
#include <linux/init.h>
#include <linux/fs.h>
#include <linux/miscdevice.h>

static const char msg[] = "Hello world\n";

static int mydriver_open(struct inode *inode, struct file *file)
{
    pr_info("mydriver: open\n");
    return 0;
}

static ssize_t mydriver_read(struct file *file, char __user *buf, size_t len, loff_t *off)
{
    pr_info("mydriver: read\n");
    return simple_read_from_buffer(buf, len, off, msg, sizeof(msg) - 1);
}

static int mydriver_release(struct inode *inode, struct file *file)
{
    pr_info("mydriver: release\n");
    return 0;
}

static const struct file_operations mydriver_fops = {
    .owner   = THIS_MODULE,
    .open    = mydriver_open,
    .read    = mydriver_read,
    .release = mydriver_release,
};

static struct miscdevice mydriver_dev = {
    .minor = MISC_DYNAMIC_MINOR,
    .name  = "mydriver",
    .fops  = &mydriver_fops,
    .mode  = 0444,
};

static int __init mydriver_init(void)
{
    int ret = misc_register(&mydriver_dev);
    if (ret)
        return ret;
    pr_info("mydriver: /dev/%s created\n", mydriver_dev.name);
    return 0;
}

static void __exit mydriver_exit(void)
{
    misc_deregister(&mydriver_dev);
    pr_info("mydriver: removed\n");
}

module_init(mydriver_init);
module_exit(mydriver_exit);
MODULE_LICENSE("GPL");
MODULE_AUTHOR("Waddah Trimech");
MODULE_DESCRIPTION("exam1 second driver: /dev/mydriver");
