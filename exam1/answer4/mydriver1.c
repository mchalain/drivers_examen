#include <linux/module.h>
#include <linux/platform_device.h>
#include <linux/miscdevice.h>
#include <linux/of.h>
#include <linux/fs.h>
#include <linux/slab.h>

struct mydev {
	struct miscdevice misc;
	char msg[64];
};

static ssize_t mydev_read(struct file *f, char __user *buf,
			  size_t len, loff_t *off)
{
	/* misc_open() place le miscdevice dans private_data */
	struct mydev *d = container_of(f->private_data, struct mydev, misc);

	return simple_read_from_buffer(buf, len, off, d->msg, strlen(d->msg));
}

static const struct file_operations mydev_fops = {
	.owner = THIS_MODULE,
	.read  = mydev_read,
};

static void mydev_unregister(void *data)
{
	misc_deregister(data);
}

static int mydev_probe(struct platform_device *pdev)
{
	struct device *dev = &pdev->dev;
	const char *label;
	struct mydev *d;
	int ret;

	if (of_property_read_string(dev->of_node, "label", &label)) {
		dev_err(dev, "missing 'label' property\n");
		return -EINVAL;
	}

	d = devm_kzalloc(dev, sizeof(*d), GFP_KERNEL);
	if (!d)
		return -ENOMEM;

	d->misc.name = devm_kstrdup(dev, label, GFP_KERNEL);
	if (!d->misc.name)
		return -ENOMEM;
	d->misc.minor  = MISC_DYNAMIC_MINOR;
	d->misc.fops   = &mydev_fops;
	d->misc.parent = dev;
	snprintf(d->msg, sizeof(d->msg), "Hello world from %s\n", label);

	ret = misc_register(&d->misc);
	if (ret)
		return ret;
	ret = devm_add_action_or_reset(dev, mydev_unregister, &d->misc);
	if (ret)
		return ret;

	dev_info(dev, "/dev/%s created\n", d->misc.name);
	return 0;
}

static const struct of_device_id mydev_of_match[] = {
	{ .compatible = "training,mydevice" },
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
MODULE_AUTHOR("Jeremy DIEVAL");
MODULE_DESCRIPTION("Device tree overlay driver");
