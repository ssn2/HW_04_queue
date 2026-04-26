/*
 * params.c — module_param_cb для управления FIFO из sysfs
 */

#define pr_fmt(fmt) KBUILD_MODNAME ": " fmt

#include <linux/kernel.h>
#include <linux/module.h>
#include <linux/moduleparam.h>
#include <linux/stat.h>
#include <linux/string.h>

#include "fifo_ops.h"

static int param_set_enqueue(const char *val, const struct kernel_param *kp)
{
	int v;
	int ret;

	(void)kp;

	if (kstrtoint(val, 10, &v) != 0)
		return -EINVAL;

	ret = fifo_enqueue(v);
	switch (ret) {
	case FIFO_OK:
		return 0;
	case FIFO_FULL:
		return -ENOSPC;
	case FIFO_INVALID:
		return -EINVAL;
	default:
		return -EIO;
	}
}

static const struct kernel_param_ops param_ops_enqueue = {
	.set = param_set_enqueue,
};

module_param_cb(enqueue, &param_ops_enqueue, NULL, 0200);
MODULE_PARM_DESC(enqueue, "Append integer to FIFO (write-only)");

static int param_get_dequeue(char *buf, const struct kernel_param *kp)
{
	int value;

	(void)kp;

	value = fifo_dequeue();
	if (value < 0)
		return scnprintf(buf, PAGE_SIZE, "error: %d\n", value);
	return scnprintf(buf, PAGE_SIZE, "%d\n", value);
}

static const struct kernel_param_ops param_ops_dequeue = {
	.get = param_get_dequeue,
};

module_param_cb(dequeue, &param_ops_dequeue, NULL, 0444);
MODULE_PARM_DESC(dequeue, "Pop integer from FIFO (read-only)");

static int param_get_peek(char *buf, const struct kernel_param *kp)
{
	int value;

	(void)kp;

	value = fifo_peek();
	if (value < 0)
		return scnprintf(buf, PAGE_SIZE, "error: %d\n", value);
	return scnprintf(buf, PAGE_SIZE, "%d\n", value);
}

static const struct kernel_param_ops param_ops_peek = {
	.get = param_get_peek,
};

module_param_cb(peek, &param_ops_peek, NULL, 0444);
MODULE_PARM_DESC(peek, "Read head without removing (read-only)");

static int param_get_size(char *buf, const struct kernel_param *kp)
{
	(void)kp;
	return scnprintf(buf, PAGE_SIZE, "%d\n", fifo_size());
}

static const struct kernel_param_ops param_ops_size = {
	.get = param_get_size,
};

module_param_cb(size, &param_ops_size, NULL, 0444);
MODULE_PARM_DESC(size, "Current element count (read-only)");

static int param_get_available(char *buf, const struct kernel_param *kp)
{
	(void)kp;
	return scnprintf(buf, PAGE_SIZE, "%d\n", fifo_available());
}

static const struct kernel_param_ops param_ops_available = {
	.get = param_get_available,
};

module_param_cb(available, &param_ops_available, NULL, 0444);
MODULE_PARM_DESC(available, "Free slots (read-only)");

static int param_get_is_empty(char *buf, const struct kernel_param *kp)
{
	(void)kp;
	return scnprintf(buf, PAGE_SIZE, "%d\n", fifo_is_empty());
}

static const struct kernel_param_ops param_ops_is_empty = {
	.get = param_get_is_empty,
};

module_param_cb(is_empty, &param_ops_is_empty, NULL, 0444);
MODULE_PARM_DESC(is_empty, "1 if empty else 0 (read-only)");

static int param_get_is_full(char *buf, const struct kernel_param *kp)
{
	(void)kp;
	return scnprintf(buf, PAGE_SIZE, "%d\n", fifo_is_full());
}

static const struct kernel_param_ops param_ops_is_full = {
	.get = param_get_is_full,
};

module_param_cb(is_full, &param_ops_is_full, NULL, 0444);
MODULE_PARM_DESC(is_full, "1 if full else 0 (read-only)");

static int param_set_clear(const char *val, const struct kernel_param *kp)
{
	(void)val;
	(void)kp;
	fifo_clear();
	return 0;
}

static const struct kernel_param_ops param_ops_clear = {
	.set = param_set_clear,
};

module_param_cb(clear, &param_ops_clear, NULL, 0200);
MODULE_PARM_DESC(clear, "Clear FIFO; any written value triggers reset (write-only)");
