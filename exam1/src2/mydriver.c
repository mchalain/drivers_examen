#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/fs.h>
#include <linux/miscdevice.h>

static const char msg[] = "Hello world\n";

static ssize_t mydriver_read(struct file *file, char __user *buf,
                             size_t len, loff_t *off)
{
	/* copie vers l'espace utilisateur, gère l'offset (cat lit jusqu'à recevoir 0) */
	return simple_read_from_buffer(buf, len, off, msg, sizeof(msg) - 1);
}

static const struct file_operations mydriver_fops = {
	.owner = THIS_MODULE,
	.read  = mydriver_read,
};

static struct miscdevice mydriver_dev = {
	.minor = MISC_DYNAMIC_MINOR,
	.name  = "mydriver",          /* crée /dev/mydriver */
	.fops  = &mydriver_fops,
};

static int __init mydriver_init(void)
{
	int ret = misc_register(&mydriver_dev);

	if (ret)
		return ret;
	pr_info("mydriver: /dev/mydriver created\n");
	return 0;
}

static void __exit mydriver_exit(void)
{
	misc_deregister(&mydriver_dev);
	pr_info("mydriver: /dev/mydriver removed\n");
}

module_init(mydriver_init);
module_exit(mydriver_exit);

MODULE_LICENSE("GPL");
MODULE_AUTHOR("Votre nom");
MODULE_DESCRIPTION("Second driver: /dev/mydriver returns Hello world");
