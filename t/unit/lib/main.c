// SPDX-License-Identifier: GPL-3.0-or-later
/*
 * Copyright 2026 Jiamu Sun <39@barroit.sh>
 */

#include <errno.h>
#include <fcntl.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <unistd.h>

#include "test.h"

static void verify_prereq_tests(const char *program, const char *prereq)
{
	int fd;
	struct stat st;

	char *buf;
	char *cur;
	size_t lack = 0;

	fd = open(prereq, O_RDONLY);
	fstat(fd, &st);

	if (st.st_size == 1)
		goto close_fd;

	buf = mmap(NULL, st.st_size, PROT_READ | PROT_WRITE, MAP_PRIVATE, fd,
		   0);
	if (buf == MAP_FAILED) {
		printf("Bail out! terminate %s, %s\n", program,
		       strerror(errno));
		exit(1);
	}

	cur = buf;
	while (cur < &buf[st.st_size]) {
		char *lf = memchr(cur, '\n', &buf[st.st_size] - cur);
		struct stat __st;

		*lf = 0;
		if (!stat(cur, &__st))
			goto next;

		switch (lack) {
		case 0:
			printf("Bail out! terminate %s, missing %s", program,
			       cur);
			break;
		default:
			printf(", %s", cur);
		}

		lack++;
next:
		cur = lf + 1;
	}

	if (lack) {
		putchar('\n');
		exit(1);
	}

	munmap(buf, st.st_size);
close_fd:
	close(fd);
}

static void print_comment(const char **comment)
{
	while (*comment)
		printf("# %s\n", *comment++);
}

static void bailout(const char *reason)
{
	if (*reason)
		printf("Bail out! %s\n", reason);
	else
		puts("Bail out!");

	exit(1);
}

static void setup_test(void)
{
	struct tap tap = { 0 };

	test_init(&tap);
	atexit(test_exit);

	if (tap.comment)
		print_comment(tap.comment);

	if (tap.bailout)
		bailout(tap.bailout);

	if (tap.directive.type) {
		if (tap.directive.reason)
			printf("1..0 # skip %s\n", tap.directive.reason);
		else
			puts("1..0 # skip");

		exit(0);
	}
}

int main(int argc, const char **argv)
{
	uintptr_t size = (uintptr_t)__test_tail - (uintptr_t)__test_head;
	size_t len = size / sizeof(*__test_head);

	size_t idx;
	test_func_t *tests = __test_head;

	setvbuf(stdout, NULL, _IOLBF, 0);
	setvbuf(stderr, NULL, _IOLBF, 0);

	puts("TAP version 14");

	if (argc == 2)
		verify_prereq_tests(argv[0], argv[1]);

	if (!len) {
		printf("1..0 # skip %s, no test found\n", argv[0]);
		exit(0);
	}

	setup_test();

	printf("1..%zu # %s\n", len, argv[0]);

	for (idx = 0; idx < len; idx++) {
		int err;
		struct tap tap = { 0 };

		err = tests[idx](&tap);

		printf("%sok %zu", err ? "not " : "", idx + 1);

		if (tap.description)
			printf(" - %s", tap.description);

		if (tap.directive.type) {
			fputs(" # ", stdout);

			switch (tap.directive.type) {
			case TAP_TODO:
				fputs("todo", stdout);
				break;
			case TAP_SKIP:
				fputs("skip", stdout);
			}

			if (tap.directive.reason)
				printf(" %s", tap.directive.reason);
		}

		putchar('\n');

		if (tap.comment)
			print_comment(tap.comment);

		if (tap.bailout)
			bailout(tap.bailout);
	}

	exit(0);
}

attr_weak void test_init(struct tap *tap)
{
}

attr_weak void test_exit(void)
{
}
