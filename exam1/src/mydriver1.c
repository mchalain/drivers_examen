// SPDX-License-Identifier: GPL-2.0
#include <linux/module.h>
#include <linux/platform_device.h>
#include <linux/of.h>
#include <linux/fs.h>
#include <linux/miscdevice.h>
#include <linux/slab.h>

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

static int mydriver_probe(struct platform_device *pdev)
{
	struct miscdevice *misc;
	const char *name;
	int ret;

	ret = of_property_read_string(pdev->dev.of_node, "label", &name);
	if (ret)
		return ret;

	misc = devm_kzalloc(&pdev->dev, sizeof(*misc), GFP_KERNEL);
	if (!misc)
		return -ENOMEM;

	misc->minor = MISC_DYNAMIC_MINOR;
	misc->name  = devm_kstrdup(&pdev->dev, name, GFP_KERNEL);
	misc->fops  = &mydriver_fops;
	if (!misc->name)
		return -ENOMEM;

	ret = misc_register(misc);
	if (ret)
		return ret;

	platform_set_drvdata(pdev, misc);
	dev_info(&pdev->dev, "/dev/%s created\n", misc->name);
	return 0;
}

static void mydriver_remove(struct platform_device *pdev)
{
	struct miscdevice *misc = platform_get_drvdata(pdev);

	misc_deregister(misc);
	dev_info(&pdev->dev, "/dev/%s removed\n", misc->name);
}

static const struct of_device_id mydriver_of_match[] = {
	{ .compatible = "training,mydevice" },
	{ }
};
MODULE_DEVICE_TABLE(of, mydriver_of_match);

static struct platform_driver mydriver_driver = {
	.probe  = mydriver_probe,
	.remove = mydriver_remove,
	.driver = {
		.name = "mydriver1",
		.of_match_table = mydriver_of_match,
	},
};
module_platform_driver(mydriver_driver);

MODULE_LICENSE("GPL");
MODULE_AUTHOR("Candidat");
MODULE_DESCRIPTION("Third driver: device named by the device tree");