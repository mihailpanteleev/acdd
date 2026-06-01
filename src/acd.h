#pragma once

int acdd_open(struct inode * inode, struct file * file);
int acdd_release(struct inode * inode, struct file * file);
ssize_t acdd_read(struct file * fp, char __user * buffer, size_t length, loff_t *offset);
ssize_t acdd_write(struct file * fp, const char __user * buffer, size_t length, loff_t *offset);
long acdd_ioctl(struct file * fp, unsigned int ioc, unsigned long arg);
