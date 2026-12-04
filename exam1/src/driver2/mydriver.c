#include <linux/module.h>
#include <linux/fs.h>
#include <linux/miscdevice.h>

static const char msg[] = "Hello world\n";

static ssize_t mydriver_read(struct file *file, char __user *buf,
			     size_t count, loff_t *ppos)
{
	return simple_read_from_buffer(buf, count, ppos, msg, sizeof(msg) - 1);
}

static const struct file_operations mydriver_fops = {
	.owner = THIS_MODULE,
	.read  = mydriver_read,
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
		pr_err("mydriver: misc_register failed (%d)\n", ret);
	else
		pr_info("mydriver: /dev/%s created\n", mydriver_dev.name);
	return ret;
}

static void __exit mydriver_exit(void)
{
	misc_deregister(&mydriver_dev);
	pr_info("mydriver: /dev/mydriver removed\n");
}

module_init(mydriver_init);
module_exit(mydriver_exit);

MODULE_LICENSE("GPL");
MODULE_AUTHOR("Alan Depierre");
MODULE_DESCRIPTION("Char device printing Hello world");
