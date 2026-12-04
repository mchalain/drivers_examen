#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/init.h>

MODULE_LICENSE("GPL");
MODULE_AUTHOR("Votre nom");
MODULE_DESCRIPTION("Mon premier pilote : Hello world");
MODULE_VERSION("0.1");

static int __init mydriver_init(void)
{
    printk(KERN_INFO "mydriver: Hello world\n");
    return 0;
}

static void __exit mydriver_exit(void)
{
    printk(KERN_INFO "mydriver: Goodbye world\n");
}

module_init(mydriver_init);
module_exit(mydriver_exit);
