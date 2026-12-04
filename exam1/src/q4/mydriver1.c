#include <linux/module.h>
#include <linux/platform_device.h>
#include <linux/of.h>
#include <linux/miscdevice.h>
#include <linux/fs.h>
#include <linux/slab.h>
#include <linux/version.h>

struct mydev {
	struct miscdevice misc;
	const char *name;
};

static ssize_t my_read(struct file *f, char __user *buf, size_t len, loff_t *off)
{
	struct miscdevice *m = f->private_data;
	char tmp[64];
	int n = scnprintf(tmp, sizeof(tmp), "Hello world from %s\n", m->name);

	pr_info("mydriver1: read %s\n", m->name);
	return simple_read_from_buffer(buf, len, off, tmp, n);
}

static const struct file_operations my_fops = {
	.owner = THIS_MODULE,
	.read  = my_read,
};

static int my_probe(struct platform_device *pdev)
{
	struct mydev *d;
	int ret;

	d = devm_kzalloc(&pdev->dev, sizeof(*d), GFP_KERNEL);
	if (!d)
		return -ENOMEM;

	ret = of_property_read_string(pdev->dev.of_node, "devname", &d->name);
	if (ret)
		return ret;

	d->misc.minor = MISC_DYNAMIC_MINOR;
	d->misc.name  = d->name;
	d->misc.fops  = &my_fops;
	d->misc.mode  = 0444;
	platform_set_drvdata(pdev, d);

	dev_info(&pdev->dev, "probe: creating /dev/%s\n", d->name);
	return misc_register(&d->misc);
}

#if LINUX_VERSION_CODE >= KERNEL_VERSION(6, 11, 0)
static void my_remove(struct platform_device *pdev)
{
	struct mydev *d = platform_get_drvdata(pdev);

	misc_deregister(&d->misc);
}
#else
static int my_remove(struct platform_device *pdev)
{
	struct mydev *d = platform_get_drvdata(pdev);

	misc_deregister(&d->misc);
	return 0;
}
#endif

static const struct of_device_id my_of_match[] = {
	{ .compatible = "training,mydriver" },
	{ }
};
MODULE_DEVICE_TABLE(of, my_of_match);

static struct platform_driver my_driver = {
	.probe  = my_probe,
	.remove = my_remove,
	.driver = {
		.name = "mydriver1",
		.of_match_table = my_of_match,
	},
};
module_platform_driver(my_driver);
MODULE_LICENSE("GPL");
MODULE_AUTHOR("Ejub Ahmeti");
MODULE_DESCRIPTION("Platform driver with device tree overlay");
