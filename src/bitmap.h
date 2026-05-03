#ifndef _BITMAP_H
#define _BITMAP_H

/*
 * Вспомогательные функции работы с bitmap (задание, раздел про bitmap).
 *
 * Bitmap — массив unsigned char: в каждом байте 8 бит, бит i отвечает за блок i.
 * Значение 0 — блок свободен, 1 — занят. Здесь только примитивы чтения/записи
 * и поиск first-fit; сам аллокатор вызывает эти функции из allocator.c.
 */

#include <linux/types.h>

/* Сколько байт нужно, чтобы покрыть nblocks битов (округление вверх до целого байта). */
size_t bitmap_bytes_for_blocks(size_t nblocks);

/* Установить или сбросить один бит (один блок). */
void bitmap_set_bit(unsigned char *bm, size_t bit);
void bitmap_clear_bit(unsigned char *bm, size_t bit);

/* Ненулевое значение, если бит установлен (блок занят). */
int bitmap_test_bit(const unsigned char *bm, size_t bit);

/* Пометить или очистить подряд идущие биты, начиная с start, длиной n. */
void bitmap_set_range(unsigned char *bm, size_t start, size_t n);
void bitmap_clear_range(unsigned char *bm, size_t start, size_t n);

/*
 * First-fit: найти первый индекс start, с которого подряд need битов равны нулю.
 * Возврат 0 и запись в *out_start — успех; -1 — места нет или неверные аргументы.
 */
int bitmap_find_first_fit(const unsigned char *bm, size_t total_blocks,
			  size_t need, size_t *out_start);

/* Длина самой длинной цепочки нулевых битов подряд (для оценки фрагментации). */
size_t bitmap_max_free_run(const unsigned char *bm, size_t total_blocks);

/* Сколько единичных битов в bitmap (сколько блоков занято). */
size_t bitmap_count_allocated(const unsigned char *bm, size_t total_blocks);

#endif /* _BITMAP_H */
