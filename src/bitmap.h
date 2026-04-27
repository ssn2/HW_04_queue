#ifndef _BITMAP_H
#define _BITMAP_H

#include <linux/types.h>

size_t bitmap_bytes_for_blocks(size_t nblocks);
void bitmap_set_bit(unsigned char *bm, size_t bit);
void bitmap_clear_bit(unsigned char *bm, size_t bit);
int bitmap_test_bit(const unsigned char *bm, size_t bit);
void bitmap_set_range(unsigned char *bm, size_t start, size_t n);
void bitmap_clear_range(unsigned char *bm, size_t start, size_t n);
int bitmap_find_first_fit(const unsigned char *bm, size_t total_blocks,
			    size_t need, size_t *out_start);
size_t bitmap_max_free_run(const unsigned char *bm, size_t total_blocks);
size_t bitmap_count_allocated(const unsigned char *bm, size_t total_blocks);

#endif /* _BITMAP_H */
