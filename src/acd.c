#define pr_fmt(fmt) KBUILD_MODNAME ": acdd: " fmt
#define DEBUG

#include <linux/fs.h>
#include <linux/uaccess.h>
#include <linux/slab.h>
#include <linux/mutex.h>


#define BUF_SIZE	1024

enum e_func{
	FUNC_ECHO,
	FUNC_TO_HEX,
	FUNC_FROM_HEX,
	FUNC_TO_BASE64,
	FUNC_FROM_BASE64,
	FUNC_TO_MD5,
	FUNC_TO_SHA256,
	FUNC_ENCRYPT_AES,
	FUNC_DECRYPT_AES
};


struct file_ctx {
	ssize_t chars_tx;
	ssize_t chars_rx;
	char buffer[BUF_SIZE];
	struct mutex mutex;
};

int acdd_open(struct inode * inode, struct file * file) {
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


int acdd_release(struct inode * inode, struct file * file) {
	//pr_debug("release( inode: %p file: %p )\n", inode, file);
	
	kfree(file->private_data);
	return 0;
}


ssize_t acdd_read(struct file * fp, char __user * buffer, size_t length, loff_t *offset) {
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


ssize_t acdd_write(struct file * fp, const char __user * buffer, size_t length, loff_t *offset) {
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


long acdd_ioctl(struct file * fp, unsigned int ioc, unsigned long arg) {
	pr_debug("ioctl( fp: %p ioc %u arg %lu)\n", fp, ioc, arg);
	return 0;
}

