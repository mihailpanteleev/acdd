#define pr_fmt(fmt) KBUILD_MODNAME ": main: " fmt

#include <linux/module.h>
#include <linux/init.h>
#include <linux/fs.h>
#include <linux/cdev.h>
#include <linux/device/class.h>
#include <linux/device.h>


MODULE_LICENSE("GPL");
MODULE_AUTHOR("M.Panteleev");
MODULE_DESCRIPTION("OTUS course Linux kernel development: final work - character device driver");
MODULE_VERSION("0.0.1");


struct acdd_ctx {
	dev_t dev;
	int first_minor;
	int dev_count;
	struct cdev cdev;
	struct class * class;

};

static struct acdd_ctx ctx = {};


static ssize_t acdd_read(struct file * fp, char __user * buffer, size_t length, loff_t *offset) {
	return 0;
}


static int __init acdd_init(void) 
{
	pr_info("%s\n", __FUNCTION__);
	int res;
	
	ctx.first_minor = 0;
	ctx.dev_count = 1;
	
	res = alloc_chrdev_region(&ctx.dev, ctx.first_minor, ctx.dev_count, "acdd");
	if (res < 0) {
		pr_warn("alloc_chrdev_region() failed\n");
		goto failed_alloc_chrdev_region;
	}
	
	pr_info("major: %d", MAJOR(ctx.dev));
	
	const struct file_operations fops = {
		.owner = THIS_MODULE,
		.open = NULL,
		.read = acdd_read,
		.write = NULL,
		.unlocked_ioctl = NULL,
		.release = NULL
	};
	
	cdev_init(&ctx.cdev, &fops);
	ctx.cdev.owner = THIS_MODULE;
	res = cdev_add(&ctx.cdev, ctx.dev, 1);
	if (res < 0) {
		pr_warn("cdev_add() failed\n");
		goto failed_cdev;
	}
	
	ctx.class = class_create(THIS_MODULE, "ACD");
	if (IS_ERR(ctx.class)) {
		pr_warn("class_create() failed\n");
		res = PTR_ERR(ctx.class);
		goto failed_class_create;
	}
	
	struct device * device;
	device = device_create(ctx.class, NULL, ctx.dev, NULL, "ACDevice");
	if (IS_ERR(device)) {
		pr_warn("device_create() failed\n");
		res = PTR_ERR(device);
		goto failed_device_create;
	}
	
	pr_info("ACDevice created\n");
	
	return 0;

failed_device_create:
	class_destroy(ctx.class);
failed_class_create:
	cdev_del(&ctx.cdev);
failed_cdev:
	unregister_chrdev_region(ctx.dev, ctx.dev_count);
failed_alloc_chrdev_region:
	return res;
} 
module_init(acdd_init);


static void __exit acdd_exit(void) 
{
	pr_info("%s\n", __FUNCTION__);
	device_destroy(ctx.class, ctx.dev);
	class_destroy(ctx.class);
	cdev_del(&ctx.cdev);
	unregister_chrdev_region(ctx.dev, ctx.dev_count);
}
module_exit(acdd_exit);
