#ifndef _KERNEL_FIFO_H
#define _KERNEL_FIFO_H

#include <linux/kfifo.h>

#define FIFO_OK     0  /* Операция успешна */
#define FIFO_EMPTY  -1 /* Очередь пуста */
#define FIFO_FULL   -2 /* Очередь полна */
#define FIFO_NOMEM  -3 /* Нет памяти */
#define FIFO_INVALID -4 /* Неверный параметр */

struct fifo_device {
	struct kfifo queue; /* Встроенный буфер kfifo */
	int max_size;	    /* Максимальный размер очереди (элементов) */
};

struct fifo_entry {
	int data; /* Данные (целое число) */
};

int fifo_init(int size);
void fifo_cleanup(void);

int fifo_enqueue(int value);
int fifo_dequeue(void);
int fifo_peek(void);

int fifo_is_empty(void);
int fifo_is_full(void);
int fifo_size(void);
int fifo_available(void);
void fifo_clear(void);

#endif /* _KERNEL_FIFO_H */
