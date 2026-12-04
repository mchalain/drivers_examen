#include <linux/init.h>
#include <linux/module.h>
#include <linux/kernel.h>

MODULE_LICENSE("GPL");
MODULE_AUTHOR("Yacine AMARA");
MODULE_DESCRIPTION("Hello world driver");

static int __init mydriver_init(void)
{
	pr_info("mydriver: Hello world\n");
	return 0;
}

static void __exit mydriver_exit(void)
{
	pr_info("mydriver: Goodbye\n");
}

module_init(mydriver_init);
module_exit(mydriver_exit);
