/*
 * params.c — module_param_cb: alloc, free, stats, bitmap_info
 */

#define pr_fmt(fmt) KBUILD_MODNAME ": " fmt

#include <linux/kernel.h>
#include <linux/module.h>
#include <linux/moduleparam.h>
#include <linux/stat.h>
#include <linux/string.h>

#include "allocator.h"

static int param_set_alloc(const char *val, const struct kernel_param *kp)
{
	unsigned long bytes;
	void *p;

	(void)kp;

	if (kstrtoul(val, 0, &bytes))
		return -EINVAL;

	if (bytes == 0)
		return -EINVAL;

	p = allocator_alloc((size_t)bytes);
	if (!p) {
		pr_warn("alloc %lu bytes failed\n", bytes);
		return -ENOMEM;
	}

	pr_info("allocated %lu bytes at %p\n", bytes, p);
	return 0;
}

static const struct kernel_param_ops param_ops_alloc = {
	.set = param_set_alloc,
};

module_param_cb(alloc, &param_ops_alloc, NULL, 0200);
MODULE_PARM_DESC(alloc,
		 "Allocate bytes (e.g. echo 8192 > .../alloc); address in dmesg");

static int param_set_free(const char *val, const struct kernel_param *kp)
{
	unsigned long addr;
	void *ptr;
	int ret;

	(void)kp;

	if (kstrtoul(val, 0, &addr))
		return -EINVAL;

	ptr = (void *)addr;
	ret = allocator_free(ptr);
	switch (ret) {
	case ALLOC_OK:
		pr_info("freed memory at %p\n", ptr);
		return 0;
	case ALLOC_INVALID:
		return -EINVAL;
	case ALLOC_NOT_FOUND:
		pr_warn("free: pointer not found %p\n", ptr);
		return -ENOENT;
	default:
		return -EIO;
	}
}

static const struct kernel_param_ops param_ops_free = {
	.set = param_set_free,
};

module_param_cb(free, &param_ops_free, NULL, 0200);
MODULE_PARM_DESC(free,
		 "Free by address (e.g. echo 0xffff888012340000 > .../free)");

static int param_get_stats(char *buf, const struct kernel_param *kp)
{
	struct stats_info s;

	(void)kp;

	s = allocator_get_stats();
	return scnprintf(
		buf, PAGE_SIZE,
		"Total: %zu KB | Free: %zu KB | Allocated: %zu KB | Fragmentation: %zu%%\n",
		s.total_memory / 1024U, s.free_memory / 1024U,
		s.allocated_memory / 1024U, s.fragmentation_percent);
}

static const struct kernel_param_ops param_ops_stats = {
	.get = param_get_stats,
};

module_param_cb(stats, &param_ops_stats, NULL, 0444);
MODULE_PARM_DESC(stats, "Allocator statistics (read-only)");

static int param_get_bitmap_info(char *buf, const struct kernel_param *kp)
{
	(void)kp;
	return allocator_format_bitmap_info(buf, PAGE_SIZE);
}

static const struct kernel_param_ops param_ops_bitmap_info = {
	.get = param_get_bitmap_info,
};

module_param_cb(bitmap_info, &param_ops_bitmap_info, NULL, 0444);
MODULE_PARM_DESC(bitmap_info, "Bitmap preview (read-only)");
