#include <linux/module.h>
#include <linux/platform_device.h>
#include <linux/of.h>
#include <linux/fs.h>
#include <linux/miscdevice.h>
#include <linux/slab.h>

static const char msg[] = "Hello world\n";

static ssize_t mydev_read(struct file *file, char __user *buf,
			  size_t count, loff_t *ppos)
{
	return simple_read_from_buffer(buf, count, ppos, msg, sizeof(msg) - 1);
}

static const struct file_operations mydev_fops = {
	.owner = THIS_MODULE,
	.read  = mydev_read,
};

static void mydev_unregister(void *data)
{
	struct miscdevice *misc = data;

	pr_info("mydriver1: /dev/%s removed\n", misc->name);
	misc_deregister(misc);
}

static int mydev_probe(struct platform_device *pdev)
{
	struct device *dev = &pdev->dev;
	struct miscdevice *misc;
	const char *name;
	int ret;

	ret = of_property_read_string(dev->of_node, "device-name", &name);
	if (ret) {
		dev_err(dev, "missing 'device-name' property\n");
		return ret;
	}

	misc = devm_kzalloc(dev, sizeof(*misc), GFP_KERNEL);
	if (!misc)
		return -ENOMEM;

	misc->name = devm_kstrdup(dev, name, GFP_KERNEL);
	if (!misc->name)
		return -ENOMEM;
	misc->minor  = MISC_DYNAMIC_MINOR;
	misc->fops   = &mydev_fops;
	misc->mode   = 0444;
	misc->parent = dev;

	ret = misc_register(misc);
	if (ret)
		return ret;

	dev_info(dev, "/dev/%s created\n", misc->name);
	return devm_add_action_or_reset(dev, mydev_unregister, misc);
}

static const struct of_device_id mydev_of_match[] = {
	{ .compatible = "depierre,mydevice" },
	{ }
};
MODULE_DEVICE_TABLE(of, mydev_of_match);

static struct platform_driver mydev_driver = {
	.probe = mydev_probe,
	.driver = {
		.name = "mydriver1",
		.of_match_table = mydev_of_match,
	},
};
module_platform_driver(mydev_driver);

MODULE_LICENSE("GPL");
MODULE_AUTHOR("Alan Depierre");
MODULE_DESCRIPTION("DT overlay based char device");
