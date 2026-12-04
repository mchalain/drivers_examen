// SPDX-License-Identifier: GPL-2.0
#include <linux/module.h>
#include <linux/i2c.h>
#include <linux/miscdevice.h>
#include <linux/fs.h>
#include <linux/uaccess.h>
#include <linux/mutex.h>
#include <linux/of.h>

#define LPS25H_WHO_AM_I      0x0F
#define LPS25H_CTRL_REG1     0x20
#define LPS25H_TEMP_OUT_L    0x2B
#define LPS25H_ID            0xBD

#define CTRL1_PD             0x80   /* active mode */
#define CTRL1_ODR_1HZ        0x10   /* ODR = 001 -> 1 Hz */
#define CTRL1_BDU            0x04   /* block data update */

#define I2C_AUTO_INC         0x80   /* MSB du sub-address */

struct lps25h {
	struct i2c_client *client;
	struct miscdevice misc;
	struct mutex lock;
};

/* Retourne la température en milli-degrés Celsius */
static int lps25h_read_temp(struct lps25h *dev, int *mdeg)
{
	u8 buf[2];
	s16 raw;
	int ret;

	ret = i2c_smbus_read_i2c_block_data(dev->client,
			LPS25H_TEMP_OUT_L | I2C_AUTO_INC, 2, buf);
	if (ret < 0)
		return ret;
	if (ret != 2)
		return -EIO;

	raw = (s16)((buf[1] << 8) | buf[0]);
	/* T(°C) = 42.5 + TEMP_OUT / 480 */
	*mdeg = 42500 + (raw * 1000) / 480;
	return 0;
}

static ssize_t lps25h_read(struct file *file, char __user *ubuf,
			   size_t count, loff_t *ppos)
{
	struct miscdevice *misc = file->private_data;
	struct lps25h *dev = container_of(misc, struct lps25h, misc);
	char out[32];
	int mdeg, len, ret;

	if (*ppos > 0)
		return 0;	/* EOF au 2e read, comme cat l'attend */

	mutex_lock(&dev->lock);
	ret = lps25h_read_temp(dev, &mdeg);
	mutex_unlock(&dev->lock);
	if (ret)
		return ret;

	len = scnprintf(out, sizeof(out), "%s%d.%03d\n",
			mdeg < 0 ? "-" : "", abs(mdeg) / 1000, abs(mdeg) % 1000);
	if (count < len)
		return -EINVAL;
	if (copy_to_user(ubuf, out, len))
		return -EFAULT;

	*ppos += len;
	return len;
}

static const struct file_operations lps25h_fops = {
	.owner = THIS_MODULE,
	.read  = lps25h_read,
	.llseek = noop_llseek,
};

static int lps25h_probe(struct i2c_client *client)
{
	struct lps25h *dev;
	int id, ret;

	id = i2c_smbus_read_byte_data(client, LPS25H_WHO_AM_I);
	if (id < 0)
		return id;
	if (id != LPS25H_ID) {
		dev_err(&client->dev, "bad WHO_AM_I: 0x%02x\n", id);
		return -ENODEV;
	}

	dev = devm_kzalloc(&client->dev, sizeof(*dev), GFP_KERNEL);
	if (!dev)
		return -ENOMEM;

	dev->client = client;
	mutex_init(&dev->lock);

	/* Sortie du power-down, 1 Hz, BDU actif */
	ret = i2c_smbus_write_byte_data(client, LPS25H_CTRL_REG1,
			CTRL1_PD | CTRL1_ODR_1HZ | CTRL1_BDU);
	if (ret)
		return ret;

	dev->misc.minor = MISC_DYNAMIC_MINOR;
	dev->misc.name  = "lps25h";
	dev->misc.fops  = &lps25h_fops;
	dev->misc.parent = &client->dev;

	ret = misc_register(&dev->misc);
	if (ret)
		return ret;

	i2c_set_clientdata(client, dev);
	dev_info(&client->dev, "LPS25H ready, /dev/lps25h created\n");
	return 0;
}

static void lps25h_remove(struct i2c_client *client)
{
	struct lps25h *dev = i2c_get_clientdata(client);

	misc_deregister(&dev->misc);
	i2c_smbus_write_byte_data(client, LPS25H_CTRL_REG1, 0); /* power-down */
}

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
	.probe  = lps25h_probe,
	.remove = lps25h_remove,
};
module_i2c_driver(lps25h_driver);

MODULE_AUTHOR("Antoine PERRETTE");
MODULE_DESCRIPTION("LPS25H temperature driver");
MODULE_LICENSE("GPL");
