#include <linux/module.h>
#include <linux/platform_device.h>
#include <linux/of.h>
#include <linux/fs.h>
#include <linux/miscdevice.h>
#include <linux/slab.h>

struct mydev {
	struct miscdevice misc;
	char msg[64];
	size_t len;
};

static ssize_t mydev_read(struct file *file, char __user *buf,
			  size_t len, loff_t *off)
{
	/* misc_open() stores the miscdevice pointer in private_data */
	struct mydev *dev = container_of(file->private_data, struct mydev, misc);

	return simple_read_from_buffer(buf, len, off, dev->msg, dev->len);
}

static const struct file_operations mydev_fops = {
	.owner = THIS_MODULE,
	.read  = mydev_read,
};

static int mydev_probe(struct platform_device *pdev)
{
	struct mydev *dev;
	const char *name;
	int ret;

	ret = of_property_read_string(pdev->dev.of_node, "device-name", &name);
	if (ret) {
		dev_err(&pdev->dev, "missing device-name property\n");
		return ret;
	}

	dev = devm_kzalloc(&pdev->dev, sizeof(*dev), GFP_KERNEL);
	if (!dev)
		return -ENOMEM;

	dev->misc.name = devm_kstrdup(&pdev->dev, name, GFP_KERNEL);
	if (!dev->misc.name)
		return -ENOMEM;

	dev->len = scnprintf(dev->msg, sizeof(dev->msg),
			     "Hello world from %s\n", dev->misc.name);
	dev->misc.minor  = MISC_DYNAMIC_MINOR;
	dev->misc.fops   = &mydev_fops;
	dev->misc.parent = &pdev->dev;

	ret = misc_register(&dev->misc);
	if (ret)
		return ret;

	platform_set_drvdata(pdev, dev);
	dev_info(&pdev->dev, "/dev/%s created\n", dev->misc.name);
	return 0;
}

/* kernel >= 6.11: remove returns void */
static void mydev_remove(struct platform_device *pdev)
{
	struct mydev *dev = platform_get_drvdata(pdev);

	misc_deregister(&dev->misc);
	dev_info(&pdev->dev, "/dev/%s removed\n", dev->misc.name);
}

static const struct of_device_id mydev_of_match[] = {
	{ .compatible = "kherradji,mydevice" },
	{ }
};
MODULE_DEVICE_TABLE(of, mydev_of_match);

static struct platform_driver mydev_driver = {
	.probe  = mydev_probe,
	.remove = mydev_remove,
	.driver = {
		.name = "mydriver1",
		.of_match_table = mydev_of_match,
	},
};
module_platform_driver(mydev_driver);

MODULE_LICENSE("GPL");
MODULE_AUTHOR("Kherradji");
MODULE_DESCRIPTION("Platform driver, device name from DT overlay");
