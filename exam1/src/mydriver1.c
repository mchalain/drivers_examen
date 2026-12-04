#include <linux/module.h>
#include <linux/init.h>
#include <linux/fs.h>
#include <linux/miscdevice.h>
#include <linux/platform_device.h>
#include <linux/of.h>
#include <linux/slab.h>

struct mydev {
	struct miscdevice misc;
};

static ssize_t mydev_read(struct file *file, char __user *buf,
			  size_t count, loff_t *ppos)
{
	struct miscdevice *misc = file->private_data;
	static const char hello[] = "Hello world\n";

	pr_info("%s: read\n", misc->name);
	return simple_read_from_buffer(buf, count, ppos, hello, sizeof(hello) - 1);
}

static const struct file_operations mydev_fops = {
	.owner = THIS_MODULE,
	.read = mydev_read,
};

static int mydev_probe(struct platform_device *pdev)
{
	struct mydev *dev;
	const char *name;
	int ret;

	ret = of_property_read_string(pdev->dev.of_node, "label", &name);
	if (ret)
		return ret;

	dev = devm_kzalloc(&pdev->dev, sizeof(*dev), GFP_KERNEL);
	if (!dev)
		return -ENOMEM;

	dev->misc.minor = MISC_DYNAMIC_MINOR;
	dev->misc.name = devm_kstrdup(&pdev->dev, name, GFP_KERNEL);
	dev->misc.fops = &mydev_fops;
	if (!dev->misc.name)
		return -ENOMEM;

	ret = misc_register(&dev->misc);
	if (ret)
		return ret;

	platform_set_drvdata(pdev, dev);
	dev_info(&pdev->dev, "created /dev/%s\n", dev->misc.name);
	return 0;
}

static void mydev_remove(struct platform_device *pdev)
{
	struct mydev *dev = platform_get_drvdata(pdev);

	misc_deregister(&dev->misc);
	dev_info(&pdev->dev, "removed\n");
}

static const struct of_device_id mydev_of_match[] = {
	{ .compatible = "exam,mydevice" },
	{ }
};
MODULE_DEVICE_TABLE(of, mydev_of_match);

static struct platform_driver mydev_driver = {
	.probe = mydev_probe,
	.remove = mydev_remove,
	.driver = {
		.name = "mydriver1",
		.of_match_table = mydev_of_match,
	},
};
module_platform_driver(mydev_driver);

MODULE_LICENSE("GPL");
MODULE_DESCRIPTION("Third exam driver");
