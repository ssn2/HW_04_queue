/*
 * fifo_ops.c — операции над FIFO на базе kfifo
 */

#define pr_fmt(fmt) KBUILD_MODNAME ": " fmt

#include <linux/kernel.h>
#include <linux/module.h>
#include <linux/mutex.h>
#include <linux/slab.h>
#include <linux/kfifo.h>

#include "fifo_ops.h"

static struct fifo_device fifo_dev;
static DEFINE_MUTEX(fifo_lock);

static inline unsigned int entry_size(void)
{
	return sizeof(struct fifo_entry);
}

int fifo_init(int size)
{
	int ret;

	if (size <= 0)
		return FIFO_INVALID;

	mutex_lock(&fifo_lock);

	if (kfifo_initialized(&fifo_dev.queue))
		kfifo_free(&fifo_dev.queue);

	fifo_dev.max_size = size;

	ret = kfifo_alloc(&fifo_dev.queue, size * entry_size(), GFP_KERNEL);
	if (ret) {
		pr_err("kfifo_alloc failed (%d)\n", ret);
		mutex_unlock(&fifo_lock);
		return FIFO_NOMEM;
	}

	mutex_unlock(&fifo_lock);
	pr_info("FIFO initialized, capacity %d elements\n", size);
	return FIFO_OK;
}

void fifo_cleanup(void)
{
	mutex_lock(&fifo_lock);
	if (kfifo_initialized(&fifo_dev.queue))
		kfifo_free(&fifo_dev.queue);
	mutex_unlock(&fifo_lock);
}

int fifo_enqueue(int value)
{
	struct fifo_entry e;
	unsigned int n;
	int ret = FIFO_OK;

	e.data = value;

	mutex_lock(&fifo_lock);

	if (!kfifo_initialized(&fifo_dev.queue)) {
		ret = FIFO_INVALID;
		goto out;
	}

	if (kfifo_avail(&fifo_dev.queue) < entry_size()) {
		ret = FIFO_FULL;
		goto out;
	}

	n = kfifo_in(&fifo_dev.queue, &e, entry_size());
	if (n != entry_size())
		ret = FIFO_FULL;

out:
	mutex_unlock(&fifo_lock);
	return ret;
}

int fifo_dequeue(void)
{
	struct fifo_entry e;
	unsigned int n;
	int ret;

	mutex_lock(&fifo_lock);

	if (!kfifo_initialized(&fifo_dev.queue)) {
		ret = FIFO_INVALID;
		goto out;
	}

	if (kfifo_is_empty(&fifo_dev.queue)) {
		ret = FIFO_EMPTY;
		goto out;
	}

	n = kfifo_out(&fifo_dev.queue, &e, entry_size());
	if (n != entry_size()) {
		ret = FIFO_EMPTY;
		goto out;
	}

	ret = e.data;

out:
	mutex_unlock(&fifo_lock);
	return ret;
}

int fifo_peek(void)
{
	struct fifo_entry e;
	unsigned int n;
	int ret;

	mutex_lock(&fifo_lock);

	if (!kfifo_initialized(&fifo_dev.queue)) {
		ret = FIFO_INVALID;
		goto out;
	}

	if (kfifo_is_empty(&fifo_dev.queue)) {
		ret = FIFO_EMPTY;
		goto out;
	}

	n = kfifo_out_peek(&fifo_dev.queue, &e, entry_size());
	if (n != entry_size()) {
		ret = FIFO_EMPTY;
		goto out;
	}

	ret = e.data;

out:
	mutex_unlock(&fifo_lock);
	return ret;
}

int fifo_is_empty(void)
{
	int r;

	mutex_lock(&fifo_lock);
	if (!kfifo_initialized(&fifo_dev.queue)) {
		r = 1;
		goto out;
	}
	r = kfifo_is_empty(&fifo_dev.queue) ? 1 : 0;
out:
	mutex_unlock(&fifo_lock);
	return r;
}

int fifo_is_full(void)
{
	int r;

	mutex_lock(&fifo_lock);
	if (!kfifo_initialized(&fifo_dev.queue)) {
		r = 0;
		goto out;
	}
	r = kfifo_avail(&fifo_dev.queue) < entry_size() ? 1 : 0;
out:
	mutex_unlock(&fifo_lock);
	return r;
}

int fifo_size(void)
{
	unsigned int len;
	int n;

	mutex_lock(&fifo_lock);
	if (!kfifo_initialized(&fifo_dev.queue)) {
		n = 0;
		goto out;
	}
	len = kfifo_len(&fifo_dev.queue);
	n = (int)(len / entry_size());
out:
	mutex_unlock(&fifo_lock);
	return n;
}

int fifo_available(void)
{
	unsigned int av;
	int n;

	mutex_lock(&fifo_lock);
	if (!kfifo_initialized(&fifo_dev.queue)) {
		n = 0;
		goto out;
	}
	av = kfifo_avail(&fifo_dev.queue);
	n = (int)(av / entry_size());
out:
	mutex_unlock(&fifo_lock);
	return n;
}

void fifo_clear(void)
{
	mutex_lock(&fifo_lock);
	if (kfifo_initialized(&fifo_dev.queue))
		kfifo_reset(&fifo_dev.queue);
	mutex_unlock(&fifo_lock);
}
