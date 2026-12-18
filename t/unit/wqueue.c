// SPDX-License-Identifier: GPL-3.0-or-later
/*
 * Copyright 2026 Jiamu Sun <39@barroit.sh>
 */

#include "wqueue.h"

#include "assert.h"
#include "test.h"

#include <errno.h>
#include <fcntl.h>
#include <limits.h>
#include <stdio.h>
#include <sys/wait.h>
#include <unistd.h>

#define BUF_SIZE PIPE_BUF

/*
 * The queue can only be initialized once per process.
 */
static int run_queue(int (*test)(int fd))
{
	pid_t pid = fork();
	pid_t waited;
	int status;
	int exited;
	int code;

	ASSERT_GE(pid, 0);
	if (!pid) {
		FILE *file = tmpfile();
		int fd;

		alarm(10);
		if (!file || wq_init())
			_exit(1);

		fd = fileno(file);
		code = test(fd);
		_exit(code != 0);
	}

	waited = waitpid(pid, &status, 0);
	ASSERT_EQ(waited, pid);

	exited = WIFEXITED(status);
	ASSERT_TRUE(exited);

	code = WEXITSTATUS(status);
	ASSERT_EQ(code, 0);
	return 0;
}

static int drain_queue(int fd)
{
	char src[CONFIG_WQ_QUEUE_LEN];
	char buf[CONFIG_WQ_QUEUE_LEN];
	size_t idx;
	off_t len;
	ssize_t nr;

	for (idx = 0; idx < sizeof(src); idx++) {
		src[idx] = idx;
		wq_write(fd, &src[idx], 1);
	}
	wq_exit();

	len = lseek(fd, 0, SEEK_END);
	ASSERT_EQ(len, sizeof(src));

	nr = pread(fd, buf, sizeof(buf), 0);
	ASSERT_EQ(nr, sizeof(buf));
	ASSERT_MEMEQ(buf, src, sizeof(src));
	return 0;
}

TEST_DEFINE_POINT(wq_exit_drain)
{
	tap->description = "wq_exit drains queued writes in order";

	return run_queue(drain_queue);
}

static int write_wrap(int fd)
{
	int pipefd[2];
	size_t idx;
	char c;
	int err;
	ssize_t nr;

	err = pipe(pipefd);
	ASSERT_EQ(err, 0);

	for (idx = 0; idx < CONFIG_WQ_QUEUE_LEN; idx++) {
		wq_write(pipefd[1], "a", 1);
		nr = read(pipefd[0], &c, 1);
		ASSERT_EQ(nr, 1);
		ASSERT_EQ(c, 'a');
	}

	wq_write(fd, "b", 1);
	wq_exit();
	close(pipefd[1]);
	close(pipefd[0]);

	nr = pread(fd, &c, 1, 0);
	ASSERT_EQ(nr, 1);
	ASSERT_EQ(c, 'b');
	return 0;
}

TEST_DEFINE_POINT(wq_write_wrap)
{
	tap->description = "wq_write reuses slots after the ring wraps";

	return run_queue(write_wrap);
}

static int write_max(int fd)
{
	char src[CONFIG_PR_BUF_SIZE] = { [CONFIG_PR_BUF_SIZE - 1] = 'x' };
	char buf[CONFIG_PR_BUF_SIZE];
	off_t len;
	ssize_t nr;

	wq_write(fd, src, sizeof(src));
	wq_exit();

	len = lseek(fd, 0, SEEK_END);
	ASSERT_EQ(len, sizeof(src));

	nr = pread(fd, buf, sizeof(buf), 0);
	ASSERT_EQ(nr, sizeof(buf));
	ASSERT_MEMEQ(buf, src, sizeof(src));
	return 0;
}

TEST_DEFINE_POINT(wq_write_max)
{
	tap->description = "wq_write preserves a full slot of binary data";

	return run_queue(write_max);
}

static int write_oversize(int fd)
{
	char src[CONFIG_PR_BUF_SIZE + 1] = { [CONFIG_PR_BUF_SIZE] = 'x' };
	char buf[CONFIG_PR_BUF_SIZE + 1];
	ssize_t nr;
	off_t len;

	wq_write(fd, src, sizeof(src));
	nr = pread(fd, buf, sizeof(buf), 0);
	ASSERT_EQ(nr, sizeof(buf));
	ASSERT_MEMEQ(buf, src, sizeof(src));

	wq_exit();
	len = lseek(fd, 0, SEEK_END);
	ASSERT_EQ(len, sizeof(src));
	return 0;
}

TEST_DEFINE_POINT(wq_write_oversize)
{
	tap->description = "wq_write writes oversized data synchronously";

	return run_queue(write_oversize);
}

static int write_full(int fd)
{
	int pipefd[2];
	char buf[BUF_SIZE] = { 0 };
	size_t count = 0;
	size_t idx;
	char c = 'a';
	int err;
	off_t len;
	ssize_t nr;

	/*
	 * Block the first write so the worker cannot release any slots.
	 */
	err = pipe(pipefd);
	ASSERT_EQ(err, 0);

	err = fcntl(pipefd[1], F_SETFL, O_NONBLOCK);
	ASSERT_EQ(err, 0);

	while (write(pipefd[1], buf, sizeof(buf)) == sizeof(buf))
		count++;
	ASSERT_EQ(errno, EAGAIN);

	err = fcntl(pipefd[1], F_SETFL, 0);
	ASSERT_EQ(err, 0);

	wq_write(pipefd[1], &c, 1);
	c = 'b';
	for (idx = 1; idx < CONFIG_WQ_QUEUE_LEN; idx++)
		wq_write(fd, &c, 1);

	len = lseek(fd, 0, SEEK_END);
	ASSERT_EQ(len, 0);

	wq_write(fd, "x", 1);
	nr = pread(fd, buf, sizeof(buf), 0);
	ASSERT_EQ(nr, 1);
	ASSERT_EQ(buf[0], 'x');

	for (idx = 0; idx < count; idx++) {
		nr = read(pipefd[0], buf, sizeof(buf));
		ASSERT_EQ(nr, sizeof(buf));
	}

	wq_exit();
	close(pipefd[1]);

	nr = read(pipefd[0], buf, sizeof(buf));
	ASSERT_EQ(nr, 1);
	close(pipefd[0]);
	ASSERT_EQ(buf[0], 'a');

	len = lseek(fd, 0, SEEK_END);
	ASSERT_EQ(len, CONFIG_WQ_QUEUE_LEN);
	return 0;
}

TEST_DEFINE_POINT(wq_write_full)
{
	tap->description = "a full ring makes wq_write synchronous";

	return run_queue(write_full);
}
