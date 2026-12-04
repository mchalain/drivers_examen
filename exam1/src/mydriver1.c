#include <linux/kernel.h>
#include <linux/module.h>
#include <linux/init.h>
#include <linux/fs.h>
#include <linux/miscdevice.h>
#include <linux/platform_device.h>
#include <linux/of.h>
#include <linux/slab.h>
#include <linux/uaccess.h>

MODULE_DESCRIPTION("mydriver1");
MODULE_AUTHOR("Aris Trache");
MODULE_LICENSE("GPL");

struct my_dev {
    struct miscdevice misc;
    char msg[64];
};

static ssize_t my_read(struct file *file, char __user *buf,
                       size_t count, loff_t *ppos)
{
    struct my_dev *d = container_of(file->private_data, struct my_dev, misc);

    pr_info("mydriver1: read() on %s\n", d->misc.name);
    return simple_read_from_buffer(buf, count, ppos, d->msg, strlen(d->msg));
}

static const struct file_operations my_fops = {
    .owner = THIS_MODULE,
    .read = my_read,
};

static int my_probe(struct platform_device *pdev)
{
    struct my_dev *d;
    const char *name;
    int ret;

    ret = of_property_read_string(pdev->dev.of_node, "devname", &name);
    if (ret)
        return ret;

    d = devm_kzalloc(&pdev->dev, sizeof(*d), GFP_KERNEL);
    if (!d)
        return -ENOMEM;

    d->misc.name = devm_kstrdup(&pdev->dev, name, GFP_KERNEL);
    if (!d->misc.name)
        return -ENOMEM;
    d->misc.minor = MISC_DYNAMIC_MINOR;
    d->misc.fops = &my_fops;
    snprintf(d->msg, sizeof(d->msg), "Hello world from %s\n", name);

    platform_set_drvdata(pdev, d);
    pr_info("mydriver1: probe %s\n", name);
    return misc_register(&d->misc);
}

static void my_remove(struct platform_device *pdev)
{
    struct my_dev *d = platform_get_drvdata(pdev);

    pr_info("mydriver1: remove %s\n", d->misc.name);
    misc_deregister(&d->misc);
}

static const struct of_device_id my_of_match[] = {
    { .compatible = "exam,mydevice" },
    { }
};
MODULE_DEVICE_TABLE(of, my_of_match);

static struct platform_driver my_driver = {
    .probe = my_probe,
    .remove = my_remove,
    .driver = {
        .name = "mydriver1",
        .of_match_table = my_of_match,
    },
};
module_platform_driver(my_driver);
