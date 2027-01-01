// SPDX-License-Identifier: GPL-2.0
/*
 * A character driver: /dev/mychar remembers the last text written to it.
 * The "hardware" here is just a buffer in kernel memory.
 */
#include <linux/fs.h>         /* struct file_operations */
#include <linux/miscdevice.h> /* the simplest way to get a file in /dev */
#include <linux/module.h>
#include <linux/mutex.h>
#include <linux/sched.h>      /* current */
#include <linux/uaccess.h>    /* copy_from_user */

#define BUF_SIZE 1024

static char buf[BUF_SIZE];
static size_t head = 0;      /* Write index */
static size_t tail = 0;      /* Read index */
static size_t data_len = 0;  /* Current bytes in buffer */
static DEFINE_MUTEX(buf_lock); /* two programs may call us at once */

/* Runs when a program calls read() on /dev/mychar. */
/* Use ring buffer */
static ssize_t mychar_read(struct file *file, char __user *to, size_t count, loff_t *pos)
{
	size_t chunk1, chunk2;

	if (mutex_lock_interruptible(&buf_lock))
		return -ERESTARTSYS;

	/* Ring buffer is empty */
	if (data_len == 0) {
		mutex_unlock(&buf_lock);
		return 0; /* Or -EAGAIN if O_NONBLOCK, or wait_event_interruptible */
	}

	/* Don't read more than what is available */
	if (count > data_len)
		count = data_len;

	/* Calculate contiguous bytes until the end of the buffer */
	chunk1 = min(count, BUF_SIZE - tail);
	if (copy_to_user(to, buf + tail, chunk1)) {
		mutex_unlock(&buf_lock);
		return -EFAULT;
	}

	/* If the read wraps around to index 0, copy the remaining bytes */
	chunk2 = count - chunk1;
	if (chunk2 > 0) {
		if (copy_to_user(to + chunk1, buf, chunk2)) {
			mutex_unlock(&buf_lock);
			return -EFAULT;
		}
	}

	tail = (tail + count) & (BUF_SIZE - 1);
	data_len -= count;

	mutex_unlock(&buf_lock);

	pr_info("mychar: read by %s, %zu bytes\n", current->comm, count);
	return count;
}

/* Runs when a program calls write() on /dev/mychar. */
/* Use ring buffer */
static ssize_t mychar_write(struct file *file, const char __user *from, size_t count, loff_t *pos)
{
	size_t free_space, chunk1, chunk2;

	if (mutex_lock_interruptible(&buf_lock))
		return -ERESTARTSYS;

	free_space = BUF_SIZE - data_len;
	if (free_space == 0) {
		mutex_unlock(&buf_lock);
		return -ENOSPC; /* Buffer full */
	}

	/* Don't write more than available free space */
	if (count > free_space)
		count = free_space;

	/* Calculate contiguous free space until the end of the buffer */
	chunk1 = min(count, BUF_SIZE - head);
	if (copy_from_user(buf + head, from, chunk1)) {
		mutex_unlock(&buf_lock);
		return -EFAULT;
	}

	/* If the write wraps around to index 0, copy the remaining bytes */
	chunk2 = count - chunk1;
	if (chunk2 > 0) {
		if (copy_from_user(buf, from + chunk1, chunk2)) {
			mutex_unlock(&buf_lock);
			return -EFAULT;
		}
	}

	head = (head + count) & (BUF_SIZE - 1);
	data_len += count;

	mutex_unlock(&buf_lock);

	pr_info("mychar: written by %s, %zu bytes\n", current->comm, count);
	return count;
}

/* The table: which of our functions the kernel calls for which system call. */
static const struct file_operations mychar_fops = {
	.owner = THIS_MODULE, /* no rmmod while the file is open */
	.read = mychar_read,
	.write = mychar_write,
};

static struct miscdevice mychar_dev = {
	.minor = MISC_DYNAMIC_MINOR, /* let the kernel pick a number */
	.name = "mychar",            /* -> /dev/mychar */
	.fops = &mychar_fops,
	.mode = 0666,
};

static int __init mychar_init(void)
{
	int ret = misc_register(&mychar_dev);

	if (ret)
		return ret;
	pr_info("mychar: /dev/mychar ready, minor %d\n", mychar_dev.minor);
	return 0;
}

static void __exit mychar_exit(void)
{
	misc_deregister(&mychar_dev);
	pr_info("mychar: removed\n");
}

module_init(mychar_init);
module_exit(mychar_exit);

MODULE_LICENSE("GPL");
MODULE_DESCRIPTION("First character driver");
