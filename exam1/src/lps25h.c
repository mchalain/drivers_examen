// SPDX-License-Identifier: GPL-2.0
#include <linux/module.h>
#include <linux/i2c.h>
#include <linux/of.h>
#include <linux/hwmon.h>
#include <linux/delay.h>

#define LPS25H_WHO_AM_I		0x0F
#define LPS25H_WHO_AM_I_VAL	0xBD
#define LPS25H_CTRL_REG1	0x20
#define LPS25H_TEMP_OUT_L	0x2B
#define LPS25H_AUTO_INC		0x80

/* PD=1 (actif), ODR=25 Hz, BDU=1 */
#define LPS25H_CTRL1_ACTIVE	0xC4

static umode_t lps25h_is_visible(const void *data,
				 enum hwmon_sensor_types type,
				 u32 attr, int channel)
{
	if (type == hwmon_temp && attr == hwmon_temp_input)
		return 0444;
	return 0;
}

static int lps25h_read(struct device *dev, enum hwmon_sensor_types type,
		       u32 attr, int channel, long *val)
{
	struct i2c_client *client = dev_get_drvdata(dev);
	u8 buf[2];
	s16 raw;
	int ret;

	if (type != hwmon_temp || attr != hwmon_temp_input)
		return -EOPNOTSUPP;

	ret = i2c_smbus_read_i2c_block_data(client,
					    LPS25H_TEMP_OUT_L | LPS25H_AUTO_INC,
					    sizeof(buf), buf);
	if (ret < 0)
		return ret;
	if (ret != sizeof(buf))
		return -EIO;

	raw = (s16)((buf[1] << 8) | buf[0]);
	/* T(C) = 42.5 + raw / 480  ->  en millidegres */
	*val = 42500 + DIV_ROUND_CLOSEST((long)raw * 1000, 480);
	return 0;
}

static const struct hwmon_ops lps25h_hwmon_ops = {
	.is_visible = lps25h_is_visible,
	.read = lps25h_read,
};

static const struct hwmon_channel_info * const lps25h_info[] = {
	HWMON_CHANNEL_INFO(temp, HWMON_T_INPUT),
	NULL
};

static const struct hwmon_chip_info lps25h_chip_info = {
	.ops = &lps25h_hwmon_ops,
	.info = lps25h_info,
};

static int lps25h_probe(struct i2c_client *client)
{
	struct device *hwmon_dev;
	int id, ret;

	id = i2c_smbus_read_byte_data(client, LPS25H_WHO_AM_I);
	if (id < 0)
		return id;
	if (id != LPS25H_WHO_AM_I_VAL) {
		dev_err(&client->dev, "unexpected WHO_AM_I: 0x%02x\n", id);
		return -ENODEV;
	}

	ret = i2c_smbus_write_byte_data(client, LPS25H_CTRL_REG1,
					LPS25H_CTRL1_ACTIVE);
	if (ret)
		return ret;
	msleep(100);	/* premiere mesure a 25 Hz */

	hwmon_dev = devm_hwmon_device_register_with_info(&client->dev,
							 "lps25h", client,
							 &lps25h_chip_info,
							 NULL);
	if (IS_ERR(hwmon_dev))
		return PTR_ERR(hwmon_dev);

	dev_info(&client->dev, "LPS25H temperature sensor ready\n");
	return 0;
}

static void lps25h_remove(struct i2c_client *client)
{
	i2c_smbus_write_byte_data(client, LPS25H_CTRL_REG1, 0);
}

static const struct i2c_device_id lps25h_id[] = {
	{ "lps25h" },
	{ }
};
MODULE_DEVICE_TABLE(i2c, lps25h_id);

static const struct of_device_id lps25h_of_match[] = {
	{ .compatible = "training,lps25h" },
	{ }
};
MODULE_DEVICE_TABLE(of, lps25h_of_match);

static struct i2c_driver lps25h_driver = {
	.driver = {
		.name = "lps25h",
		.of_match_table = lps25h_of_match,
	},
	.probe = lps25h_probe,
	.remove = lps25h_remove,
	.id_table = lps25h_id,
};
module_i2c_driver(lps25h_driver);

MODULE_LICENSE("GPL");
MODULE_AUTHOR("Candidat");
MODULE_DESCRIPTION("LPS25H temperature driver (hwmon)");