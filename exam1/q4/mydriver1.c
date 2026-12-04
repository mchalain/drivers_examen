#include <linux/init.h>
#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/fs.h>
#include <linux/miscdevice.h>
#include <linux/platform_device.h>
#include <linux/of.h>
#include <linux/mod_devicetable.h>
#include <linux/slab.h>

MODULE_LICENSE("GPL");
MODULE_AUTHOR("Yacine AMARA");
MODULE_DESCRIPTION("Device tree based char device");

static const char msg[] = "Hello world\n";

static ssize_t mydriver1_read(struct file *file, char __user *buf,
			      size_t count, loff_t *ppos)
{
	return simple_read_from_buffer(buf, count, ppos, msg, sizeof(msg) - 1);
}

static const struct file_operations mydriver1_fops = {
	.owner = THIS_MODULE,
	.read  = mydriver1_read,
};

static int mydriver1_probe(struct platform_device *pdev)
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

	misc->minor  = MISC_DYNAMIC_MINOR;
	misc->name   = devm_kstrdup(dev, name, GFP_KERNEL);
	misc->fops   = &mydriver1_fops;
	misc->parent = dev;
	if (!misc->name)
		return -ENOMEM;

	ret = misc_register(misc);
	if (ret) {
		dev_err(dev, "misc_register failed (%d)\n", ret);
		return ret;
	}

	platform_set_drvdata(pdev, misc);
	dev_info(dev, "/dev/%s created\n", misc->name);
	return 0;
}

static void mydriver1_remove(struct platform_device *pdev)
{
	struct miscdevice *misc = platform_get_drvdata(pdev);

	dev_info(&pdev->dev, "/dev/%s removed\n", misc->name);
	misc_deregister(misc);
}

static const struct of_device_id mydriver1_of_match[] = {
	{ .compatible = "yacine,mydevice" },
	{ }
};
MODULE_DEVICE_TABLE(of, mydriver1_of_match);

static struct platform_driver mydriver1_driver = {
	.probe  = mydriver1_probe,
	.remove = mydriver1_remove,
	.driver = {
		.name           = "mydriver1",
		.of_match_table = mydriver1_of_match,
	},
};

module_platform_driver(mydriver1_driver);
