#define pr_fmt(fmt) KBUILD_MODNAME ": main: " fmt

#include <linux/module.h>
#include <linux/init.h>


MODULE_LICENSE("GPL");
MODULE_AUTHOR("M.Panteleev");
MODULE_DESCRIPTION("OTUS course Linux kernel development: final work - character device driver");
MODULE_VERSION("0.0.1");


static int __init cdd_init(void) 
{
	pr_info("%s\n", __FUNCTION__);
	return 0;
} 
module_init(cdd_init);


static void __exit cdd_exit(void) 
{
	pr_info("%s\n", __FUNCTION__);
}
module_exit(cdd_exit);
