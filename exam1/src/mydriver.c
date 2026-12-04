#include <linux/kernel.h>
#include <linux/module.h>
#include <linux/init.h>
#include <linux/fs.h>
#include <linux/miscdevice.h>
#include <linux/uaccess.h>

MODULE_DESCRIPTION("mydriver");
MODULE_AUTHOR("Aris Trache");
MODULE_LICENSE("GPL");

static const char msg[] = "Hello world\n";

static ssize_t my_read(struct file *file, char __user *buf,
                       size_t count, loff_t *ppos)
{
    pr_info("mydriver: read()\n");
    return simple_read_from_buffer(buf, count, ppos, msg, sizeof(msg) - 1);
}

static const struct file_operations my_fops = {
    .owner = THIS_MODULE,
    .read = my_read,
};

static struct miscdevice my_misc = {
    .minor = MISC_DYNAMIC_MINOR,
    .name = "mydriver",
    .fops = &my_fops,
};

static int __init my_init(void)
{
    pr_info("mydriver: loaded\n");
    return misc_register(&my_misc);
}

static void __exit my_exit(void)
{
    misc_deregister(&my_misc);
    pr_info("mydriver: unloaded\n");
}

module_init(my_init);
module_exit(my_exit);
