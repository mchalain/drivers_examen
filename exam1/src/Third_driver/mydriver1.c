// SPDX-License-Identifier: GPL-2.0
#include <linux/module.h>
#include <linux/platform_device.h>
#include <linux/of.h>
#include <linux/fs.h>
#include <linux/slab.h>
#include <linux/string.h>
#include <linux/miscdevice.h>

/* One instance per device tree node matched by this driver */
struct mydev {
	struct miscdevice misc;
	char *msg;
};

static ssize_t mydev_read(struct file *file, char __user *buf,
			  size_t count, loff_t *ppos)
{
	/* misc_open() stores the struct miscdevice in file->private_data */
	struct miscdevice *misc = file->private_data;
	struct mydev *dev = container_of(misc, struct mydev, misc);

	return simple_read_from_buffer(buf, count, ppos,
				       dev->msg, strlen(dev->msg));
}

static const struct file_operations mydev_fops = {
	.owner = THIS_MODULE,
	.read  = mydev_read,
};

/* Called automatically when the platform device is unbound (rmmod) */
static void mydev_unregister(void *data)
{
	struct mydev *dev = data;

	pr_info("mydriver1: /dev/%s removed\n", dev->misc.name);
	misc_deregister(&dev->misc);
}

static int mydev_probe(struct platform_device *pdev)
{
	struct mydev *dev;
	const char *name;
	int ret;

	/* The device name comes from the device tree overlay */
	ret = of_property_read_string(pdev->dev.of_node, "label", &name);
	if (ret) {
		dev_err(&pdev->dev, "missing 'label' property\n");
		return ret;
	}

	dev = devm_kzalloc(&pdev->dev, sizeof(*dev), GFP_KERNEL);
	if (!dev)
		return -ENOMEM;

	dev->misc.name = devm_kstrdup(&pdev->dev, name, GFP_KERNEL);
	dev->msg = devm_kasprintf(&pdev->dev, GFP_KERNEL,
				  "Hello world from %s\n", name);
	if (!dev->misc.name || !dev->msg)
		return -ENOMEM;

	dev->misc.minor = MISC_DYNAMIC_MINOR;
	dev->misc.fops  = &mydev_fops;
	dev->misc.mode  = 0444;

	ret = misc_register(&dev->misc);
	if (ret) {
		dev_err(&pdev->dev, "misc_register failed (%d)\n", ret);
		return ret;
	}

	pr_info("mydriver1: /dev/%s created\n", name);

	return devm_add_action_or_reset(&pdev->dev, mydev_unregister, dev);
}

static const struct of_device_id mydev_of_match[] = {
	{ .compatible = "perrette,mydevice" },
	{ }
};
MODULE_DEVICE_TABLE(of, mydev_of_match);

static struct platform_driver mydev_driver = {
	.probe  = mydev_probe,
	.driver = {
		.name           = "mydriver1",
		.of_match_table = mydev_of_match,
	},
};
module_platform_driver(mydev_driver);

MODULE_LICENSE("GPL");
MODULE_AUTHOR("Antoine PERRETTE");
MODULE_DESCRIPTION("Third driver: device name taken from a device tree overlay");
