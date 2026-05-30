#define pr_fmt(fmt) KBUILD_MODNAME ": main: " fmt
#define DEBUG

#include <linux/module.h>
#include <linux/init.h>
#include <linux/fs.h>
#include <linux/cdev.h>
#include <linux/device/class.h>
#include <linux/device.h>
#include <linux/uaccess.h>
#include <linux/slab.h>
#include <linux/mutex.h>


MODULE_LICENSE("GPL");
MODULE_AUTHOR("M.Panteleev");
MODULE_DESCRIPTION("OTUS course Linux kernel development: final work - character device driver");
MODULE_VERSION("0.0.1");


#define DEVICE_NAME "acdd"
#define BUF_SIZE	1024

struct acdd_ctx {
	dev_t dev;
	struct cdev cdev;
	struct class * class;
	struct device * device;
	const struct file_operations fops;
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


struct file_ctx {
	ssize_t chars_tx;
	ssize_t chars_rx;
	char buffer[BUF_SIZE];
	struct mutex mutex;
};

static int acdd_open(struct inode * inode, struct file * file) {
	//pr_debug("open( inode: %p file: %p )\n", inode, file);

	struct file_ctx * fctx = (struct file_ctx *)kmalloc(sizeof(struct file_ctx), GFP_KERNEL);
	if (fctx == NULL) {
		pr_warn("kmalloc(%lu) failed\n", sizeof(struct file_ctx));
		return -ENOMEM;
	}
	memset(fctx , 0, sizeof(struct file_ctx));
	mutex_init(&fctx->mutex);

	file->private_data = fctx;
	return 0;
}


static int acdd_release(struct inode * inode, struct file * file) {
	//pr_debug("release( inode: %p file: %p )\n", inode, file);
	
	kfree(file->private_data);
	return 0;
}


static ssize_t acdd_read(struct file * fp, char __user * buffer, size_t length, loff_t *offset) {
	pr_debug("read( fp: %p buffer: %p length: %zu offset: %lld )\n", fp, buffer, length, *offset);
	
	struct file_ctx * fctx = (struct file_ctx *)fp->private_data;
	
	if (fctx->chars_rx == 0)	// no data written - no data to read
		return 0;
	
	ssize_t have_to_read = fctx->chars_rx - fctx->chars_tx;
	if (have_to_read <= 0) {
		fctx->chars_rx = 0;
		fctx->chars_tx = 0;
		return 0;
	}
	
	mutex_lock(&fctx->mutex);

	size_t n = (length < have_to_read) ? length : have_to_read;
	
	if (copy_to_user(buffer, fctx->buffer + fctx->chars_tx, n) != 0) {
		pr_warn("copy_to_user() failed\n");
		return -EFAULT;
	}
	fctx->chars_tx += n;

	mutex_unlock(&fctx->mutex);

	//*offset += n;
	return n;
}


static ssize_t acdd_write(struct file * fp, const char __user * buffer, size_t length, loff_t *offset) {
	pr_debug("write( fp: %p buffer: %p length: %zu offset: %lld )\n", fp, buffer, length, *offset);
	
	struct file_ctx * fctx = (struct file_ctx *)fp->private_data;
	
	mutex_lock(&fctx->mutex);
	
	size_t n = ((length + fctx->chars_rx) < BUF_SIZE) ? length : BUF_SIZE;
	
	if (copy_from_user(fctx->buffer + fctx->chars_rx, buffer, n) != 0) {
		pr_warn("copy_from_user() failed\n");
		return -EFAULT;
	}
	fctx->chars_rx += n;

	mutex_unlock(&fctx->mutex);

	//*offset += n;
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
