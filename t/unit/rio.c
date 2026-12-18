// SPDX-License-Identifier: GPL-3.0-or-later
/*
 * Copyright 2026 Jiamu Sun <39@barroit.sh>
 */

#include "rio.h"

#include "assert.h"
#include "test.h"

#include <errno.h>
#include <stdio.h>
#include <unistd.h>

#define BUF_SIZE 512

extern typeof(read) __real_read;
extern typeof(write) __real_write;
extern typeof(ftruncate) __real_ftruncate;

extern typeof(read) __wrap_read;
extern typeof(write) __wrap_write;
extern typeof(ftruncate) __wrap_ftruncate;

static int interrupts;
static size_t write_limit;

static int interrupted(void)
{
	if (!interrupts)
		return 0;

	interrupts--;
	errno = EINTR;
	return 1;
}

ssize_t __wrap_read(int fd, void *buf, size_t count)
{
	if (interrupted())
		return -1;

	return __real_read(fd, buf, count);
}

ssize_t __wrap_write(int fd, const void *buf, size_t count)
{
	if (interrupted())
		return -1;

	if (write_limit && count > write_limit)
		count = write_limit;

	return __real_write(fd, buf, count);
}

int __wrap_ftruncate(int fd, off_t length)
{
	if (interrupted())
		return -1;

	return __real_ftruncate(fd, length);
}

static void cleanup_io(FILE **file)
{
	interrupts = 0;
	write_limit = 0;
	if (*file)
		fclose(*file);
}

TEST_DEFINE_POINT(rread_retry)
{
	FILE *file attr_cleanup(cleanup_io) = tmpfile();
	char buf[BUF_SIZE];
	int fd;
	ssize_t nr;

	tap->description = "rread retries interrupted reads";

	ASSERT_NOT_NULL(file);
	fd = fileno(file);
	nr = pwrite(fd, "miku", 4, 0);
	ASSERT_EQ(nr, 4);

	interrupts = 2;
	nr = rread(fd, buf, sizeof(buf));
	ASSERT_EQ(interrupts, 0);
	ASSERT_EQ(nr, 4);
	ASSERT_MEMEQ(buf, "miku", 4);
	return 0;
}

TEST_DEFINE_POINT(rread_eof)
{
	FILE *file attr_cleanup(cleanup_io) = tmpfile();
	char buf[BUF_SIZE];
	int fd;
	ssize_t nr;

	tap->description = "rread returns zero at end of file";

	ASSERT_NOT_NULL(file);
	fd = fileno(file);
	nr = rread(fd, buf, sizeof(buf));
	ASSERT_EQ(nr, 0);
	return 0;
}

TEST_DEFINE_POINT(rread_error)
{
	char buf[BUF_SIZE];
	ssize_t nr;

	tap->description = "rread reports a bad file descriptor";

	errno = 0;
	nr = rread(-1, buf, sizeof(buf));
	ASSERT_EQ(nr, -1);
	ASSERT_EQ(errno, EBADF);
	return 0;
}

TEST_DEFINE_POINT(rwrite_retry)
{
	FILE *file attr_cleanup(cleanup_io) = tmpfile();
	char buf[BUF_SIZE];
	int fd;
	ssize_t nr;

	tap->description = "rwrite retries interrupted writes";

	ASSERT_NOT_NULL(file);
	fd = fileno(file);
	interrupts = 2;
	nr = rwrite(fd, "mi\0ku", 5);
	ASSERT_EQ(interrupts, 0);
	ASSERT_EQ(nr, 5);

	nr = pread(fd, buf, sizeof(buf), 0);
	ASSERT_EQ(nr, 5);
	ASSERT_MEMEQ(buf, "mi\0ku", 5);
	return 0;
}

TEST_DEFINE_POINT(rwrite_short)
{
	FILE *file attr_cleanup(cleanup_io) = tmpfile();
	char buf[BUF_SIZE];
	int fd;
	ssize_t nr;

	tap->description = "rwrite returns a short write without retrying";

	ASSERT_NOT_NULL(file);
	fd = fileno(file);
	write_limit = 2;
	nr = rwrite(fd, "miku", 4);
	ASSERT_EQ(nr, 2);

	nr = pread(fd, buf, sizeof(buf), 0);
	ASSERT_EQ(nr, 2);
	ASSERT_MEMEQ(buf, "mi", 2);
	return 0;
}

TEST_DEFINE_POINT(rwrite_error)
{
	ssize_t nr;

	tap->description = "rwrite reports a bad file descriptor";

	errno = 0;
	nr = rwrite(-1, "miku", 4);
	ASSERT_EQ(nr, -1);
	ASSERT_EQ(errno, EBADF);
	return 0;
}

TEST_DEFINE_POINT(rftruncate_retry)
{
	FILE *file attr_cleanup(cleanup_io) = tmpfile();
	int fd;
	int err;
	off_t len;

	tap->description = "rftruncate retries interrupted file extension";

	ASSERT_NOT_NULL(file);
	fd = fileno(file);
	interrupts = 2;
	err = rftruncate(fd, BUF_SIZE);
	ASSERT_EQ(interrupts, 0);
	ASSERT_EQ(err, 0);

	len = lseek(fd, 0, SEEK_END);
	ASSERT_EQ(len, BUF_SIZE);
	return 0;
}

TEST_DEFINE_POINT(rftruncate_shrink)
{
	FILE *file attr_cleanup(cleanup_io) = tmpfile();
	char buf[BUF_SIZE];
	int fd;
	ssize_t nr;
	int err;

	tap->description = "rftruncate keeps the first bytes when shrinking";

	ASSERT_NOT_NULL(file);
	fd = fileno(file);
	nr = pwrite(fd, "miku", 4, 0);
	ASSERT_EQ(nr, 4);

	err = rftruncate(fd, 2);
	ASSERT_EQ(err, 0);
	nr = pread(fd, buf, sizeof(buf), 0);
	ASSERT_EQ(nr, 2);
	ASSERT_MEMEQ(buf, "mi", 2);
	return 0;
}

TEST_DEFINE_POINT(rftruncate_error)
{
	int err;

	tap->description = "rftruncate reports a bad file descriptor";

	errno = 0;
	err = rftruncate(-1, 0);
	ASSERT_EQ(err, -1);
	ASSERT_EQ(errno, EBADF);
	return 0;
}
