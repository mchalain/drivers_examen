/*
 * mydriver1 : platform driver, creates /dev/<devname>
 * where <devname> is read from the device tree overlay.
 */
#include <linux/kernel.h>
#include <linux/module.h>
#include <linux/fs.h>
#include <linux/miscdevice.h>
#include <linux/platform_device.h>
#include <linux/of.h>
#include <linux/uaccess.h>

MODULE_DESCRIPTION("mydriver1");
MODULE_AUTHOR("Amr Bensalah");
MODULE_LICENSE("GPL");

struct mydev {
	struct miscdevice misc;
	const char *name;
	char msg[64];
	size_t len;
};

static int my_open(struct inode *inode, struct file *file)
{
	struct miscdevice *misc = file->private_data;

	pr_info("mydriver1: open /dev/%s\n", misc->name);
	return 0;
}

static ssize_t my_read(struct file *file, char __user *buf,
		       size_t count, loff_t *ppos)
{
	struct miscdevice *misc = file->private_data;
	struct mydev *d = container_of(misc, struct mydev, misc);

	if (*ppos >= d->len)
		return 0;
	if (count > d->len - *ppos)
		count = d->len - *ppos;
	if (copy_to_user(buf, d->msg + *ppos, count))
		return -EFAULT;
	*ppos += count;
	return count;
}

static const struct file_operations my_fops = {
	.owner = THIS_MODULE,
	.open  = my_open,
	.read  = my_read,
};

static int my_probe(struct platform_device *pdev)
{
	struct device *dev = &pdev->dev;
	struct mydev *d;
	int ret;

	d = devm_kzalloc(dev, sizeof(*d), GFP_KERNEL);
	if (!d)
		return -ENOMEM;

	ret = of_property_read_string(dev->of_node, "devname", &d->name);
	if (ret) {
		dev_err(dev, "missing 'devname' property\n");
		return ret;
	}

	d->len = scnprintf(d->msg, sizeof(d->msg),
			   "Hello world from %s\n", d->name);
	d->misc.minor  = MISC_DYNAMIC_MINOR;
	d->misc.name   = d->name;
	d->misc.fops   = &my_fops;
	d->misc.parent = dev;

	ret = misc_register(&d->misc);
	if (ret)
		return ret;

	platform_set_drvdata(pdev, d);
	dev_info(dev, "probe: /dev/%s created\n", d->name);
	return 0;
}

static void my_remove(struct platform_device *pdev)
{
	struct mydev *d = platform_get_drvdata(pdev);

	misc_deregister(&d->misc);
	dev_info(&pdev->dev, "remove: /dev/%s deleted\n", d->name);
}

static const struct of_device_id my_of_match[] = {
	{ .compatible = "training,mydriver1" },
	{ }
};
MODULE_DEVICE_TABLE(of, my_of_match);

static struct platform_driver my_driver = {
	.driver = {
		.name = "mydriver1",
		.of_match_table = my_of_match,
	},
	.probe  = my_probe,
	.remove = my_remove,
};

module_platform_driver(my_driver);
