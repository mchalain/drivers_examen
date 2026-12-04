#include <linux/module.h>
#include <linux/init.h>
#include <linux/kernel.h>

static int __init mydriver_init(void)
{
	pr_info("Hello world\n");
	return 0;
}

static void __exit mydriver_exit(void)
{
	pr_info("Goodbye world\n");
}

module_init(mydriver_init);
module_exit(mydriver_exit);

MODULE_LICENSE("GPL");
MODULE_AUTHOR("Alan Depierre");
MODULE_DESCRIPTION("Hello world driver");
