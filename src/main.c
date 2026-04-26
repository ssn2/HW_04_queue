/*
 * Загрузка модуля kernel_fifo: инициализация kfifo и параметров sysfs.
 */

#define pr_fmt(fmt) KBUILD_MODNAME ": " fmt

#include <linux/kernel.h>
#include <linux/module.h>

#include "fifo_ops.h"

static int fifo_capacity = 100;
module_param(fifo_capacity, int, 0444);
MODULE_PARM_DESC(fifo_capacity, "FIFO size in elements (default 100)");

static int __init kernel_fifo_init(void)
{
	int r;

	r = fifo_init(fifo_capacity);
	if (r == FIFO_NOMEM)
		return -ENOMEM;
	if (r != FIFO_OK)
		return -EINVAL;

	pr_info("loaded (capacity %d)\n", fifo_capacity);
	return 0;
}

static void __exit kernel_fifo_exit(void)
{
	fifo_cleanup();
	pr_info("unloaded\n");
}

module_init(kernel_fifo_init);
module_exit(kernel_fifo_exit);

MODULE_LICENSE("GPL");
MODULE_AUTHOR("Smolovoy Sergey");
MODULE_DESCRIPTION("FIFO queue via kfifo and module_param_cb");
