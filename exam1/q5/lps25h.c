#include <linux/module.h>
#include <linux/i2c.h>
#include <linux/hwmon.h>
#include <linux/of.h>
#include <linux/mod_devicetable.h>

MODULE_LICENSE("GPL");
MODULE_AUTHOR("Yacine AMARA");
MODULE_DESCRIPTION("LPS25H temperature driver (hwmon)");

#define LPS25H_WHO_AM_I		0x0F
#define LPS25H_WHO_AM_I_VAL	0xBD
#define LPS25H_CTRL_REG1	0x20
#define LPS25H_TEMP_OUT_L	0x2B
#define LPS25H_TEMP_OUT_H	0x2C

/* PD=1 (power on), ODR=001 (1 Hz), BDU=1 (block data update) */
#define LPS25H_CTRL1_ON		0x94
#define LPS25H_CTRL1_OFF	0x00

static int lps25h_read_temp(struct i2c_client *client, long *mdeg)
{
	int lo, hi;
	s16 raw;

	lo = i2c_smbus_read_byte_data(client, LPS25H_TEMP_OUT_L);
	if (lo < 0)
		return lo;
	hi = i2c_smbus_read_byte_data(client, LPS25H_TEMP_OUT_H);
	if (hi < 0)
		return hi;

	raw = (s16)((hi << 8) | lo);
	/* datasheet: T(degC) = 42.5 + raw / 480  ->  millidegrees */
	*mdeg = 42500 + ((long)raw * 25) / 12;
	return 0;
}

static umode_t lps25h_is_visible(const void *data, enum hwmon_sensor_types type,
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

	if (type == hwmon_temp && attr == hwmon_temp_input)
		return lps25h_read_temp(client, val);
	return -EOPNOTSUPP;
}

static const struct hwmon_ops lps25h_hwmon_ops = {
	.is_visible = lps25h_is_visible,
	.read       = lps25h_read,
};

static const struct hwmon_channel_info * const lps25h_info[] = {
	HWMON_CHANNEL_INFO(temp, HWMON_T_INPUT),
	NULL
};

static const struct hwmon_chip_info lps25h_chip_info = {
	.ops  = &lps25h_hwmon_ops,
	.info = lps25h_info,
};

static void lps25h_power_off(void *data)
{
	i2c_smbus_write_byte_data(data, LPS25H_CTRL_REG1, LPS25H_CTRL1_OFF);
}

static int lps25h_probe(struct i2c_client *client)
{
	struct device *dev = &client->dev;
	struct device *hwmon;
	int ret;

	ret = i2c_smbus_read_byte_data(client, LPS25H_WHO_AM_I);
	if (ret < 0)
		return ret;
	if (ret != LPS25H_WHO_AM_I_VAL) {
		dev_err(dev, "bad WHO_AM_I 0x%02x\n", ret);
		return -ENODEV;
	}

	ret = i2c_smbus_write_byte_data(client, LPS25H_CTRL_REG1, LPS25H_CTRL1_ON);
	if (ret < 0)
		return ret;

	ret = devm_add_action_or_reset(dev, lps25h_power_off, client);
	if (ret)
		return ret;

	hwmon = devm_hwmon_device_register_with_info(dev, "lps25h", client,
						     &lps25h_chip_info, NULL);
	if (IS_ERR(hwmon))
		return PTR_ERR(hwmon);

	dev_info(dev, "LPS25H ready, hwmon %s\n", dev_name(hwmon));
	return 0;
}

static const struct of_device_id lps25h_of_match[] = {
	{ .compatible = "yacine,lps25h" },
	{ }
};
MODULE_DEVICE_TABLE(of, lps25h_of_match);

static const struct i2c_device_id lps25h_id[] = {
	{ "lps25h_yacine" },
	{ }
};
MODULE_DEVICE_TABLE(i2c, lps25h_id);

static struct i2c_driver lps25h_driver = {
	.driver = {
		.name           = "lps25h",
		.of_match_table = lps25h_of_match,
	},
	.probe    = lps25h_probe,
	.id_table = lps25h_id,
};
module_i2c_driver(lps25h_driver);
