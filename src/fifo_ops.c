/*
 * fifo_ops.c — операции над FIFO на базе kfifo
 */

#define pr_fmt(fmt) KBUILD_MODNAME ": " fmt

#include <linux/kernel.h>
#include <linux/module.h>
#include <linux/kfifo.h>

#include "fifo_ops.h"

static struct fifo_device fifo_dev;

static inline unsigned int entry_size(void)
{
	return sizeof(struct fifo_entry);
}

static int fifo_count(void)
{
	return (int)(kfifo_len(&fifo_dev.queue) / entry_size());
}

int fifo_init(int size)
{
	int ret;

	if (size <= 0)
		return FIFO_INVALID;

	if (kfifo_initialized(&fifo_dev.queue))
		kfifo_free(&fifo_dev.queue);

	fifo_dev.max_size = size;

	ret = kfifo_alloc(&fifo_dev.queue, size * entry_size(), GFP_KERNEL);
	if (ret) {
		pr_err("kfifo_alloc failed (%d)\n", ret);
		return FIFO_NOMEM;
	}

	pr_info("FIFO initialized, capacity %d elements\n", size);
	return FIFO_OK;
}

void fifo_cleanup(void)
{
	if (kfifo_initialized(&fifo_dev.queue))
		kfifo_free(&fifo_dev.queue);
}

int fifo_enqueue(int value)
{
	struct fifo_entry e;
	unsigned int n;

	e.data = value;

	if (!kfifo_initialized(&fifo_dev.queue))
		return FIFO_INVALID;

	if (fifo_count() >= fifo_dev.max_size)
		return FIFO_FULL;

	n = kfifo_in(&fifo_dev.queue, &e, entry_size());
	if (n != entry_size())
		return FIFO_FULL;

	return FIFO_OK;
}

int fifo_dequeue(void)
{
	struct fifo_entry e;
	unsigned int n;

	if (!kfifo_initialized(&fifo_dev.queue))
		return FIFO_INVALID;

	if (kfifo_is_empty(&fifo_dev.queue))
		return FIFO_EMPTY;

	n = kfifo_out(&fifo_dev.queue, &e, entry_size());
	if (n != entry_size())
		return FIFO_EMPTY;

	return e.data;
}

int fifo_peek(void)
{
	struct fifo_entry e;
	unsigned int n;

	if (!kfifo_initialized(&fifo_dev.queue))
		return FIFO_INVALID;

	if (kfifo_is_empty(&fifo_dev.queue))
		return FIFO_EMPTY;

	n = kfifo_out_peek(&fifo_dev.queue, &e, entry_size());
	if (n != entry_size())
		return FIFO_EMPTY;

	return e.data;
}

int fifo_is_empty(void)
{
	if (!kfifo_initialized(&fifo_dev.queue))
		return 1;
	return kfifo_is_empty(&fifo_dev.queue) ? 1 : 0;
}

int fifo_is_full(void)
{
	if (!kfifo_initialized(&fifo_dev.queue))
		return 0;
	return fifo_count() >= fifo_dev.max_size ? 1 : 0;
}

int fifo_size(void)
{
	if (!kfifo_initialized(&fifo_dev.queue))
		return 0;
	return fifo_count();
}

int fifo_available(void)
{
	if (!kfifo_initialized(&fifo_dev.queue))
		return 0;
	return fifo_dev.max_size - fifo_count();
}

void fifo_clear(void)
{
	if (kfifo_initialized(&fifo_dev.queue))
		kfifo_reset(&fifo_dev.queue);
}
