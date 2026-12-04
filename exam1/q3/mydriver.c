/*
 * mydriver : creates /dev/mydriver, reading it returns "Hello world"
 */
#include <linux/kernel.h>
#include <linux/module.h>
#include <linux/fs.h>		/* file_operations */
#include <linux/miscdevice.h>	/* misc_register() */
#include <linux/uaccess.h>	/* copy_to_user() */

MODULE_DESCRIPTION("mydriver");
MODULE_AUTHOR("Amr Bensalah");
MODULE_LICENSE("GPL");

static const char msg[] = "Hello world\n";

static int my_open(struct inode *inode, struct file *file)
{
	pr_info("mydriver: open()\n");
	return 0;
}

static ssize_t my_read(struct file *file, char __user *buf,
		       size_t count, loff_t *ppos)
{
	size_t len = sizeof(msg) - 1;

	if (*ppos >= len)
		return 0;			/* end of file */
	if (count > len - *ppos)
		count = len - *ppos;
	if (copy_to_user(buf, msg + *ppos, count))
		return -EFAULT;
	*ppos += count;
	pr_info("mydriver: read() %zu bytes\n", count);
	return count;
}

static int my_release(struct inode *inode, struct file *file)
{
	pr_info("mydriver: release()\n");
	return 0;
}

static const struct file_operations my_fops = {
	.owner   = THIS_MODULE,
	.open    = my_open,
	.read    = my_read,
	.release = my_release,
};

static struct miscdevice my_misc = {
	.minor = MISC_DYNAMIC_MINOR,
	.name  = "mydriver",		/* -> /dev/mydriver */
	.fops  = &my_fops,
};

static int __init my_init(void)
{
	int ret = misc_register(&my_misc);

	if (ret) {
		pr_err("mydriver: misc_register failed %d\n", ret);
		return ret;
	}
	pr_info("mydriver: /dev/%s created (minor %d)\n",
		my_misc.name, my_misc.minor);
	return 0;
}

static void __exit my_exit(void)
{
	misc_deregister(&my_misc);
	pr_info("mydriver: removed\n");
}

module_init(my_init);
module_exit(my_exit);
