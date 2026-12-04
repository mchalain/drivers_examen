#include <linux/module.h>
#include <linux/platform_device.h>
#include <linux/mod_devicetable.h>
#include <linux/of.h>
#include <linux/fs.h>
#include <linux/miscdevice.h>
#include <linux/uaccess.h>

struct mydev {
	struct miscdevice misc;
	const char *name;
};

static ssize_t mydriver1_read(struct file *file, char __user *buf,
			      size_t len, loff_t *ppos)
{
	struct mydev *dev = container_of(file->private_data, struct mydev, misc);
	char kbuf[64];
	size_t msg_len;

	msg_len = snprintf(kbuf, sizeof(kbuf), "Hello world from %s\n", dev->name);

	if (*ppos >= msg_len)
		return 0;

	if (len > msg_len - *ppos)
		len = msg_len - *ppos;

	if (copy_to_user(buf, kbuf + *ppos, len))
		return -EFAULT;

	*ppos += len;
	return len;
}

static const struct file_operations mydriver1_fops = {
	.owner = THIS_MODULE,
	.read  = mydriver1_read,
};

static int mydriver1_probe(struct platform_device *pdev)
{
	struct mydev *dev;
	const char *name;
	int ret;

	ret = of_property_read_string(pdev->dev.of_node, "label", &name);
	if (ret) {
		dev_err(&pdev->dev, "no label property in device tree\n");
		return ret;
	}

	dev = devm_kzalloc(&pdev->dev, sizeof(*dev), GFP_KERNEL);
	if (!dev)
		return -ENOMEM;

	dev->name = devm_kstrdup(&pdev->dev, name, GFP_KERNEL);
	if (!dev->name)
		return -ENOMEM;

	dev->misc.minor  = MISC_DYNAMIC_MINOR;
	dev->misc.name   = dev->name;
	dev->misc.fops   = &mydriver1_fops;
	dev->misc.parent = &pdev->dev;

	ret = misc_register(&dev->misc);
	if (ret) {
		dev_err(&pdev->dev, "misc_register failed %d\n", ret);
		return ret;
	}

	platform_set_drvdata(pdev, dev);
	dev_info(&pdev->dev, "/dev/%s created\n", dev->name);
	return 0;
}

static void mydriver1_remove(struct platform_device *pdev)
{
	struct mydev *dev = platform_get_drvdata(pdev);

	misc_deregister(&dev->misc);
	dev_info(&pdev->dev, "/dev/%s removed\n", dev->name);
}

static const struct of_device_id mydriver1_of_match[] = {
	{ .compatible = "raid,mydevice" },
	{ }
};
MODULE_DEVICE_TABLE(of, mydriver1_of_match);

static struct platform_driver mydriver1_driver = {
	.probe  = mydriver1_probe,
	.remove = mydriver1_remove,
	.driver = {
		.name = "mydriver1",
		.of_match_table = mydriver1_of_match,
	},
};
module_platform_driver(mydriver1_driver);

MODULE_LICENSE("GPL");
MODULE_AUTHOR("Mohamed Raid ABADOU");
MODULE_DESCRIPTION("Exam1 answer4: platform driver, device name from DT overlay");
