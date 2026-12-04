/*
 * mydriver : simple module printing "Hello world" when loaded
 */
#include <linux/kernel.h>	/* pr_info() */
#include <linux/module.h>	/* modules */

MODULE_DESCRIPTION("mydriver");
MODULE_AUTHOR("Amr Bensalah");
MODULE_LICENSE("GPL");

static int __init my_init(void)
{
	pr_info("Hello world\n");
	return 0;
}

static void __exit my_exit(void)
{
	pr_info("Goodbye world\n");
}

module_init(my_init);
module_exit(my_exit);
