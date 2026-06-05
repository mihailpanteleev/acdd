#define pr_fmt(fmt) KBUILD_MODNAME ": main: " fmt
#define DEBUG
#define DEVICE_NAME "acdd"

#include <linux/module.h>
#include <linux/init.h>
#include <linux/fs.h>
#include <linux/cdev.h>
#include <linux/device/class.h>
#include <linux/device.h>

#include "acd.h"
#include "ioctl.h"


MODULE_LICENSE("GPL");
MODULE_AUTHOR("M.Panteleev");
MODULE_DESCRIPTION("OTUS course Linux kernel development: final work - character device driver");
MODULE_VERSION("0.0.1");


struct acdd_ctx {
	dev_t dev;
	struct cdev cdev;
	struct class * class;
	struct device * device;
	const struct file_operations fops;
};

static struct acdd_ctx ctx = {
	.fops = {
		.owner = THIS_MODULE,
		.open = acdd_open,
		.release = acdd_release,
		.read = acdd_read,
		.write = acdd_write,
		.unlocked_ioctl = acdd_ioctl
	}
};

module_param(buf_size, ulong, S_IRUGO);

static int __init acdd_init(void) 
{
	pr_debug("%s\n", __FUNCTION__);
	
	if (buf_size < 256) {
		pr_warn("ERROR buf_size < 256\n");
		return -EINVAL;
	}
	if (buf_size > 65535) {
		pr_warn("ERROR buf_size > 65535\n");
		return -EINVAL;
	}

	int res;
	
	res = alloc_chrdev_region(&ctx.dev, 0, 1, DEVICE_NAME);
	if (res < 0) {
		pr_warn("alloc_chrdev_region() failed\n");
		goto failed_alloc_chrdev_region;
	}
	
	pr_debug("major: %d", MAJOR(ctx.dev));

	cdev_init(&ctx.cdev, &ctx.fops);
	ctx.cdev.owner = THIS_MODULE;
	res = cdev_add(&ctx.cdev, ctx.dev, 1);
	if (res < 0) {
		pr_warn("cdev_add() failed\n");
		goto failed_cdev;
	}
	
	ctx.class = class_create(THIS_MODULE, DEVICE_NAME);
	if (IS_ERR(ctx.class)) {
		pr_warn("class_create() failed\n");
		res = PTR_ERR(ctx.class);
		goto failed_class_create;
	}
	
	ctx.device = device_create(ctx.class, NULL, ctx.dev, NULL, DEVICE_NAME);
	if (IS_ERR(ctx.device)) {
		pr_warn("device_create() failed\n");
		res = PTR_ERR(ctx.device);
		goto failed_device_create;
	}
	
	//~ pr_debug("%s created\n", DEVICE_NAME);
	pr_debug("ACDD_SET_FUNC=%lu\n", ACDD_SET_FUNC);
	
	return 0;

failed_device_create:
	class_destroy(ctx.class);
failed_class_create:
	cdev_del(&ctx.cdev);
failed_cdev:
	unregister_chrdev_region(ctx.dev, 1);
failed_alloc_chrdev_region:
	return res;
} 
module_init(acdd_init);


static void __exit acdd_exit(void) 
{
	pr_debug("%s\n", __FUNCTION__);
	device_destroy(ctx.class, ctx.dev);
	class_destroy(ctx.class);
	cdev_del(&ctx.cdev);
	unregister_chrdev_region(ctx.dev, 1);
}
module_exit(acdd_exit);
