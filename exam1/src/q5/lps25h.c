#include <linux/module.h>
#include <linux/i2c.h>
#include <linux/of.h>
#include <linux/hwmon.h>
#include <linux/delay.h>

#define REG_WHO_AM_I	0x0F
#define REG_CTRL1	0x20
#define REG_TEMP_OUT_L	0x2B
#define WHO_AM_I_ID	0xBD
#define CTRL1_PD	0x80
#define CTRL1_ODR_1HZ	0x10
#define CTRL1_BDU	0x04

static umode_t lps_is_visible(const void *data, enum hwmon_sensor_types type,
			      u32 attr, int channel)
{
	if (type == hwmon_temp && attr == hwmon_temp_input)
		return 0444;
	return 0;
}

static int lps_read(struct device *dev, enum hwmon_sensor_types type,
		    u32 attr, int channel, long *val)
{
	struct i2c_client *client = dev_get_drvdata(dev);
	u8 buf[2];
	s16 raw;
	int ret;

	if (type != hwmon_temp || attr != hwmon_temp_input)
		return -EOPNOTSUPP;

	ret = i2c_smbus_read_i2c_block_data(client, REG_TEMP_OUT_L | 0x80, 2, buf);
	if (ret != 2)
		return ret < 0 ? ret : -EIO;
	raw = (s16)((buf[1] << 8) | buf[0]);
	/* T(C) = 42.5 + raw / 480, in millidegrees C */
	*val = 42500 + ((int)raw * 1000) / 480;
	return 0;
}

static const struct hwmon_channel_info *const lps_info[] = {
	HWMON_CHANNEL_INFO(temp, HWMON_T_INPUT),
	NULL
};

static const struct hwmon_ops lps_hwmon_ops = {
	.is_visible = lps_is_visible,
	.read = lps_read,
};

static const struct hwmon_chip_info lps_chip_info = {
	.ops = &lps_hwmon_ops,
	.info = lps_info,
};

static int lps_probe(struct i2c_client *client)
{
	struct device *hwmon_dev;
	int id, ret;

	id = i2c_smbus_read_byte_data(client, REG_WHO_AM_I);
	if (id < 0)
		return id;
	if (id != WHO_AM_I_ID) {
		dev_err(&client->dev, "bad WHO_AM_I: 0x%02x\n", id);
		return -ENODEV;
	}

	ret = i2c_smbus_write_byte_data(client, REG_CTRL1,
					CTRL1_PD | CTRL1_ODR_1HZ | CTRL1_BDU);
	if (ret)
		return ret;
	msleep(1100);

	hwmon_dev = devm_hwmon_device_register_with_info(&client->dev, "lps25h",
							 client, &lps_chip_info, NULL);
	if (IS_ERR(hwmon_dev))
		return PTR_ERR(hwmon_dev);

	dev_info(&client->dev, "LPS25H found, hwmon temp1_input (millidegrees C)\n");
	return 0;
}

static void lps_remove(struct i2c_client *client)
{
	i2c_smbus_write_byte_data(client, REG_CTRL1, 0);
}

static const struct of_device_id lps_of_match[] = {
	{ .compatible = "training,lps25h" },
	{ }
};
MODULE_DEVICE_TABLE(of, lps_of_match);

static const struct i2c_device_id lps_id[] = {
	{ "lps25h_training" },
	{ }
};
MODULE_DEVICE_TABLE(i2c, lps_id);

static struct i2c_driver lps_driver = {
	.driver = {
		.name = "lps25h_training",
		.of_match_table = lps_of_match,
	},
	.probe    = lps_probe,
	.remove   = lps_remove,
	.id_table = lps_id,
};
module_i2c_driver(lps_driver);
MODULE_LICENSE("GPL");
MODULE_AUTHOR("Ejub Ahmeti");
MODULE_DESCRIPTION("LPS25H temperature driver (hwmon)");
