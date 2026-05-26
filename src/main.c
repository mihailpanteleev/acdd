#define pr_fmt(fmt) KBUILD_MODNAME ": main: " fmt
#define DEBUG

#include <linux/module.h>
#include <linux/init.h>
#include <linux/fs.h>
#include <linux/cdev.h>
#include <linux/device/class.h>
#include <linux/device.h>
#include <linux/uaccess.h>


MODULE_LICENSE("GPL");
MODULE_AUTHOR("M.Panteleev");
MODULE_DESCRIPTION("OTUS course Linux kernel development: final work - character device driver");
MODULE_VERSION("0.0.1");


static char msg[] = "test\n";
#define DEVICE_NAME "acdd"
#define BUF_SIZE	4096

struct acdd_ctx {
	dev_t dev;
	struct cdev cdev;
	struct class * class;
	struct device * device;
	const struct file_operations fops;
	ssize_t chars_tx;
	ssize_t chars_rx;
	char buf[BUF_SIZE];
};


static int acdd_open(struct inode * inode, struct file * file);
static int acdd_release(struct inode * inode, struct file * file);
static ssize_t acdd_read(struct file * fp, char __user * buffer, size_t length, loff_t *offset);
static ssize_t acdd_write(struct file * fp, const char __user * buffer, size_t length, loff_t *offset);

static struct acdd_ctx ctx = {
	.fops = {
		.owner = THIS_MODULE,
		.open = acdd_open,
		.read = acdd_read,
		.write = acdd_write,
		//.unlocked_ioctl = NULL,
		.release = acdd_release
	}
};


static int acdd_open(struct inode * inode, struct file * file) {
	pr_debug("open( inode: %p file: %p )\n", inode, file);
	ctx.chars_tx = 0;
	ctx.chars_rx = 0;
	memset(ctx.buf, 0, BUF_SIZE);
	return 0;
}


static int acdd_release(struct inode * inode, struct file * file) {
	pr_debug("release( inode: %p file: %p )\n", inode, file);
	return 0;
}


static ssize_t acdd_read(struct file * fp, char __user * buffer, size_t length, loff_t *offset) {
	pr_debug("read( fp: %p buffer: %p length: %zu offset: %lld )\n", fp, buffer, length, *offset);
	
	if (ctx.chars_tx != 0)
		return 0;
	size_t n = (length < sizeof(msg)) ? length : sizeof(msg);
	
	if (copy_to_user(buffer, msg, n) != 0) {
		pr_warn("copy_to_user() failed\n");
		return -EFAULT;
	}
	ctx.chars_tx = n;
	*offset += n;
	return n;
}


static ssize_t acdd_write(struct file * fp, const char __user * buffer, size_t length, loff_t *offset) {
	pr_debug("write( fp: %p buffer: %p length: %zu offset: %lld )\n", fp, buffer, length, *offset);
	
	size_t n = (length < sizeof(ctx.buf)) ? length : sizeof(ctx.buf);
	
	if (copy_from_user(ctx.buf, buffer, n) != 0) {
		pr_warn("copy_from_user() failed\n");
		return -EFAULT;
	}
	ctx.chars_rx = n;
	*offset += n;
	return n;
}


static int __init acdd_init(void) 
{
	pr_debug("%s\n", __FUNCTION__);
	pr_debug("PID: %d\n", current->pid);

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
	
	pr_debug("%s created\n", DEVICE_NAME);
	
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
	pr_debug("PID: %d\n", current->pid);
	device_destroy(ctx.class, ctx.dev);
	class_destroy(ctx.class);
	cdev_del(&ctx.cdev);
	unregister_chrdev_region(ctx.dev, 1);
}
module_exit(acdd_exit);
