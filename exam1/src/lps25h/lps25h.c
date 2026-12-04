#include <linux/module.h>
#include <linux/i2c.h>
#include <linux/miscdevice.h>
#include <linux/fs.h>
#include <linux/of.h>
#include <linux/mutex.h>
#include <linux/delay.h>
#include <linux/hwmon.h>

#define LPS25H_WHO_AM_I    0x0F
#define LPS25H_ID          0xBD
#define LPS25H_CTRL_REG1   0x20
#define LPS25H_TEMP_OUT_L  0x2B
#define LPS25H_TEMP_OUT_H  0x2C
#define LPS25H_CTRL1_ON    0x94   /* PD=1, ODR=1Hz, BDU=1 */

struct lps25h {
    struct i2c_client *client;
    struct miscdevice misc;
    struct mutex lock;
};

static int lps25h_read_temp(struct lps25h *lps, int *mdeg)
{
    int lo, hi;
    s16 raw;

    mutex_lock(&lps->lock);
    lo = i2c_smbus_read_byte_data(lps->client, LPS25H_TEMP_OUT_L);
    hi = i2c_smbus_read_byte_data(lps->client, LPS25H_TEMP_OUT_H);
    mutex_unlock(&lps->lock);
    if (lo < 0)
        return lo;
    if (hi < 0)
        return hi;

    raw = (s16)((hi << 8) | lo);
    *mdeg = 42500 + (raw * 25) / 12;   /* 42.5 + raw/480 degC, in milli-degC */
    return 0;
}

/* ---------- char device /dev/lps25h ---------- */
static ssize_t lps25h_read(struct file *file, char __user *ubuf, size_t len, loff_t *off)
{
    struct lps25h *lps = container_of(file->private_data, struct lps25h, misc);
    char buf[16];
    int mdeg, n, ret;

    if (*off)
        return 0;
    ret = lps25h_read_temp(lps, &mdeg);
    if (ret)
        return ret;
    n = scnprintf(buf, sizeof(buf), "%d\n", mdeg);
    return simple_read_from_buffer(ubuf, len, off, buf, n);
}

static const struct file_operations lps25h_fops = {
    .owner = THIS_MODULE,
    .read  = lps25h_read,
};

/* ---------- hwmon: /sys/class/hwmon/hwmonX/temp1_input ---------- */
static umode_t lps25h_is_visible(const void *data, enum hwmon_sensor_types type,
                                 u32 attr, int channel)
{
    return (type == hwmon_temp && attr == hwmon_temp_input) ? 0444 : 0;
}

static int lps25h_hwmon_read(struct device *dev, enum hwmon_sensor_types type,
                             u32 attr, int channel, long *val)
{
    struct lps25h *lps = dev_get_drvdata(dev);
    int mdeg, ret;

    if (type != hwmon_temp || attr != hwmon_temp_input)
        return -EOPNOTSUPP;
    ret = lps25h_read_temp(lps, &mdeg);
    if (ret)
        return ret;
    *val = mdeg;
    return 0;
}

static const struct hwmon_ops lps25h_hwmon_ops = {
    .is_visible = lps25h_is_visible,
    .read       = lps25h_hwmon_read,
};

static const struct hwmon_channel_info * const lps25h_hwmon_info[] = {
    HWMON_CHANNEL_INFO(temp, HWMON_T_INPUT),
    NULL
};

static const struct hwmon_chip_info lps25h_chip_info = {
    .ops  = &lps25h_hwmon_ops,
    .info = lps25h_hwmon_info,
};

/* ---------- I2C driver ---------- */
static int lps25h_probe(struct i2c_client *client)
{
    struct lps25h *lps;
    struct device *hwmon;
    int id, ret;

    id = i2c_smbus_read_byte_data(client, LPS25H_WHO_AM_I);
    if (id != LPS25H_ID) {
        dev_err(&client->dev, "bad WHO_AM_I 0x%02x\n", id);
        return -ENODEV;
    }

    ret = i2c_smbus_write_byte_data(client, LPS25H_CTRL_REG1, LPS25H_CTRL1_ON);
    if (ret)
        return ret;
    msleep(1100);   /* wait first conversion (ODR 1 Hz) */

    lps = devm_kzalloc(&client->dev, sizeof(*lps), GFP_KERNEL);
    if (!lps)
        return -ENOMEM;

    lps->client = client;
    mutex_init(&lps->lock);
    lps->misc.minor  = MISC_DYNAMIC_MINOR;
    lps->misc.name   = "lps25h";
    lps->misc.fops   = &lps25h_fops;
    lps->misc.mode   = 0444;
    lps->misc.parent = &client->dev;

    ret = misc_register(&lps->misc);
    if (ret)
        return ret;

    hwmon = devm_hwmon_device_register_with_info(&client->dev, "lps25h", lps,
                                                 &lps25h_chip_info, NULL);
    if (IS_ERR(hwmon)) {
        misc_deregister(&lps->misc);
        return PTR_ERR(hwmon);
    }

    i2c_set_clientdata(client, lps);
    dev_info(&client->dev, "LPS25H found (id 0x%02x), /dev/lps25h + %s ready\n",
             id, dev_name(hwmon));
    return 0;
}

static void lps25h_remove(struct i2c_client *client)
{
    struct lps25h *lps = i2c_get_clientdata(client);

    misc_deregister(&lps->misc);
    i2c_smbus_write_byte_data(client, LPS25H_CTRL_REG1, 0x00);
    dev_info(&client->dev, "LPS25H removed\n");
}

static const struct of_device_id lps25h_of_match[] = {
    { .compatible = "waddah,lps25h" },
    { }
};
MODULE_DEVICE_TABLE(of, lps25h_of_match);

static const struct i2c_device_id lps25h_id[] = {
    { "lps25h", 0 },
    { }
};
MODULE_DEVICE_TABLE(i2c, lps25h_id);

static struct i2c_driver lps25h_driver = {
    .probe    = lps25h_probe,
    .remove   = lps25h_remove,
    .id_table = lps25h_id,
    .driver   = {
        .name           = "lps25h",
        .of_match_table = lps25h_of_match,
    },
};
module_i2c_driver(lps25h_driver);

MODULE_LICENSE("GPL");
MODULE_AUTHOR("Waddah Trimech");
MODULE_DESCRIPTION("LPS25H temperature driver (hwmon temp1_input + /dev/lps25h, milli-degC)");
