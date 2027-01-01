// SPDX-License-Identifier: GPL-2.0
/* The smallest useful kernel module: one function on load, one on unload. */
#include <linux/init.h>
#include <linux/module.h>
#include <linux/moduleparam.h>
#include <linux/sched.h> /* current */

static char *who = "kernel";
module_param(who, charp, 0444); /* insmod hello.ko who=Vitalii */
MODULE_PARM_DESC(who, "whom to greet");

static int __init hello_init(void)
{
	/* current = the process that asked for this work: here it is insmod */
	pr_info("hello: hello, %s (loaded by %s, pid %d)\n",
		who, current->comm, current->pid);
	return 0; /* non-zero means: loading failed */
}

static void __exit hello_exit(void)
{
	pr_info("hello: bye (removed by %s, pid %d)\n",
		current->comm, current->pid);
}

module_init(hello_init);
module_exit(hello_exit);

MODULE_LICENSE("GPL");
MODULE_DESCRIPTION("First kernel module");
