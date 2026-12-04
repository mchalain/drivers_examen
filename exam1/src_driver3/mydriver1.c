#include <linux/module.h>
#include <linux/platform_device.h>
#include <linux/of.h>
#include <linux/fs.h>
#include <linux/miscdevice.h>
#include <linux/slab.h>

struct mydev {
    struct miscdevice misc;
};

static ssize_t mydev_read(struct file *f, char __user *buf,
                          size_t count, loff_t *ppos)
{
    struct miscdevice *misc = f->private_data;
    char msg[64];
    int len;

    len = scnprintf(msg, sizeof(msg), "Hello world from %s\n", misc->name);
    return simple_read_from_buffer(buf, count, ppos, msg, len);
}

static const struct file_operations mydev_fops = {
    .owner = THIS_MODULE,
    .read  = mydev_read,
};

static void mydev_unregister(void *data)
{
    struct mydev *dev = data;

    misc_deregister(&dev->misc);
}

static int mydev_probe(struct platform_device *pdev)
{
    struct mydev *dev;
    const char *name;
    int ret;

    ret = of_property_read_string(pdev->dev.of_node, "device-name", &name);
    if (ret) {
        dev_err(&pdev->dev, "property device-name missing\n");
        return ret;
    }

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

    ret = devm_add_action_or_reset(&pdev->dev, mydev_unregister, dev);
    if (ret)
        return ret;

    dev_info(&pdev->dev, "created /dev/%s\n", dev->misc.name);
    return 0;
}

static const struct of_device_id mydev_of_match[] = {
    { .compatible = "training,mydevice" },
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
