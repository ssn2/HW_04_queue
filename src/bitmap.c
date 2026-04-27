/*
 * bitmap.c — битовые операции и first-fit поиск
 */

#include <linux/kernel.h>
#include <linux/types.h>

#include "bitmap.h"

static inline size_t byte_index(size_t bit)
{
	return bit >> 3;
}

static inline unsigned char bit_mask(size_t bit)
{
	return (unsigned char)(1U << (bit & 7));
}

size_t bitmap_bytes_for_blocks(size_t nblocks)
{
	return (nblocks + 7) >> 3;
}

void bitmap_set_bit(unsigned char *bm, size_t bit)
{
	bm[byte_index(bit)] |= bit_mask(bit);
}

void bitmap_clear_bit(unsigned char *bm, size_t bit)
{
	bm[byte_index(bit)] &= (unsigned char)~bit_mask(bit);
}

int bitmap_test_bit(const unsigned char *bm, size_t bit)
{
	return (bm[byte_index(bit)] & bit_mask(bit)) != 0;
}

void bitmap_set_range(unsigned char *bm, size_t start, size_t n)
{
	size_t i;

	for (i = 0; i < n; i++)
		bitmap_set_bit(bm, start + i);
}

void bitmap_clear_range(unsigned char *bm, size_t start, size_t n)
{
	size_t i;

	for (i = 0; i < n; i++)
		bitmap_clear_bit(bm, start + i);
}

int bitmap_find_first_fit(const unsigned char *bm, size_t total_blocks,
			    size_t need, size_t *out_start)
{
	size_t start;
	size_t i;

	if (!need || need > total_blocks || !out_start)
		return -1;

	for (start = 0; start + need <= total_blocks; start++) {
		for (i = 0; i < need; i++) {
			if (bitmap_test_bit(bm, start + i))
				break;
		}
		if (i == need) {
			*out_start = start;
			return 0;
		}
	}
	return -1;
}

size_t bitmap_max_free_run(const unsigned char *bm, size_t total_blocks)
{
	size_t b;
	size_t cur = 0;
	size_t best = 0;

	for (b = 0; b < total_blocks; b++) {
		if (!bitmap_test_bit(bm, b)) {
			cur++;
			if (cur > best)
				best = cur;
		} else {
			cur = 0;
		}
	}
	return best;
}

size_t bitmap_count_allocated(const unsigned char *bm, size_t total_blocks)
{
	size_t b;
	size_t cnt = 0;

	for (b = 0; b < total_blocks; b++) {
		if (bitmap_test_bit(bm, b))
			cnt++;
	}
	return cnt;
}
