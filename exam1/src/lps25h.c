#include <linux/module.h>
#include <linux/i2c.h>
#include <linux/hwmon.h>
#include <linux/of.h>
#include <linux/delay.h>
#include <linux/bits.h>

MODULE_DESCRIPTION("LPS25H temperature sensor (hwmon)");
MODULE_AUTHOR("Aris Trache");
MODULE_LICENSE("GPL");

#define LPS25H_WHO_AM_I   0x0F
#define LPS25H_ID         0xBD
#define LPS25H_CTRL1      0x20
#define LPS25H_CTRL1_ON   (BIT(7) | BIT(4) | BIT(2))
#define LPS25H_TEMP_OUT_L 0x2B
#define LPS25H_AUTOINC    0x80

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
    int raw;

    if (type != hwmon_temp || attr != hwmon_temp_input)
        return -EOPNOTSUPP;

    raw = i2c_smbus_read_word_data(client,
                                   LPS25H_TEMP_OUT_L | LPS25H_AUTOINC);
    if (raw < 0)
        return raw;

    *val = 42500 + ((s16)raw * 1000) / 480;
    return 0;
}

static const struct hwmon_ops lps25h_ops = {
    .is_visible = lps25h_is_visible,
    .read = lps25h_read,
};

static const struct hwmon_channel_info * const lps25h_info[] = {
    HWMON_CHANNEL_INFO(temp, HWMON_T_INPUT),
    NULL
};

static const struct hwmon_chip_info lps25h_chip = {
    .ops = &lps25h_ops,
    .info = lps25h_info,
};

static int lps25h_probe(struct i2c_client *client)
{
    struct device *hwmon;
    int id, ret;

    id = i2c_smbus_read_byte_data(client, LPS25H_WHO_AM_I);
    if (id < 0)
        return id;
    if (id != LPS25H_ID)
        return -ENODEV;

    ret = i2c_smbus_write_byte_data(client, LPS25H_CTRL1,
                                    LPS25H_CTRL1_ON);
    if (ret < 0)
        return ret;
    msleep(1100);

    hwmon = devm_hwmon_device_register_with_info(&client->dev, "lps25h",
                                                 client, &lps25h_chip, NULL);
    return PTR_ERR_OR_ZERO(hwmon);
}

static void lps25h_remove(struct i2c_client *client)
{
    i2c_smbus_write_byte_data(client, LPS25H_CTRL1, 0);
}

static const struct of_device_id lps25h_of_match[] = {
    { .compatible = "st,lps25h" },
    { }
};
MODULE_DEVICE_TABLE(of, lps25h_of_match);

static const struct i2c_device_id lps25h_id_table[] = {
    { "lps25h" },
    { }
};
MODULE_DEVICE_TABLE(i2c, lps25h_id_table);

static struct i2c_driver lps25h_driver = {
    .driver = {
        .name = "lps25h",
        .of_match_table = lps25h_of_match,
    },
    .probe = lps25h_probe,
    .remove = lps25h_remove,
    .id_table = lps25h_id_table,
};
module_i2c_driver(lps25h_driver);
