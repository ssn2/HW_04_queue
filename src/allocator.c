/*
 * allocator.c — пул 10 MiB, блоки по 4 KiB, first-fit, spinlock
 */

#define pr_fmt(fmt) KBUILD_MODNAME ": " fmt

#include <linux/kernel.h>
#include <linux/module.h>
#include <linux/slab.h>
#include <linux/vmalloc.h>
#include <linux/string.h>

#include "allocator.h"
#include "bitmap.h"

static struct memory_allocator g_alloc;

struct alloc_track {
	void *ptr;
	size_t start_block;
	size_t num_blocks;
	bool in_use;
};

static struct alloc_track g_track[ALLOCATOR_TOTAL_BLOCKS];

static int track_add_locked(void *ptr, size_t start_block, size_t num_blocks)
{
	size_t i;

	for (i = 0; i < ALLOCATOR_TOTAL_BLOCKS; i++) {
		if (!g_track[i].in_use) {
			g_track[i].ptr = ptr;
			g_track[i].start_block = start_block;
			g_track[i].num_blocks = num_blocks;
			g_track[i].in_use = true;
			return 0;
		}
	}
	return -1;
}

static struct alloc_track *track_find_locked(void *ptr)
{
	size_t i;

	if (!ptr)
		return NULL;

	for (i = 0; i < ALLOCATOR_TOTAL_BLOCKS; i++) {
		if (g_track[i].in_use && g_track[i].ptr == ptr)
			return &g_track[i];
	}
	return NULL;
}

static void track_remove_locked(struct alloc_track *t)
{
	t->in_use = false;
	t->ptr = NULL;
}

int allocator_init(void)
{
	unsigned long flags;

	memset(&g_alloc, 0, sizeof(g_alloc));
	memset(g_track, 0, sizeof(g_track));

	g_alloc.total_blocks = ALLOCATOR_TOTAL_BLOCKS;
	g_alloc.block_size = ALLOCATOR_BLOCK_SIZE;
	spin_lock_init(&g_alloc.lock);

	g_alloc.bitmap = kzalloc(ALLOCATOR_BITMAP_BYTES, GFP_KERNEL);
	if (!g_alloc.bitmap)
		return -1;

	g_alloc.memory_pool = vmalloc(ALLOCATOR_TOTAL_MEMORY);
	if (!g_alloc.memory_pool) {
		kfree(g_alloc.bitmap);
		g_alloc.bitmap = NULL;
		return -1;
	}

	spin_lock_irqsave(&g_alloc.lock, flags);
	memset(g_alloc.bitmap, 0, ALLOCATOR_BITMAP_BYTES);
	spin_unlock_irqrestore(&g_alloc.lock, flags);

	return 0;
}

void *allocator_alloc(size_t bytes)
{
	unsigned long flags;
	size_t num_blocks;
	size_t start = 0;
	void *ptr;

	if (bytes == 0)
		return NULL;

	num_blocks = DIV_ROUND_UP(bytes, g_alloc.block_size);
	if (num_blocks == 0 || num_blocks > g_alloc.total_blocks)
		return NULL;

	spin_lock_irqsave(&g_alloc.lock, flags);

	if (bitmap_find_first_fit(g_alloc.bitmap, g_alloc.total_blocks,
				   num_blocks, &start) != 0) {
		spin_unlock_irqrestore(&g_alloc.lock, flags);
		return NULL;
	}

	bitmap_set_range(g_alloc.bitmap, start, num_blocks);
	ptr = (char *)g_alloc.memory_pool + start * g_alloc.block_size;

	if (track_add_locked(ptr, start, num_blocks) != 0) {
		bitmap_clear_range(g_alloc.bitmap, start, num_blocks);
		spin_unlock_irqrestore(&g_alloc.lock, flags);
		return NULL;
	}

	spin_unlock_irqrestore(&g_alloc.lock, flags);
	return ptr;
}

int allocator_free(void *ptr)
{
	unsigned long flags;
	struct alloc_track *t;
	size_t start;
	size_t n;

	if (!ptr)
		return ALLOC_INVALID;

	spin_lock_irqsave(&g_alloc.lock, flags);

	t = track_find_locked(ptr);
	if (!t) {
		spin_unlock_irqrestore(&g_alloc.lock, flags);
		return ALLOC_NOT_FOUND;
	}

	start = t->start_block;
	n = t->num_blocks;

	if (start + n > g_alloc.total_blocks) {
		spin_unlock_irqrestore(&g_alloc.lock, flags);
		return ALLOC_INVALID;
	}

	bitmap_clear_range(g_alloc.bitmap, start, n);
	track_remove_locked(t);

	spin_unlock_irqrestore(&g_alloc.lock, flags);
	return ALLOC_OK;
}

struct stats_info allocator_get_stats(void)
{
	unsigned long flags;
	struct stats_info s;
	size_t allocated_blocks;
	size_t max_free_run;
	size_t free_blocks;

	memset(&s, 0, sizeof(s));

	spin_lock_irqsave(&g_alloc.lock, flags);

	if (!g_alloc.bitmap || !g_alloc.memory_pool) {
		spin_unlock_irqrestore(&g_alloc.lock, flags);
		return s;
	}

	allocated_blocks =
		bitmap_count_allocated(g_alloc.bitmap, g_alloc.total_blocks);
	max_free_run =
		bitmap_max_free_run(g_alloc.bitmap, g_alloc.total_blocks);
	free_blocks = g_alloc.total_blocks - allocated_blocks;

	s.total_blocks = g_alloc.total_blocks;
	s.allocated_blocks = allocated_blocks;
	s.free_blocks = free_blocks;
	s.total_memory = g_alloc.total_blocks * g_alloc.block_size;
	s.allocated_memory = allocated_blocks * g_alloc.block_size;
	s.free_memory = free_blocks * g_alloc.block_size;

	if (s.free_memory > 0) {
		size_t frag_bytes = s.free_memory - max_free_run * g_alloc.block_size;

		s.fragmentation_percent = (100U * frag_bytes) / s.free_memory;
		if (s.fragmentation_percent > 100U)
			s.fragmentation_percent = 100U;
	} else {
		s.fragmentation_percent = 0;
	}

	spin_unlock_irqrestore(&g_alloc.lock, flags);
	return s;
}

void allocator_cleanup(void)
{
	unsigned long flags;

	spin_lock_irqsave(&g_alloc.lock, flags);
	memset(g_track, 0, sizeof(g_track));
	spin_unlock_irqrestore(&g_alloc.lock, flags);

	vfree(g_alloc.memory_pool);
	kfree(g_alloc.bitmap);
	g_alloc.memory_pool = NULL;
	g_alloc.bitmap = NULL;
}

int allocator_format_bitmap_info(char *buf, size_t buflen)
{
	unsigned long flags;
	const size_t preview = 256;
	size_t b;
	int len = 0;
	int r;

	if (!buf || buflen < 4)
		return 0;

	spin_lock_irqsave(&g_alloc.lock, flags);

	if (!g_alloc.bitmap) {
		spin_unlock_irqrestore(&g_alloc.lock, flags);
		return scnprintf(buf, buflen, "uninitialized\n");
	}

	r = scnprintf(buf + len, buflen - (size_t)len,
		      "blocks=%zu used_bits=%zu [",
		      g_alloc.total_blocks,
		      bitmap_count_allocated(g_alloc.bitmap,
					     g_alloc.total_blocks));
	if (r < 0) {
		spin_unlock_irqrestore(&g_alloc.lock, flags);
		return 0;
	}
	len += r;

	for (b = 0; b < preview && b < g_alloc.total_blocks; b++) {
		char c = bitmap_test_bit(g_alloc.bitmap, b) ? 'X' : '.';

		if ((size_t)len + 2 >= buflen)
			break;
		buf[len++] = c;
	}
	if (g_alloc.total_blocks > preview && (size_t)len + 4 < buflen) {
		r = scnprintf(buf + len, buflen - (size_t)len, "...");
		if (r > 0)
			len += r;
	}

	if ((size_t)len + 2 < buflen)
		len += scnprintf(buf + len, buflen - (size_t)len, "]\n");

	spin_unlock_irqrestore(&g_alloc.lock, flags);
	return len;
}
