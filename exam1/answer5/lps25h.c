#include <linux/module.h>
#include <linux/i2c.h>
#include <linux/miscdevice.h>
#include <linux/fs.h>
#include <linux/mutex.h>
#include <linux/of.h>

#define LPS25H_WHO_AM_I		0x0F
#define LPS25H_ID		0xBD
#define LPS25H_CTRL_REG1	0x20
#define LPS25H_CTRL_PD_1HZ	0x90	/* PD=1, ODR=1 Hz */
#define LPS25H_TEMP_OUT_L	0x2B
#define LPS25H_AUTO_INC		0x80	/* multi-byte read */

struct lps25h {
	struct i2c_client *client;
	struct miscdevice misc;
	struct mutex lock;
};

/* temperature in millidegrees Celsius: T = 42.5 + raw / 480 */
static int lps25h_read_temp(struct lps25h *d, int *mdeg)
{
	u8 buf[2];
	s16 raw;
	int ret;

	mutex_lock(&d->lock);
	ret = i2c_smbus_read_i2c_block_data(d->client,
			LPS25H_TEMP_OUT_L | LPS25H_AUTO_INC, 2, buf);
	mutex_unlock(&d->lock);
	if (ret < 0)
		return ret;
	if (ret != 2)
		return -EIO;

	raw = (s16)((buf[1] << 8) | buf[0]);
	*mdeg = 42500 + (raw * 1000) / 480;
	return 0;
}

static ssize_t lps25h_read(struct file *f, char __user *ubuf,
			   size_t len, loff_t *off)
{
	struct lps25h *d = container_of(f->private_data, struct lps25h, misc);
	char kbuf[16];
	int mdeg, n, ret;

	if (*off > 0)
		return 0;

	ret = lps25h_read_temp(d, &mdeg);
	if (ret)
		return ret;

	n = scnprintf(kbuf, sizeof(kbuf), "%d\n", mdeg);
	return simple_read_from_buffer(ubuf, len, off, kbuf, n);
}

static const struct file_operations lps25h_fops = {
	.owner = THIS_MODULE,
	.read  = lps25h_read,
};

static void lps25h_power_down(void *data)
{
	i2c_smbus_write_byte_data(data, LPS25H_CTRL_REG1, 0x00);
}

static void lps25h_unregister(void *data)
{
	misc_deregister(data);
}

static int lps25h_probe(struct i2c_client *client)
{
	struct device *dev = &client->dev;
	struct lps25h *d;
	int ret;

	ret = i2c_smbus_read_byte_data(client, LPS25H_WHO_AM_I);
	if (ret < 0)
		return ret;
	if (ret != LPS25H_ID) {
		dev_err(dev, "bad WHO_AM_I 0x%02x\n", ret);
		return -ENODEV;
	}

	ret = i2c_smbus_write_byte_data(client, LPS25H_CTRL_REG1,
					LPS25H_CTRL_PD_1HZ);
	if (ret)
		return ret;
	ret = devm_add_action_or_reset(dev, lps25h_power_down, client);
	if (ret)
		return ret;

	d = devm_kzalloc(dev, sizeof(*d), GFP_KERNEL);
	if (!d)
		return -ENOMEM;
	d->client = client;
	mutex_init(&d->lock);

	d->misc.minor  = MISC_DYNAMIC_MINOR;
	d->misc.name   = "lps25h";
	d->misc.fops   = &lps25h_fops;
	d->misc.parent = dev;
	d->misc.mode   = 0444;

	ret = misc_register(&d->misc);
	if (ret)
		return ret;
	ret = devm_add_action_or_reset(dev, lps25h_unregister, &d->misc);
	if (ret)
		return ret;

	dev_info(dev, "LPS25H ready, /dev/lps25h created\n");
	return 0;
}

static const struct of_device_id lps25h_of_match[] = {
	{ .compatible = "training,lps25h" },
	{ }
};
MODULE_DEVICE_TABLE(of, lps25h_of_match);

static const struct i2c_device_id lps25h_id[] = {
	{ "lps25h" },
	{ }
};
MODULE_DEVICE_TABLE(i2c, lps25h_id);

static struct i2c_driver lps25h_driver = {
	.driver = {
		.name           = "lps25h_training",
		.of_match_table = lps25h_of_match,
	},
	.probe    = lps25h_probe,
	.id_table = lps25h_id,
};
module_i2c_driver(lps25h_driver);

MODULE_LICENSE("GPL");
MODULE_AUTHOR("Jeremy DIEVAL");
MODULE_DESCRIPTION("LPS25H temperature driver");
