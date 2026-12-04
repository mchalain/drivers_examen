#include <linux/module.h>
#include <linux/i2c.h>
#include <linux/miscdevice.h>
#include <linux/fs.h>
#include <linux/of.h>
#include <linux/kernel.h>

#define REG_WHO_AM_I   0x0F
#define REG_CTRL1      0x20
#define REG_TEMP_OUT   0x2B
#define WHO_AM_I_VAL   0xBD
#define CTRL1_ACTIVE   0x90   /* PD=1, ODR=1Hz */
#define AUTO_INC       0x80

struct lps25h {
	struct i2c_client *client;
	struct miscdevice misc;
};

static int lps25h_read_temp_mdeg(struct i2c_client *client, int *mdeg)
{
	int val = i2c_smbus_read_word_data(client, REG_TEMP_OUT | AUTO_INC);

	if (val < 0)
		return val;
	/* word_data : octet bas en premier -> val = L | H << 8 */
	*mdeg = 42500 + ((s16)val * 1000) / 480;
	return 0;
}

static ssize_t lps25h_read(struct file *file, char __user *buf,
			   size_t len, loff_t *off)
{
	struct lps25h *priv = container_of(file->private_data,
					   struct lps25h, misc);
	char out[16];
	int mdeg, n, ret;

	if (*off)
		return 0;	/* une seule mesure par open/read */

	ret = lps25h_read_temp_mdeg(priv->client, &mdeg);
	if (ret)
		return ret;

	n = scnprintf(out, sizeof(out), "%d\n", mdeg);
	return simple_read_from_buffer(buf, len, off, out, n);
}

static const struct file_operations lps25h_fops = {
	.owner = THIS_MODULE,
	.read  = lps25h_read,
};

static int lps25h_probe(struct i2c_client *client)
{
	struct lps25h *priv;
	int id, ret;

	id = i2c_smbus_read_byte_data(client, REG_WHO_AM_I);
	if (id < 0)
		return id;
	if (id != WHO_AM_I_VAL) {
		dev_err(&client->dev, "bad WHO_AM_I: 0x%02x\n", id);
		return -ENODEV;
	}

	ret = i2c_smbus_write_byte_data(client, REG_CTRL1, CTRL1_ACTIVE);
	if (ret)
		return ret;

	priv = devm_kzalloc(&client->dev, sizeof(*priv), GFP_KERNEL);
	if (!priv)
		return -ENOMEM;

	priv->client = client;
	priv->misc.minor = MISC_DYNAMIC_MINOR;
	priv->misc.name  = "lps25h";
	priv->misc.fops  = &lps25h_fops;

	ret = misc_register(&priv->misc);
	if (ret)
		return ret;

	i2c_set_clientdata(client, priv);
	dev_info(&client->dev, "LPS25H ready: /dev/lps25h\n");
	return 0;
}

static void lps25h_remove(struct i2c_client *client)
{
	struct lps25h *priv = i2c_get_clientdata(client);

	misc_deregister(&priv->misc);
	i2c_smbus_write_byte_data(client, REG_CTRL1, 0x00); /* power down */
}

static const struct of_device_id lps25h_of_match[] = {
	{ .compatible = "training,lps25h" },
	{ }
};
MODULE_DEVICE_TABLE(of, lps25h_of_match);

static struct i2c_driver lps25h_driver = {
	.driver = {
		.name = "lps25h_training",
		.of_match_table = lps25h_of_match,
	},
	.probe  = lps25h_probe,
	.remove = lps25h_remove,
};
module_i2c_driver(lps25h_driver);

MODULE_LICENSE("GPL");
MODULE_AUTHOR("Votre nom");
MODULE_DESCRIPTION("LPS25H temperature driver");
