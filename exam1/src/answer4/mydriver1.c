#include <linux/module.h>
#include <linux/platform_device.h>
#include <linux/miscdevice.h>
#include <linux/fs.h>
#include <linux/of.h>
#include <linux/slab.h>

struct mydev {
    struct miscdevice misc;
    char msg[64];
    size_t len;
};

static ssize_t mydev_read(struct file *file, char __user *buf, size_t len, loff_t *off)
{
    struct mydev *dev = container_of(file->private_data, struct mydev, misc);

    pr_info("%s: read\n", dev->misc.name);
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

    if (of_property_read_string(pdev->dev.of_node, "device-name", &name))
        return -EINVAL;

    dev = devm_kzalloc(&pdev->dev, sizeof(*dev), GFP_KERNEL);
    if (!dev)
        return -ENOMEM;

    dev->len = scnprintf(dev->msg, sizeof(dev->msg), "Hello world from %s\n", name);
    dev->misc.minor  = MISC_DYNAMIC_MINOR;
    dev->misc.name   = devm_kstrdup(&pdev->dev, name, GFP_KERNEL);
    dev->misc.fops   = &mydev_fops;
    dev->misc.mode   = 0444;
    dev->misc.parent = &pdev->dev;

    ret = misc_register(&dev->misc);
    if (ret)
        return ret;

    platform_set_drvdata(pdev, dev);
    dev_info(&pdev->dev, "/dev/%s created\n", dev->misc.name);
    return 0;
}

static void mydev_remove(struct platform_device *pdev)
{
    struct mydev *dev = platform_get_drvdata(pdev);

    misc_deregister(&dev->misc);
    dev_info(&pdev->dev, "/dev/%s removed\n", dev->misc.name);
}

static const struct of_device_id mydev_of_match[] = {
    { .compatible = "waddah,mydevice" },
    { }
};
MODULE_DEVICE_TABLE(of, mydev_of_match);

static struct platform_driver mydev_driver = {
    .probe  = mydev_probe,
    .remove = mydev_remove,
    .driver = {
        .name           = "mydriver1",
        .of_match_table = mydev_of_match,
    },
};
module_platform_driver(mydev_driver);

MODULE_LICENSE("GPL");
MODULE_AUTHOR("Waddah Trimech");
MODULE_DESCRIPTION("exam1 third driver: device name from DT overlay");
