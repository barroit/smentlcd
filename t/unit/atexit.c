// SPDX-License-Identifier: GPL-3.0-or-later
/*
 * Copyright 2026 Jiamu Sun <39@barroit.sh>
 */

#include "atexit.h"

#include "assert.h"
#include "test.h"

#include <stdlib.h>
#include <string.h>
#include <sys/wait.h>
#include <unistd.h>

#define BUF_SIZE 512

static int output;

static void write_a(void)
{
	ssize_t nr = write(output, "a", 1);

	if (nr != 1)
		_exit(1);
}

static void write_b(void)
{
	ssize_t nr = write(output, "b", 1);

	if (nr != 1)
		_exit(1);
}

static int check_exit(int (*setup)(void), const char *expected)
{
	int pipefd[2];
	int err;
	pid_t pid;
	pid_t waited;
	int status;
	int exited;
	int code;
	char buf[BUF_SIZE];
	ssize_t nr;
	size_t len = strlen(expected);

	err = pipe(pipefd);
	ASSERT_EQ(err, 0);

	pid = fork();
	if (!pid) {
		alarm(10);
		close(pipefd[0]);
		output = pipefd[1];

		atexit_setup();
		err = setup();
		if (err)
			_exit(1);

		exit(0);
	}

	close(pipefd[1]);
	if (pid < 0)
		close(pipefd[0]);
	ASSERT_GE(pid, 0);

	waited = waitpid(pid, &status, 0);
	nr = read(pipefd[0], buf, sizeof(buf));
	close(pipefd[0]);
	ASSERT_EQ(waited, pid);

	exited = WIFEXITED(status);
	ASSERT_TRUE(exited);

	code = WEXITSTATUS(status);
	ASSERT_EQ(code, 0);

	ASSERT_EQ(nr, len);
	ASSERT_MEMEQ(buf, expected, len);
	return 0;
}

static int pop_last(void)
{
	atexit_routine_t fn;

	atexit_push(write_a);
	atexit_push(write_b);
	fn = atexit_pop();
	ASSERT_TRUE(fn == write_b);
	return 0;
}

TEST_DEFINE_POINT(atexit_pop)
{
	tap->description = "atexit_pop returns the last routine uncalled";

	return check_exit(pop_last, "a");
}

static int push_pair(void)
{
	atexit_push(write_a);
	atexit_push(write_b);
	return 0;
}

TEST_DEFINE_POINT(atexit_order)
{
	tap->description = "exit routines run in reverse order";

	return check_exit(push_pair, "ba");
}

static int push_twice(void)
{
	atexit_push(write_a);
	atexit_push(write_a);
	return 0;
}

TEST_DEFINE_POINT(atexit_duplicate)
{
	tap->description = "a routine pushed twice runs twice";

	return check_exit(push_twice, "aa");
}

static void push_b(void)
{
	atexit_push(write_b);
}

static int push_during_exit(void)
{
	atexit_push(write_a);
	atexit_push(push_b);
	return 0;
}

TEST_DEFINE_POINT(atexit_push_during_exit)
{
	tap->description = "a routine pushed during exit runs next";

	return check_exit(push_during_exit, "ba");
}
