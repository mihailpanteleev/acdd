#pragma once

#include <linux/fs.h>

extern int acdd_open(struct inode * inode, struct file * file);
extern int acdd_release(struct inode * inode, struct file * file);
extern ssize_t acdd_read(struct file * fp, char __user * buffer, size_t length, loff_t *offset);
extern ssize_t acdd_write(struct file * fp, const char __user * buffer, size_t length, loff_t *offset);
extern long acdd_ioctl(struct file * fp, unsigned int ioc, unsigned long arg);

extern size_t g_buf_size;
