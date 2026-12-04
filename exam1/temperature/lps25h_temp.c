// SPDX-License-Identifier: GPL-2.0
/*
 * LPS25H temperature driver: exposes /dev/<label> (label comes from the
 * device tree) and returns the temperature in milli-degrees Celsius.
 */
#include <linux/delay.h>
#include <linux/fs.h>
#include <linux/i2c.h>
#include <linux/miscdevice.h>
#include <linux/module.h>
#include <linux/mutex.h>
#include <linux/of.h>
#include <linux/property.h>
#include <linux/slab.h>

#define LPS25H_WHO_AM_I		0x0F
#define LPS25H_ID		0xBD
#define LPS25H_CTRL_REG1	0x20
#define LPS25H_STATUS_REG	0x27
#define LPS25H_TEMP_OUT_L	0x2B	/* TEMP_OUT_H is 0x2C */

#define LPS25H_AUTO_INC		0x80	/* MSB of the sub-address */

#define CTRL1_PD		BIT(7)	/* power on */
#define CTRL1_ODR_25HZ		(0x4 << 4)
#define CTRL1_BDU		BIT(2)	/* block data update */
#define STATUS_T_DA		BIT(0)	/* temperature data available */

struct lps25h {
	struct i2c_client *client;
	struct miscdevice misc;
	struct mutex lock;
};

/* T(degC) = 42.5 + raw / 480 */
static int lps25h_get_temp(struct lps25h *lps, int *mdegc)
{
	int ret, i;

	mutex_lock(&lps->lock);

	for (i = 0; i < 20; i++) {
		ret = i2c_smbus_read_byte_data(lps->client, LPS25H_STATUS_REG);
		if (ret < 0)
			goto out;
		if (ret & STATUS_T_DA)
			break;
		msleep(10);
	}
	if (i == 20) {
		ret = -EAGAIN;
		goto out;
	}

	/* little endian word: TEMP_OUT_L then TEMP_OUT_H */
	ret = i2c_smbus_read_word_data(lps->client,
				       LPS25H_TEMP_OUT_L | LPS25H_AUTO_INC);
	if (ret < 0)
		goto out;

	*mdegc = 42500 + DIV_ROUND_CLOSEST((s16)ret * 1000, 480);
	ret = 0;
out:
	mutex_unlock(&lps->lock);
	return ret;
}

static ssize_t lps25h_read(struct file *file, char __user *buf,
			   size_t count, loff_t *ppos)
{
	struct miscdevice *misc = file->private_data;
	struct lps25h *lps = container_of(misc, struct lps25h, misc);
	char str[16];
	int temp, len, ret;

	if (*ppos)	/* second read of "cat": EOF */
		return 0;

	ret = lps25h_get_temp(lps, &temp);
	if (ret)
		return ret;

	len = scnprintf(str, sizeof(str), "%d\n", temp);
	return simple_read_from_buffer(buf, count, ppos, str, len);
}

static const struct file_operations lps25h_fops = {
	.owner = THIS_MODULE,
	.read = lps25h_read,
};

static int lps25h_probe(struct i2c_client *client)
{
	struct device *dev = &client->dev;
	struct lps25h *lps;
	const char *name = "lps25h";
	int ret;

	ret = i2c_smbus_read_byte_data(client, LPS25H_WHO_AM_I);
	if (ret < 0)
		return ret;
	if (ret != LPS25H_ID) {
		dev_err(dev, "unexpected WHO_AM_I 0x%02x\n", ret);
		return -ENODEV;
	}

	lps = devm_kzalloc(dev, sizeof(*lps), GFP_KERNEL);
	if (!lps)
		return -ENOMEM;

	/* device name is set in the device tree overlay */
	device_property_read_string(dev, "label", &name);

	lps->client = client;
	mutex_init(&lps->lock);
	lps->misc.minor = MISC_DYNAMIC_MINOR;
	lps->misc.name = devm_kstrdup(dev, name, GFP_KERNEL);
	lps->misc.fops = &lps25h_fops;
	if (!lps->misc.name)
		return -ENOMEM;

	ret = i2c_smbus_write_byte_data(client, LPS25H_CTRL_REG1,
					CTRL1_PD | CTRL1_ODR_25HZ | CTRL1_BDU);
	if (ret)
		return ret;

	ret = misc_register(&lps->misc);
	if (ret) {
		i2c_smbus_write_byte_data(client, LPS25H_CTRL_REG1, 0);
		return ret;
	}

	i2c_set_clientdata(client, lps);
	dev_info(dev, "created /dev/%s\n", lps->misc.name);
	return 0;
}

static void lps25h_remove(struct i2c_client *client)
{
	struct lps25h *lps = i2c_get_clientdata(client);

	misc_deregister(&lps->misc);
	i2c_smbus_write_byte_data(client, LPS25H_CTRL_REG1, 0); /* power down */
}

static const struct of_device_id lps25h_of_match[] = {
	{ .compatible = "exam,lps25h" },
	{ }
};
MODULE_DEVICE_TABLE(of, lps25h_of_match);

static const struct i2c_device_id lps25h_id[] = {
	{ "lps25h_temp" },
	{ }
};
MODULE_DEVICE_TABLE(i2c, lps25h_id);

static struct i2c_driver lps25h_driver = {
	.driver = {
		.name = "lps25h_temp",
		.of_match_table = lps25h_of_match,
	},
	.probe = lps25h_probe,
	.remove = lps25h_remove,
	.id_table = lps25h_id,
};
module_i2c_driver(lps25h_driver);

MODULE_DESCRIPTION("LPS25H temperature sensor driver");
MODULE_LICENSE("GPL");
