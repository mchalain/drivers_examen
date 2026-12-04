#include <linux/module.h>
#include <linux/i2c.h>
#include <linux/of.h>
#include <linux/fs.h>
#include <linux/miscdevice.h>
#include <linux/mutex.h>
#include <linux/delay.h>

#define LPS25H_WHO_AM_I   0x0F
#define LPS25H_ID         0xBD
#define LPS25H_CTRL_REG1  0x20
#define LPS25H_STATUS_REG 0x27
#define LPS25H_TEMP_OUT_L 0x2B
#define LPS25H_TEMP_OUT_H 0x2C

#define CTRL1_PD          BIT(7)        /* 1 = capteur actif */
#define CTRL1_ODR_1HZ     (0x1 << 4)    /* une mesure par seconde */
#define CTRL1_BDU         BIT(2)        /* pas de mise a jour entre L et H */
#define STATUS_T_DA       BIT(0)        /* nouvelle temperature disponible */

struct lps25h {
	struct i2c_client *client;
	struct miscdevice misc;
	struct mutex lock;
};

/* Temperature en millidegrés Celsius : T = 42.5 + raw / 480 */
static int lps25h_read_temp_mc(struct lps25h *lps, int *mc)
{
	int lo, hi;
	s16 raw;

	mutex_lock(&lps->lock);
	lo = i2c_smbus_read_byte_data(lps->client, LPS25H_TEMP_OUT_L);
	hi = (lo < 0) ? lo :
	     i2c_smbus_read_byte_data(lps->client, LPS25H_TEMP_OUT_H);
	mutex_unlock(&lps->lock);

	if (lo < 0)
		return lo;
	if (hi < 0)
		return hi;

	raw = (s16)((hi << 8) | lo);
	*mc = 42500 + (raw * 1000) / 480;
	return 0;
}

static ssize_t lps25h_read(struct file *f, char __user *buf,
			   size_t count, loff_t *ppos)
{
	struct lps25h *lps = container_of(f->private_data, struct lps25h, misc);
	char out[24];
	int mc, len, ret;

	ret = lps25h_read_temp_mc(lps, &mc);
	if (ret)
		return ret;

	len = scnprintf(out, sizeof(out), "%d\n", mc);
	return simple_read_from_buffer(buf, count, ppos, out, len);
}

static const struct file_operations lps25h_fops = {
	.owner = THIS_MODULE,
	.read  = lps25h_read,
};

static int lps25h_probe(struct i2c_client *client)
{
	struct lps25h *lps;
	int ret, i;

	ret = i2c_smbus_read_byte_data(client, LPS25H_WHO_AM_I);
	if (ret < 0)
		return ret;
	if (ret != LPS25H_ID) {
		dev_err(&client->dev, "bad WHO_AM_I: 0x%02x\n", ret);
		return -ENODEV;
	}

	lps = devm_kzalloc(&client->dev, sizeof(*lps), GFP_KERNEL);
	if (!lps)
		return -ENOMEM;
	lps->client = client;
	mutex_init(&lps->lock);

	ret = i2c_smbus_write_byte_data(client, LPS25H_CTRL_REG1,
					CTRL1_PD | CTRL1_ODR_1HZ | CTRL1_BDU);
	if (ret < 0)
		return ret;

	/* attendre la premiere mesure (max 2 s) */
	for (i = 0; i < 20; i++) {
		msleep(100);
		ret = i2c_smbus_read_byte_data(client, LPS25H_STATUS_REG);
		if (ret >= 0 && (ret & STATUS_T_DA))
			break;
	}

	lps->misc.minor = MISC_DYNAMIC_MINOR;
	lps->misc.name  = "lps25h";
	lps->misc.fops  = &lps25h_fops;
	lps->misc.mode  = 0444;

	ret = misc_register(&lps->misc);
	if (ret)
		return ret;

	i2c_set_clientdata(client, lps);
	dev_info(&client->dev, "LPS25H ready, /dev/lps25h created\n");
	return 0;
}

static void lps25h_remove(struct i2c_client *client)
{
	struct lps25h *lps = i2c_get_clientdata(client);

	misc_deregister(&lps->misc);
	i2c_smbus_write_byte_data(client, LPS25H_CTRL_REG1, 0); /* power down */
	dev_info(&client->dev, "LPS25H removed\n");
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
		.name = "lps25h",
		.of_match_table = lps25h_of_match,
	},
	.probe    = lps25h_probe,
	.remove   = lps25h_remove,
	.id_table = lps25h_id,
};
module_i2c_driver(lps25h_driver);

MODULE_DESCRIPTION("LPS25H temperature driver");
MODULE_LICENSE("GPL");
