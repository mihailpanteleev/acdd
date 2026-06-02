#define pr_fmt(fmt) KBUILD_MODNAME ": acd: " fmt
#define DEBUG

#include <linux/fs.h>
#include <linux/uaccess.h>
#include <linux/slab.h>
#include <linux/mutex.h>

#include "func.h"

size_t g_buf_size = 1024;


struct file_ctx {
	ssize_t chars_tx;
	ssize_t chars_rx;
	void * in;
	void * out;
	size_t out_size;
	struct mutex mutex;
};

int acdd_open(struct inode * inode, struct file * fp) {
	//pr_debug("open( inode: %p fp: %p )\n", inode, fp);

	struct file_ctx * fctx = (struct file_ctx *)kmalloc(sizeof(struct file_ctx), GFP_KERNEL);
	if (fctx == NULL) {
		pr_warn("kmalloc(%lu) failed\n", sizeof(struct file_ctx));
		return -ENOMEM;
	}
	
	memset(fctx , 0, sizeof(struct file_ctx));

	fctx->in = kmalloc(g_buf_size, GFP_KERNEL);
	if (fctx->in == NULL) {
		pr_warn("kmalloc(%lu) failed\n", g_buf_size);
		kfree(fctx);
		return -ENOMEM;
	}

	mutex_init(&fctx->mutex);

	fp->private_data = fctx;
	return 0;
}


int acdd_release(struct inode * inode, struct file * fp) {
	//pr_debug("release( inode: %p fp: %p )\n", inode, fp);

	if (fp->private_data != NULL) {
		kfree(((struct file_ctx *)fp->private_data)->in);
		kfree(((struct file_ctx *)fp->private_data)->out);
		kfree(fp->private_data);
	}
	return 0;
}


ssize_t acdd_read(struct file * fp, char __user * buffer, size_t length, loff_t *offset) {
	pr_debug("read( fp: %p buffer: %p length: %zu offset: %lld )\n", fp, buffer, length, *offset);
	if (fp->private_data == NULL)
		return -EFAULT;
	
	struct file_ctx * fctx = (struct file_ctx *)fp->private_data;
// todo debug read when buffer smaller than data
	if (fctx->out) {
		mutex_lock(&fctx->mutex);

		size_t bytes_to_read = fctx->out_size - fctx->chars_tx;
		
		if (bytes_to_read == 0) {
			kfree(fctx->out);
			fctx->out = NULL;
			fctx->out_size = 0;
			
			mutex_unlock(&fctx->mutex);
			return 0;
		}
		
		unsigned long n = (bytes_to_read <= length) ? bytes_to_read : length;
		if (copy_to_user(buffer, fctx->in + fctx->chars_tx, n) != 0) {
			pr_warn("copy_to_user() failed\n");
			mutex_unlock(&fctx->mutex);
			return -EFAULT;
		}
		fctx->chars_tx += n;
		if (fctx->chars_tx >= fctx->out_size) {
			kfree(fctx->out);
			fctx->out = NULL;
			fctx->out_size = 0;
		}
		
		mutex_unlock(&fctx->mutex);
		return n;
	}
	else {
		if (fctx->chars_rx == 0)	// no data written - no data to read
			return 0;
		
		mutex_lock(&fctx->mutex);

		int res = convert(fctx->in, fctx->chars_rx, &fctx->out, &fctx->out_size);
		if (res != 0) {
			mutex_unlock(&fctx->mutex);
			return res;
		}
		
		fctx->chars_rx = 0;		// reset fctx->in
		fctx->chars_tx = 0;
		
		unsigned long n = (fctx->out_size <= length) ? fctx->out_size : length;
		
		if (copy_to_user(buffer, fctx->out + fctx->chars_tx, n) != 0) {
			pr_warn("copy_to_user() failed\n");
			mutex_unlock(&fctx->mutex);
			return -EFAULT;
		}
		fctx->chars_tx += n;
		if (fctx->chars_tx >= fctx->out_size) {
			kfree(fctx->out);
			fctx->out = NULL;
			fctx->out_size = 0;
		}

		mutex_unlock(&fctx->mutex);
		return n;
	}
}

ssize_t acdd_write(struct file * fp, const char __user * buffer, size_t length, loff_t *offset) {
	pr_debug("write( fp: %p buffer: %p length: %zu offset: %lld )\n", fp, buffer, length, *offset);
	if (fp->private_data == NULL)
		return -EFAULT;

	struct file_ctx * fctx = (struct file_ctx *)fp->private_data;
	
	//~ pr_debug("chars_rx=%zd\n", fctx->chars_rx);
	
	mutex_lock(&fctx->mutex);
	
	size_t buf_free = g_buf_size - fctx->chars_rx;
	ssize_t n = (length < buf_free) ? length : buf_free;

	//~ pr_debug("buf_free=%zu n=%ld\n", buf_free, n);
	
	if (copy_from_user(fctx->in + fctx->chars_rx, buffer, n) != 0) {
		pr_warn("copy_from_user() failed\n");
		return -EFAULT;
	}
	fctx->chars_rx += n;

	//~ pr_debug("chars_rx=%zd\n", fctx->chars_rx);

	mutex_unlock(&fctx->mutex);

	//*offset += n;
	return n;
}


long acdd_ioctl(struct file * fp, unsigned int ioc, unsigned long arg) {
	pr_debug("ioctl( fp: %p ioc %u arg %lu)\n", fp, ioc, arg);
	if (fp->private_data == NULL)
		return -EFAULT;
	
	return 0;
}

