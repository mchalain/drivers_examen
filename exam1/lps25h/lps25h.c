#include <linux/module.h>
#include <linux/i2c.h>
#include <linux/of.h>
#include <linux/fs.h>
#include <linux/miscdevice.h>
#include <linux/uaccess.h>
#include <linux/delay.h>
#include <linux/mutex.h>
#include <linux/hwmon.h>

#define LPS25H_WHO_AM_I       0x0F
#define LPS25H_WHO_AM_I_VAL   0xBD
#define LPS25H_CTRL_REG1      0x20
#define LPS25H_CTRL_REG2      0x21
#define LPS25H_TEMP_OUT_L     0x2B
#define LPS25H_TEMP_OUT_H     0x2C

#define CTRL_REG1_PD          0x80
#define CTRL_REG1_BDU         0x04
#define CTRL_REG2_ONE_SHOT    0x01

struct lps25h {
	struct i2c_client *client;
	struct miscdevice misc;
	struct mutex lock;
};

static int lps25h_read_temp(struct lps25h *lps, int *mdeg)
{
	struct i2c_client *client = lps->client;
	int ret, i, low, high;
	s16 raw;

	ret = i2c_smbus_write_byte_data(client, LPS25H_CTRL_REG2, CTRL_REG2_ONE_SHOT);
	if (ret < 0)
		return ret;

	for (i = 0; i < 50; i++) {
		msleep(10);
		ret = i2c_smbus_read_byte_data(client, LPS25H_CTRL_REG2);
		if (ret < 0)
			return ret;
		if ((ret & CTRL_REG2_ONE_SHOT) == 0)
			break;
	}
	if (i == 50)
		return -ETIMEDOUT;

	low = i2c_smbus_read_byte_data(client, LPS25H_TEMP_OUT_L);
	if (low < 0)
		return low;
	high = i2c_smbus_read_byte_data(client, LPS25H_TEMP_OUT_H);
	if (high < 0)
		return high;

	raw = (s16)((high << 8) | low);
	*mdeg = 42500 + (raw * 1000) / 480;
	return 0;
}

/* ---------- /dev/lps25h (char device) ---------- */

static ssize_t lps25h_dev_read(struct file *file, char __user *buf,
			       size_t len, loff_t *ppos)
{
	struct lps25h *lps = container_of(file->private_data, struct lps25h, misc);
	char kbuf[16];
	size_t msg_len;
	int mdeg, ret;

	if (*ppos > 0)
		return 0;

	mutex_lock(&lps->lock);
	ret = lps25h_read_temp(lps, &mdeg);
	mutex_unlock(&lps->lock);
	if (ret < 0)
		return ret;

	msg_len = snprintf(kbuf, sizeof(kbuf), "%d\n", mdeg);
	if (len > msg_len)
		len = msg_len;

	if (copy_to_user(buf, kbuf, len))
		return -EFAULT;

	*ppos += len;
	return len;
}

static const struct file_operations lps25h_fops = {
	.owner = THIS_MODULE,
	.read  = lps25h_dev_read,
};

/* ---------- hwmon (for lm-sensors / fancontrol) ---------- */

static umode_t lps25h_hwmon_is_visible(const void *data,
				       enum hwmon_sensor_types type,
				       u32 attr, int channel)
{
	if (type == hwmon_temp && attr == hwmon_temp_input)
		return 0444;
	return 0;
}

static int lps25h_hwmon_read(struct device *dev, enum hwmon_sensor_types type,
			     u32 attr, int channel, long *val)
{
	struct lps25h *lps = dev_get_drvdata(dev);
	int mdeg, ret;

	if (type != hwmon_temp || attr != hwmon_temp_input)
		return -EOPNOTSUPP;

	mutex_lock(&lps->lock);
	ret = lps25h_read_temp(lps, &mdeg);
	mutex_unlock(&lps->lock);
	if (ret < 0)
		return ret;

	*val = mdeg;
	return 0;
}

static const struct hwmon_ops lps25h_hwmon_ops = {
	.is_visible = lps25h_hwmon_is_visible,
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
	struct device *hwmon_dev;
	int ret;

	ret = i2c_smbus_read_byte_data(client, LPS25H_WHO_AM_I);
	if (ret < 0) {
		dev_err(&client->dev, "cannot read WHO_AM_I (%d)\n", ret);
		return ret;
	}
	if (ret != LPS25H_WHO_AM_I_VAL) {
		dev_err(&client->dev, "bad WHO_AM_I 0x%02x\n", ret);
		return -ENODEV;
	}

	lps = devm_kzalloc(&client->dev, sizeof(*lps), GFP_KERNEL);
	if (!lps)
		return -ENOMEM;

	lps->client = client;
	mutex_init(&lps->lock);

	ret = i2c_smbus_write_byte_data(client, LPS25H_CTRL_REG1,
					CTRL_REG1_PD | CTRL_REG1_BDU);
	if (ret < 0)
		return ret;

	hwmon_dev = devm_hwmon_device_register_with_info(&client->dev, "lps25h",
							 lps, &lps25h_chip_info,
							 NULL);
	if (IS_ERR(hwmon_dev)) {
		i2c_smbus_write_byte_data(client, LPS25H_CTRL_REG1, 0);
		return PTR_ERR(hwmon_dev);
	}

	lps->misc.minor  = MISC_DYNAMIC_MINOR;
	lps->misc.name   = "lps25h";
	lps->misc.fops   = &lps25h_fops;
	lps->misc.parent = &client->dev;

	ret = misc_register(&lps->misc);
	if (ret) {
		i2c_smbus_write_byte_data(client, LPS25H_CTRL_REG1, 0);
		return ret;
	}

	i2c_set_clientdata(client, lps);
	dev_info(&client->dev, "LPS25H found, /dev/lps25h and hwmon created\n");
	return 0;
}

static void lps25h_remove(struct i2c_client *client)
{
	struct lps25h *lps = i2c_get_clientdata(client);

	misc_deregister(&lps->misc);
	i2c_smbus_write_byte_data(client, LPS25H_CTRL_REG1, 0);
	dev_info(&client->dev, "LPS25H powered down, /dev/lps25h removed\n");
}

static const struct of_device_id lps25h_of_match[] = {
	{ .compatible = "raid,lps25h" },
	{ }
};
MODULE_DEVICE_TABLE(of, lps25h_of_match);

static const struct i2c_device_id lps25h_id[] = {
	{ "lps25h", 0 },
	{ }
};
MODULE_DEVICE_TABLE(i2c, lps25h_id);

static struct i2c_driver lps25h_driver = {
	.driver = {
		.name = "lps25h_raid",
		.of_match_table = lps25h_of_match,
	},
	.probe    = lps25h_probe,
	.remove   = lps25h_remove,
	.id_table = lps25h_id,
};
module_i2c_driver(lps25h_driver);

MODULE_LICENSE("GPL");
MODULE_AUTHOR("Mohamed Raid ABADOU");
MODULE_DESCRIPTION("LPS25H temperature driver: /dev/lps25h + hwmon temp1_input (millidegrees)");
