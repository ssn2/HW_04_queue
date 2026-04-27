#ifndef _KERNEL_ALLOCATOR_H
#define _KERNEL_ALLOCATOR_H

#include <linux/spinlock.h>
#include <linux/types.h>

/* Ошибки */
#define ALLOC_OK        0  /* Операция успешна */
#define ALLOC_NOMEM     -1 /* Недостаточно памяти */
#define ALLOC_INVALID   -2 /* Неверный параметр */
#define ALLOC_NOT_FOUND -3 /* Блок не найден при освобождении */

#define ALLOCATOR_TOTAL_MEMORY  (10U * 1024U * 1024U) /* 10 MiB */
#define ALLOCATOR_BLOCK_SIZE    4096U
#define ALLOCATOR_TOTAL_BLOCKS  2560U
#define ALLOCATOR_BITMAP_BYTES  ((ALLOCATOR_TOTAL_BLOCKS + 7) / 8)

/* Структура аллокатора */
struct memory_allocator {
    unsigned char *bitmap;          /* Bitmap для отслеживания блоков (1 бит = 1 блок) */
    void *memory_pool;              /* Пул памяти для выделения */
    size_t total_blocks;            /* Общее количество блоков */
    size_t block_size;              /* Размер одного блока в байтах */
    spinlock_t lock;                /* Спинлок для синхронизации доступа */
};

/* Дескриптор выделенной области */
struct allocation_info {
    size_t start_block;             /* Индекс начального блока */
    size_t num_blocks;              /* Количество выделенных блоков */
};

/* Структура стаатистики аллокатора*/
struct stats_info {
    size_t total_blocks;            /* Общее количество блоков */
    size_t free_blocks;             /* Количество свободных блоков */
    size_t allocated_blocks;        /* Количество выделенных блоков */
    size_t total_memory;            /* Общий объем памяти в байтах */
    size_t free_memory;             /* Объем свободной памяти в байтах */
    size_t allocated_memory;        /* Объем выделенной памяти в байтах */
    size_t fragmentation_percent;   /* Процент фрагментации */
};

/* Инициализация аллокатора и выделение памяти */
int allocator_init(void);

/* Выделить блок памяти заданного размера */
void *allocator_alloc(size_t bytes);

/* Освободить блок памяти */
int allocator_free(void *ptr);

/* Получить статистику аллокатора */
struct stats_info allocator_get_stats(void);

/* Очистить аллокатор и освободить память */
void allocator_cleanup(void);

/* Форматировать информацию о bitmap */
int allocator_format_bitmap_info(char *buf, size_t buflen);

#endif /* _KERNEL_ALLOCATOR_H */
