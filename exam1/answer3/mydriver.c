#include <linux/module.h>
#include <linux/init.h>
#include <linux/fs.h>
#include <linux/miscdevice.h>
#include <linux/uaccess.h>

static const char msg[] = "Hello world\n";

static ssize_t mydriver_read(struct file *file, char __user *buf,
			     size_t len, loff_t *ppos)
{
	size_t msg_len = sizeof(msg) - 1;

	if (*ppos >= msg_len)
		return 0;

	if (len > msg_len - *ppos)
		len = msg_len - *ppos;

	if (copy_to_user(buf, msg + *ppos, len))
		return -EFAULT;

	*ppos += len;
	pr_info("mydriver: read %zu bytes\n", len);
	return len;
}

static const struct file_operations mydriver_fops = {
	.owner = THIS_MODULE,
	.read  = mydriver_read,
};

static struct miscdevice mydriver_misc = {
	.minor = MISC_DYNAMIC_MINOR,
	.name  = "mydriver",
	.fops  = &mydriver_fops,
	.mode  = 0444,
};

static int __init mydriver_init(void)
{
	int ret;

	ret = misc_register(&mydriver_misc);
	if (ret) {
		pr_err("mydriver: misc_register failed %d\n", ret);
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
MODULE_AUTHOR("Mohamed Raid ABADOU");
MODULE_DESCRIPTION("Exam1 answer3: /dev/mydriver returns Hello world");
