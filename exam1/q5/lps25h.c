/*
 * lps25h : I2C driver for the ST LPS25H temperature sensor.
 *
 * The temperature is exported through two interfaces:
 *  - hwmon (standard): /sys/class/hwmon/hwmonX/temp1_input, milli-degC
 *  - /dev/lps25h      : human readable value in degC
 *
 * The driver only reads the sensor. The fan policy lives in user space
 * (fanctl), so the future fan controller does not depend on this chip.
 */
#include <linux/kernel.h>
#include <linux/module.h>
#include <linux/i2c.h>
#include <linux/fs.h>
#include <linux/miscdevice.h>
#include <linux/uaccess.h>
#include <linux/mutex.h>
#include <linux/hwmon.h>

MODULE_DESCRIPTION("lps25h temperature sensor");
MODULE_AUTHOR("Amr Bensalah");
MODULE_LICENSE("GPL");

#define LPS25H_WHO_AM_I		0x0f
#define LPS25H_WHO_AM_I_VAL	0xbd
#define LPS25H_CTRL_REG1	0x20
#define LPS25H_PD_ODR1_BDU	0x94	/* active, 1 Hz, block data update */
#define LPS25H_TEMP_OUT_L	0x2b
#define LPS25H_AUTOINC		0x80	/* MSB of sub-address */

struct lps25h {
	struct i2c_client *client;
	struct miscdevice misc;
	struct mutex lock;
};

/* returns the temperature in milli-degrees Celsius */
static int lps25h_read_temp(struct lps25h *st, int *temp_mc)
{
	int ret;
	s16 raw;

	mutex_lock(&st->lock);
	ret = i2c_smbus_read_word_data(st->client,
				       LPS25H_TEMP_OUT_L | LPS25H_AUTOINC);
	mutex_unlock(&st->lock);
	if (ret < 0)
		return ret;

	raw = (s16)ret;
	/* datasheet: T(degC) = 42.5 + raw / 480 */
	*temp_mc = 42500 + (int)raw * 1000 / 480;
	return 0;
}

/* ---------- hwmon interface ---------- */

static umode_t lps25h_hwmon_is_visible(const void *data,
				       enum hwmon_sensor_types type,
				       u32 attr, int channel)
{
	if (type == hwmon_temp && attr == hwmon_temp_input)
		return 0444;
	return 0;
}

static int lps25h_hwmon_read(struct device *dev,
			     enum hwmon_sensor_types type,
			     u32 attr, int channel, long *val)
{
	struct lps25h *st = dev_get_drvdata(dev);
	int temp_mc, ret;

	if (type != hwmon_temp || attr != hwmon_temp_input)
		return -EOPNOTSUPP;

	ret = lps25h_read_temp(st, &temp_mc);
	if (ret)
		return ret;
	*val = temp_mc;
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

/* ---------- /dev/lps25h interface ---------- */

static ssize_t lps25h_read(struct file *file, char __user *buf,
			   size_t count, loff_t *ppos)
{
	struct miscdevice *misc = file->private_data;
	struct lps25h *st = container_of(misc, struct lps25h, misc);
	char kbuf[32];
	int temp_mc, whole, frac, len, ret;
	const char *sign;

	if (*ppos > 0)
		return 0;			/* end of file */

	ret = lps25h_read_temp(st, &temp_mc);
	if (ret)
		return ret;

	whole = temp_mc / 1000;
	frac  = temp_mc % 1000;
	if (frac < 0)
		frac = -frac;
	sign = (temp_mc < 0 && whole == 0) ? "-" : "";

	len = scnprintf(kbuf, sizeof(kbuf), "%s%d.%03d\n", sign, whole, frac);
	if (count > len)
		count = len;
	if (copy_to_user(buf, kbuf, count))
		return -EFAULT;

	*ppos += count;
	return count;
}

static const struct file_operations lps25h_fops = {
	.owner = THIS_MODULE,
	.read  = lps25h_read,
};

/* ---------- probe / remove ---------- */

static int lps25h_probe(struct i2c_client *client)
{
	struct device *dev = &client->dev;
	struct device *hwmon;
	struct lps25h *st;
	int ret;

	st = devm_kzalloc(dev, sizeof(*st), GFP_KERNEL);
	if (!st)
		return -ENOMEM;

	st->client = client;
	mutex_init(&st->lock);

	ret = i2c_smbus_read_byte_data(client, LPS25H_WHO_AM_I);
	if (ret < 0)
		return dev_err_probe(dev, ret, "cannot read WHO_AM_I\n");
	if (ret != LPS25H_WHO_AM_I_VAL) {
		dev_err(dev, "bad WHO_AM_I: got %#x, expected %#x\n",
			ret, LPS25H_WHO_AM_I_VAL);
		return -ENODEV;
	}
	dev_info(dev, "LPS25H found at %#x (WHO_AM_I %#x)\n",
		 client->addr, ret);

	/* power up the sensor */
	ret = i2c_smbus_write_byte_data(client, LPS25H_CTRL_REG1,
					LPS25H_PD_ODR1_BDU);
	if (ret < 0)
		return dev_err_probe(dev, ret, "cannot power up\n");

	i2c_set_clientdata(client, st);

	/* standard interface: hwmon */
	hwmon = devm_hwmon_device_register_with_info(dev, "lps25h", st,
						     &lps25h_chip_info, NULL);
	if (IS_ERR(hwmon))
		return dev_err_probe(dev, PTR_ERR(hwmon),
				     "cannot register hwmon\n");
	dev_info(dev, "hwmon device %s registered\n", dev_name(hwmon));

	/* simple interface: /dev/lps25h */
	st->misc.minor  = MISC_DYNAMIC_MINOR;
	st->misc.name   = "lps25h";
	st->misc.fops   = &lps25h_fops;
	st->misc.parent = dev;

	ret = misc_register(&st->misc);
	if (ret)
		return ret;

	dev_info(dev, "/dev/lps25h created\n");
	return 0;
}

static void lps25h_remove(struct i2c_client *client)
{
	struct lps25h *st = i2c_get_clientdata(client);

	misc_deregister(&st->misc);
	/* power down the sensor */
	i2c_smbus_write_byte_data(client, LPS25H_CTRL_REG1, 0x00);
	dev_info(&client->dev, "removed\n");
}

static const struct of_device_id lps25h_of_match[] = {
	{ .compatible = "training,lps25h" },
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
		.name = "lps25h",
		.of_match_table = lps25h_of_match,
	},
	.probe    = lps25h_probe,
	.remove   = lps25h_remove,
	.id_table = lps25h_id,
};

module_i2c_driver(lps25h_driver);
