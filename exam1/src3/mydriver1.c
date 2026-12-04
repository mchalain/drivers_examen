#include <linux/module.h>
#include <linux/fs.h>
#include <linux/miscdevice.h>
#include <linux/platform_device.h>
#include <linux/of.h>

static const char msg[] = "Hello world\n";

static ssize_t mydriver1_read(struct file *file, char __user *buf,
                              size_t len, loff_t *off)
{
	return simple_read_from_buffer(buf, len, off, msg, sizeof(msg) - 1);
}

static const struct file_operations mydriver1_fops = {
	.owner = THIS_MODULE,
	.read  = mydriver1_read,
};

static int mydriver1_probe(struct platform_device *pdev)
{
	struct miscdevice *misc;
	const char *label;
	int ret;

	ret = of_property_read_string(pdev->dev.of_node, "label", &label);
	if (ret) {
		dev_err(&pdev->dev, "missing 'label' property\n");
		return ret;
	}

	misc = devm_kzalloc(&pdev->dev, sizeof(*misc), GFP_KERNEL);
	if (!misc)
		return -ENOMEM;

	misc->minor = MISC_DYNAMIC_MINOR;
	misc->name  = devm_kstrdup(&pdev->dev, label, GFP_KERNEL);
	misc->fops  = &mydriver1_fops;
	if (!misc->name)
		return -ENOMEM;

	ret = misc_register(misc);
	if (ret)
		return ret;

	platform_set_drvdata(pdev, misc);
	dev_info(&pdev->dev, "/dev/%s created\n", misc->name);
	return 0;
}

static void mydriver1_remove(struct platform_device *pdev)
{
	struct miscdevice *misc = platform_get_drvdata(pdev);

	dev_info(&pdev->dev, "/dev/%s removed\n", misc->name);
	misc_deregister(misc);
}

static const struct of_device_id mydriver1_of_match[] = {
	{ .compatible = "training,mydevice" },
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
MODULE_AUTHOR("Votre nom");
MODULE_DESCRIPTION("Third driver: device names come from the device tree");
