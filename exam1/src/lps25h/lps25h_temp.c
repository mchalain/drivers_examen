#include <linux/module.h>
#include <linux/i2c.h>
#include <linux/hwmon.h>
#include <linux/of.h>

#define LPS25H_WHO_AM_I		0x0F
#define LPS25H_WHO_AM_I_VAL	0xBD
#define LPS25H_CTRL_REG1	0x20
#define LPS25H_CTRL_REG1_ON	0x90	/* PD=1 (active), ODR=1Hz */
#define LPS25H_TEMP_OUT_L	0x2B
#define LPS25H_AUTO_INC		0x80	/* MSB=1 : auto-increment */

static int lps25h_read_temp(struct i2c_client *client, long *mdeg)
{
	u8 buf[2];
	s16 raw;
	int ret;

	ret = i2c_smbus_read_i2c_block_data(client,
			LPS25H_TEMP_OUT_L | LPS25H_AUTO_INC, 2, buf);
	if (ret < 0)
		return ret;
	if (ret != 2)
		return -EIO;

	raw = (s16)((buf[1] << 8) | buf[0]);
	/* Datasheet : T(°C) = 42.5 + raw / 480  ->  m°C = 42500 + raw * 25 / 12 */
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
	struct device *dev = &client->dev;
	struct device *hwmon;
	int ret;

	ret = i2c_smbus_read_byte_data(client, LPS25H_WHO_AM_I);
	if (ret < 0)
		return ret;
	if (ret != LPS25H_WHO_AM_I_VAL) {
		dev_err(dev, "bad WHO_AM_I: 0x%02x\n", ret);
		return -ENODEV;
	}

	ret = i2c_smbus_write_byte_data(client, LPS25H_CTRL_REG1,
					LPS25H_CTRL_REG1_ON);
	if (ret < 0)
		return ret;

	hwmon = devm_hwmon_device_register_with_info(dev, "lps25h", client,
						     &lps25h_chip_info, NULL);
	if (IS_ERR(hwmon))
		return PTR_ERR(hwmon);

	dev_info(dev, "LPS25H temperature sensor ready\n");
	return 0;
}

static const struct of_device_id lps25h_of_match[] = {
	{ .compatible = "depierre,lps25h-temp" },
	{ }
};
MODULE_DEVICE_TABLE(of, lps25h_of_match);

static const struct i2c_device_id lps25h_id[] = {
	{ "lps25h-temp" },
	{ }
};
MODULE_DEVICE_TABLE(i2c, lps25h_id);

static struct i2c_driver lps25h_driver = {
	.driver = {
		.name = "lps25h_temp",
		.of_match_table = lps25h_of_match,
	},
	.probe = lps25h_probe,
	.id_table = lps25h_id,
};
module_i2c_driver(lps25h_driver);

MODULE_LICENSE("GPL");
MODULE_AUTHOR("Alan Depierre");
MODULE_DESCRIPTION("LPS25H temperature hwmon driver");
