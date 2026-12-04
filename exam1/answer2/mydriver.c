#include <linux/module.h>
#include <linux/init.h>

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

MODULE_LICENSE("GPL");
MODULE_AUTHOR("Mohamed Raid ABADOU");
MODULE_DESCRIPTION("Exam1 answer2: hello world driver");
