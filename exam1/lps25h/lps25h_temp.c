#include <linux/module.h>
#include <linux/i2c.h>
#include <linux/of.h>
#include <linux/fs.h>
#include <linux/miscdevice.h>
#include <linux/mutex.h>
#include <linux/slab.h>

#define LPS25H_WHO_AM_I		0x0F
#define LPS25H_ID		0xBD
#define LPS25H_CTRL_REG1	0x20
#define LPS25H_TEMP_OUT_L	0x2B
#define LPS25H_TEMP_OUT_H	0x2C
#define CTRL1_PD		0x80	/* power on */
#define CTRL1_ODR_1HZ		0x10	/* 1 Hz */
#define CTRL1_BDU		0x04	/* block data update */

struct lps25h {
	struct i2c_client *client;
	struct miscdevice misc;
	struct mutex lock;
};

/* temperature in milli-degrees Celsius: T = 42.5 + raw / 480 */
static int lps25h_read_temp(struct lps25h *dev, int *mdeg)
{
	int lo, hi;
	s16 raw;

	mutex_lock(&dev->lock);
	lo = i2c_smbus_read_byte_data(dev->client, LPS25H_TEMP_OUT_L);
	hi = i2c_smbus_read_byte_data(dev->client, LPS25H_TEMP_OUT_H);
	mutex_unlock(&dev->lock);

	if (lo < 0)
		return lo;
	if (hi < 0)
		return hi;

	raw = (s16)((hi << 8) | lo);
	*mdeg = 42500 + ((int)raw * 25) / 12;
	return 0;
}

#include <linux/hwmon.h>

static umode_t lps25h_is_visible(const void *data,
				 enum hwmon_sensor_types type,
				 u32 attr, int channel)
{
	return 0444;
}

static int lps25h_hwmon_read(struct device *hdev, enum hwmon_sensor_types type,
			     u32 attr, int channel, long *val)
{
	struct lps25h *dev = dev_get_drvdata(hdev);
	int mdeg, ret;

	if (type != hwmon_temp || attr != hwmon_temp_input)
		return -EOPNOTSUPP;
	ret = lps25h_read_temp(dev, &mdeg);
	if (ret)
		return ret;
	*val = mdeg;	/* hwmon unit: milli-degrees Celsius */
	return 0;
}

static const struct hwmon_ops lps25h_hwmon_ops = {
	.is_visible = lps25h_is_visible,
	.read = lps25h_hwmon_read,
};

static const struct hwmon_channel_info * const lps25h_info[] = {
	HWMON_CHANNEL_INFO(temp, HWMON_T_INPUT),
	NULL
};

static const struct hwmon_chip_info lps25h_chip_info = {
	.ops = &lps25h_hwmon_ops,
	.info = lps25h_info,
};

static ssize_t lps25h_read(struct file *file, char __user *buf,
			   size_t len, loff_t *off)
{
	struct lps25h *dev = container_of(file->private_data,
					  struct lps25h, misc);
	char kbuf[16];
	int mdeg, n, ret;

	if (*off)		/* one value per open: cat stops */
		return 0;

	ret = lps25h_read_temp(dev, &mdeg);
	if (ret)
		return ret;

	n = scnprintf(kbuf, sizeof(kbuf), "%d\n", mdeg);
	/* kernel buffer + copy_to_user */
	return simple_read_from_buffer(buf, len, off, kbuf, n);
}

static const struct file_operations lps25h_fops = {
	.owner = THIS_MODULE,
	.read  = lps25h_read,
};

static int lps25h_probe(struct i2c_client *client)
{
	struct lps25h *dev;
	struct device *hwmon;
	int id, ret;

	id = i2c_smbus_read_byte_data(client, LPS25H_WHO_AM_I);
	if (id < 0)
		return id;
	if (id != LPS25H_ID) {
		dev_err(&client->dev, "bad WHO_AM_I 0x%02x\n", id);
		return -ENODEV;
	}

	ret = i2c_smbus_write_byte_data(client, LPS25H_CTRL_REG1,
					CTRL1_PD | CTRL1_ODR_1HZ | CTRL1_BDU);
	if (ret)
		return ret;

	dev = devm_kzalloc(&client->dev, sizeof(*dev), GFP_KERNEL);
	if (!dev)
		return -ENOMEM;

	dev->client = client;
	mutex_init(&dev->lock);
	dev->misc.minor  = MISC_DYNAMIC_MINOR;
	dev->misc.name   = "lps25h";		/* -> /dev/lps25h */
	dev->misc.fops   = &lps25h_fops;
	dev->misc.parent = &client->dev;
	i2c_set_clientdata(client, dev);

	hwmon = devm_hwmon_device_register_with_info(&client->dev, "lps25h",
						     dev, &lps25h_chip_info, NULL);
	if (IS_ERR(hwmon))
		return PTR_ERR(hwmon);

	ret = misc_register(&dev->misc);
	if (ret)
		return ret;

	dev_info(&client->dev, "LPS25H found (WHO_AM_I=0x%02x), /dev/lps25h created\n", id);
	return 0;
}

/* kernel >= 6.1: i2c remove returns void */
static void lps25h_remove(struct i2c_client *client)
{
	struct lps25h *dev = i2c_get_clientdata(client);

	misc_deregister(&dev->misc);
	i2c_smbus_write_byte_data(client, LPS25H_CTRL_REG1, 0); /* power down */
	dev_info(&client->dev, "/dev/lps25h removed\n");
}

static const struct of_device_id lps25h_of_match[] = {
	{ .compatible = "kherradji,lps25h" },
	{ }
};
MODULE_DEVICE_TABLE(of, lps25h_of_match);

static const struct i2c_device_id lps25h_id[] = {
	{ "lps25h_temp", 0 },
	{ }
};
MODULE_DEVICE_TABLE(i2c, lps25h_id);

static struct i2c_driver lps25h_driver = {
	.probe    = lps25h_probe,
	.remove   = lps25h_remove,
	.id_table = lps25h_id,
	.driver   = {
		.name = "lps25h_temp",
		.of_match_table = lps25h_of_match,
	},
};
module_i2c_driver(lps25h_driver);

MODULE_LICENSE("GPL");
MODULE_AUTHOR("Kherradji");
MODULE_DESCRIPTION("LPS25H temperature driver (/dev/lps25h, milli-degC)");
