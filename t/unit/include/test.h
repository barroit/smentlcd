/* SPDX-License-Identifier: GPL-3.0-or-later */
/*
 * Copyright 2026 Jiamu Sun <39@barroit.sh>
 */

#ifndef TEST_H
#define TEST_H

#include "attr.h"

/**
 * struct tap - TAP 14 metadata for a test point or test_init().
 * @description: Single-line test point description.
 * @directive: TAP directive configuration.
 * @type: Directive kind (%TAP_TODO or %TAP_SKIP), or zero for none.
 * @reason: Optional reason appended after the directive keyword.
 * @bailout: Non-%NULL string to abort the test plan with a bailout line.
 * @comment: %NULL-terminated array of comment lines prefixed with '# '.
 */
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

/**
 * typedef test_func_t - Test point function pointer.
 * @tap: TAP metadata for the test point.
 *
 * Return: Zero on pass, or non-zero on failure.
 */
typedef int (*test_func_t)(struct tap *tap);

/**
 * test_init() - Perform plan-wide setup before running test points.
 * @tap: TAP metadata for comments, skipping the plan, or bailing out.
 *
 * Defined as a weak no-op by default. A test plan may override it to
 * initialize shared state, emit plan-level comments, skip the plan, or bail
 * out on setup failure.
 */
void test_init(struct tap *tap);

/**
 * test_exit() - Perform plan-wide cleanup at process exit.
 *
 * Defined as a weak no-op by default and registered with atexit() before
 * test_init() runs.
 */
void test_exit(void);

/**
 * macro TEST_DEFINE_POINT - Define and register a test point.
 * @name: Test point name suffix.
 *
 * Expands to a static function named __test_<name> taking a &struct tap pointer
 * and registers its pointer __test_<name>_fn in the test point section.
 */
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

/**
 * test_free() - Free a heap pointer through attr_cleanup().
 * @p: Address of the local pointer variable to free.
 */
void test_free(void *p);

#endif /* TEST_H */
