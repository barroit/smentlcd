/* SPDX-License-Identifier: GPL-3.0-or-later */
/*
 * Copyright 2026 Jiamu Sun <39@barroit.sh>
 */

#ifndef TEST_H
#define TEST_H

#include "attr.h"

struct tap {
	const char *description;

	struct {
		enum {
			TAP_TODO = 1,
			TAP_SKIP,
		} type;
		const char *reason;
	} directive;

	const char *bailout;

	const char **comment;
};

typedef int (*test_func_t)(struct tap *);

void test_init(struct tap *tap);

void test_exit(void);

#define TEST_DEFINE_POINT(name) __TEST_DEFINE_POINT(__test_ ## name)
#define __TEST_DEFINE_POINT(name)					\
	static typeof(*((test_func_t)0)) name;				\
	static attr_section(__test_section) __test_no_object_asan	\
	attr_always_used test_func_t name ## _fn = &name;		\
	static int name(struct tap *tap)

#ifdef __APPLE__
# define __test_section "__DATA,__test"
#else
# define __test_section "test"
#endif

#ifdef __APPLE__
extern test_func_t __test_head[] __asm("section$start$__DATA$__test");
extern test_func_t __test_tail[] __asm("section$end$__DATA$__test");
#else
extern attr_weak test_func_t __test_head[] __asm("__start_test");
extern attr_weak test_func_t __test_tail[] __asm("__stop_test");
#endif

#ifdef CC_HAS_NO_OBJECT_ASAN
# define __test_no_object_asan attr_no_asan
#else
# define __test_no_object_asan
#endif

void test_free(void *p);

#endif /* TEST_H */
