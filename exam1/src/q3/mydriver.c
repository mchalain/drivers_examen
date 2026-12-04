#include <linux/module.h>
#include <linux/miscdevice.h>
#include <linux/fs.h>

static const char msg[] = "Hello world\n";

static ssize_t my_read(struct file *f, char __user *buf, size_t len, loff_t *off)
{
	pr_info("mydriver: read\n");
	return simple_read_from_buffer(buf, len, off, msg, sizeof(msg) - 1);
}

static const struct file_operations my_fops = {
	.owner = THIS_MODULE,
	.read  = my_read,
};

static struct miscdevice my_misc = {
	.minor = MISC_DYNAMIC_MINOR,
	.name  = "mydriver",
	.fops  = &my_fops,
	.mode  = 0444,
};

static int __init my_init(void)
{
	pr_info("mydriver: registering\n");
	return misc_register(&my_misc);
}

static void __exit my_exit(void)
{
	misc_deregister(&my_misc);
	pr_info("mydriver: removed\n");
}

module_init(my_init);
module_exit(my_exit);
MODULE_LICENSE("GPL");
MODULE_AUTHOR("Ejub Ahmeti");
MODULE_DESCRIPTION("Hello world character device");
