// SPDX-License-Identifier: GPL-3.0-or-later
/*
 * Copyright 2026 Jiamu Sun <39@barroit.sh>
 */

#include "wqueue.h"

#include <errno.h>
#include <fcntl.h>
#include <pthread.h>
#include <stdint.h>
#include <string.h>
#include <sys/mman.h>
#include <unistd.h>

#include "barrier.h"
#include "print.h"
#include "rio.h"

struct slot {
	int fd;
	size_t len;
	char buf[CONFIG_PR_BUF_SIZE];
};

struct ring {
	struct slot slots[CONFIG_WQ_QUEUE_LEN];
	size_t head;
	size_t tail;
};

struct wqueue_ctx {
	struct ring *ring;
	pthread_t worker;
	int notify[2];

	int stop;
	int broken;
};

static struct wqueue_ctx ctx;

static void *drain_queue(void *data)
{
	struct slot *slot;
	size_t tail = 0;

	uint8_t tmp[CONFIG_WQ_QUEUE_LEN];
	int stop;

	do {
		if (rread(ctx.notify[0], tmp, sizeof(tmp)) <= 0)
			goto err_disable;

		stop = smp_load_acquire(&ctx.stop);
		while (tail != smp_load_acquire(&ctx.ring->head)) {
			slot = &ctx.ring->slots[tail % CONFIG_WQ_QUEUE_LEN];

			if (rwrite(slot->fd, slot->buf, slot->len) == -1)
				goto err_disable;

			smp_store_release(&ctx.ring->tail, ++tail);
		}
	} while (!stop);

	return NULL;

err_disable:
	WRITE_ONCE(ctx.broken, 1);
	return NULL;
}

int wq_init(void)
{
	int err;

	ctx.ring = mmap(NULL, sizeof(*ctx.ring), PROT_READ | PROT_WRITE,
			MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
	if (ctx.ring == MAP_FAILED) {
		pr_warn_errno("can't allocate write queue");
		return -1;
	}

	if (pipe2(ctx.notify, O_CLOEXEC) == -1) {
		pr_warn_errno("can't create write queue pipe");
		goto err_unmap;
	}

	if (fcntl(ctx.notify[1], F_SETFL, O_NONBLOCK) == -1) {
		pr_warn_errno("can't set write queue pipe non-blocking");
		goto err_close_pipe;
	}

	err = pthread_create(&ctx.worker, NULL, drain_queue, NULL);
	if (err) {
		pr_warn_errno2(err, "can't create write queue worker");
		goto err_close_pipe;
	}

	return 0;

err_close_pipe:
	close(ctx.notify[0]);
	close(ctx.notify[1]);
err_unmap:
	munmap(ctx.ring, sizeof(*ctx.ring));
	return -1;
}

static int wake_worker(void)
{
	uint8_t byte = 39;

	if (rwrite(ctx.notify[1], &byte, sizeof(byte)) == -1 &&
	    errno != EAGAIN) {
		WRITE_ONCE(ctx.broken, 1);
		return -1;
	}

	return 0;
}

void wq_write(int fd, const void *buf, size_t len)
{
	struct slot *slot;
	size_t head;

	if (READ_ONCE(ctx.broken) || len > CONFIG_PR_BUF_SIZE)
		goto err_fallback;

	head = READ_ONCE(ctx.ring->head);
	if (head - smp_load_acquire(&ctx.ring->tail) >= CONFIG_WQ_QUEUE_LEN) {
		wake_worker();
		goto err_fallback;
	}

	slot = &ctx.ring->slots[head % CONFIG_WQ_QUEUE_LEN];
	slot->fd = fd;
	slot->len = len;

	memcpy(slot->buf, buf, len);
	smp_store_release(&ctx.ring->head, head + 1);

	if (!wake_worker())
		return;

err_fallback:
	rwrite(fd, buf, len);
}

void wq_exit(void)
{
	smp_store_release(&ctx.stop, 1);
	wake_worker();

	pthread_join(ctx.worker, NULL);
	close(ctx.notify[0]);
	close(ctx.notify[1]);
	munmap(ctx.ring, sizeof(*ctx.ring));
}
