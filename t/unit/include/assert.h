/* SPDX-License-Identifier: GPL-3.0-or-later */
/*
 * Copyright 2026 Jiamu Sun <39@barroit.sh>
 */

#ifndef ASSERT_H
#define ASSERT_H

#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#define __assert_fail(fmt, ...)						\
	fprintf(stderr, "%s:%d:%s(): " fmt "\n", __FILE__, __LINE__,	\
		__func__, ##__VA_ARGS__)

#define ASSERT_TRUE(x)							\
do {									\
	if (!(x)) {							\
		__assert_fail("assert '%s' is true failed", #x);	\
		return -1;						\
	}								\
} while (0)

#define ASSERT_FALSE(x)							\
do {									\
	if (x) {							\
		__assert_fail("assert '%s' is false failed", #x);	\
		return -1;						\
	}								\
} while (0)

#define __ASSERT_CMP(a, op, b)						\
do {									\
	const typeof(a) __left = (a);					\
	const typeof(b) __right = (b);					\
									\
	if (!(__left op __right)) {					\
		__assert_fail("assert %s " #op " %s failed, "		\
			      "%jd (0x%jx) vs %jd (0x%jx)",		\
			      #a, #b,					\
			      (intmax_t)__left, (uintmax_t)__left,	\
			      (intmax_t)__right, (uintmax_t)__right);	\
		return -1;						\
	}								\
} while (0)

#define ASSERT_EQ(a, b) __ASSERT_CMP(a, ==, b)
#define ASSERT_NE(a, b) __ASSERT_CMP(a, !=, b)
#define ASSERT_LT(a, b) __ASSERT_CMP(a, <, b)
#define ASSERT_LE(a, b) __ASSERT_CMP(a, <=, b)
#define ASSERT_GT(a, b) __ASSERT_CMP(a, >, b)
#define ASSERT_GE(a, b) __ASSERT_CMP(a, >=, b)

#define __ASSERT_PTR_CMP(a, op, b)					\
do {									\
	const void *__left = (a);					\
	const void *__right = (b);					\
									\
	if (!(__left op __right)) {					\
		__assert_fail("assert %s " #op " %s failed, %p vs %p",	\
			      #a, #b, __left, __right);			\
		return -1;						\
	}								\
} while (0)

#define ASSERT_PTR_EQ(a, b) __ASSERT_PTR_CMP(a, ==, b)
#define ASSERT_PTR_NE(a, b) __ASSERT_PTR_CMP(a, !=, b)

#define ASSERT_NULL(p)							\
do {									\
	const void *__ptr = (p);					\
									\
	if (__ptr != NULL) {						\
		__assert_fail("assert %s == NULL failed, got %p",	\
			      #p, __ptr);				\
		return -1;						\
	}								\
} while (0)

#define ASSERT_NOT_NULL(p)						\
do {									\
	const void *__ptr = (p);					\
									\
	if (__ptr == NULL) {						\
		__assert_fail("assert %s != NULL failed", #p);		\
		return -1;						\
	}								\
} while (0)

#define ASSERT_STREQ(a, b)						\
do {									\
	const char *__left = (a);					\
	const char *__right = (b);					\
									\
	if (!__left || !__right || strcmp(__left, __right)) {		\
		__assert_fail("assert %s == %s failed, "		\
			      "\"%s\" != \"%s\"", #a, #b,		\
			      __left ? __left : "(null)",		\
			      __right ? __right : "(null)");		\
		return -1;						\
	}								\
} while (0)

#define ASSERT_STRNEQ(a, b)						\
do {									\
	const char *__left = (a);					\
	const char *__right = (b);					\
									\
	if (!__left || !__right || !strcmp(__left, __right)) {		\
		__assert_fail("assert %s != %s failed, "		\
			      "\"%s\" == \"%s\"", #a, #b,		\
			      __left ? __left : "(null)",		\
			      __right ? __right : "(null)");		\
		return -1;						\
	}								\
} while (0)

#define ASSERT_MEMEQ(a, b, n)						\
do {									\
	const void *__left = (a);					\
	const void *__right = (b);					\
									\
	size_t __len = (n);						\
	if (!__left || !__right || memcmp(__left, __right, __len)) {	\
		__assert_fail("assert %s == %s (%zu bytes) failed",	\
			      #a, #b, __len);				\
		return -1;						\
	}								\
} while (0)

#define ASSERT_MEMNEQ(a, b, n)						\
do {									\
	const void *__left = (a);					\
	const void *__right = (b);					\
	size_t __len = (n);						\
									\
	if (!__left || !__right || !memcmp(__left, __right, __len)) {	\
		__assert_fail("assert %s != %s (%zu bytes) failed",	\
			      #a, #b, __len);				\
		return -1;						\
	}								\
} while (0)

#endif /* ASSERT_H */
