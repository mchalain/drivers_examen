// SPDX-License-Identifier: GPL-2.0
#include <linux/module.h>
#include <linux/init.h>
#include <linux/fs.h>
#include <linux/miscdevice.h>

static const char hello_msg[] = "Hello world\n";

/*
 * Called by cat (read() syscall). simple_read_from_buffer() copies the
 * message to user space AND updates *ppos, so the second read() returns 0
 * (end of file). Without this, cat would loop forever.
 */
static ssize_t mydriver_read(struct file *file, char __user *buf,
			     size_t count, loff_t *ppos)
{
	return simple_read_from_buffer(buf, count, ppos,
				       hello_msg, sizeof(hello_msg) - 1);
}

static const struct file_operations mydriver_fops = {
	.owner = THIS_MODULE,
	.read  = mydriver_read,
};

static struct miscdevice mydriver_misc = {
	.minor = MISC_DYNAMIC_MINOR,
	.name  = "mydriver",		/* -> /dev/mydriver */
	.fops  = &mydriver_fops,
	.mode  = 0444,
};

static int __init mydriver_init(void)
{
	int ret = misc_register(&mydriver_misc);

	if (ret) {
		pr_err("mydriver: misc_register failed (%d)\n", ret);
		return ret;
	}
	pr_info("mydriver: /dev/mydriver created\n");
	return 0;
}

static void __exit mydriver_exit(void)
{
	misc_deregister(&mydriver_misc);
	pr_info("mydriver: /dev/mydriver removed\n");
}

module_init(mydriver_init);
module_exit(mydriver_exit);

MODULE_LICENSE("GPL");
MODULE_AUTHOR("Antoine PERRETTE");
MODULE_DESCRIPTION("Second driver: /dev/mydriver returns Hello world");
