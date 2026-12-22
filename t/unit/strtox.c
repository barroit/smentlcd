// SPDX-License-Identifier: GPL-3.0-or-later
/*
 * Copyright 2026 Jiamu Sun <39@barroit.sh>
 */

#include "strtox.h"

#include "assert.h"
#include "test.h"

#include <errno.h>
#include <limits.h>
#include <stdint.h>

#define expect_unsigned(type, fn, str, base, expect)			\
do {									\
	type res = 0;							\
	int err;							\
									\
	errno = 0;							\
	err = fn(str, base, &res);					\
	ASSERT_EQ(err, 0);						\
	ASSERT_EQ(res, (type)(expect));					\
	ASSERT_EQ(errno, 0);						\
} while (0)

#define expect_signed(type, fn, str, base, expect)			\
do {									\
	type res = 0;							\
	int err;							\
									\
	errno = 0;							\
	err = fn(str, base, &res);					\
	ASSERT_EQ(err, 0);						\
	ASSERT_EQ(res, (type)(expect));					\
	ASSERT_EQ(errno, 0);						\
} while (0)

#define expect_error(type, fn, str, base, errnum)			\
do {									\
	type res = (type)0x5a;						\
	int err;							\
									\
	errno = 0;							\
	err = fn(str, base, &res);					\
	ASSERT_EQ(err, -1);						\
	ASSERT_EQ(errno, (errnum));					\
	ASSERT_EQ(res, (type)0x5a);					\
} while (0)

TEST_DEFINE_POINT(strtox_ull_parse)
{
	tap->description = "strtox_ull parses explicit and auto-detected bases";

	expect_unsigned(unsigned long long, strtox_ull, "42", 0, 42ull);
	expect_unsigned(unsigned long long, strtox_ull, "052", 0, 42ull);
	expect_unsigned(unsigned long long, strtox_ull, "0x2a", 0, 42ull);
	expect_unsigned(unsigned long long, strtox_ull, "+0x2a", 0, 42ull);
	expect_unsigned(unsigned long long, strtox_ull, "101010", 2, 42ull);
	expect_unsigned(unsigned long long, strtox_ull, "2a", 16, 42ull);
	return 0;
}

TEST_DEFINE_POINT(strtox_ull_invalid)
{
	tap->description = "strtox_ull rejects invalid input";

	expect_error(unsigned long long, strtox_ull, "", 0, EINVAL);
	expect_error(unsigned long long, strtox_ull, "+", 0, EINVAL);
	expect_error(unsigned long long, strtox_ull, "0x", 0, EINVAL);
	expect_error(unsigned long long, strtox_ull, "08", 0, EINVAL);
	expect_error(unsigned long long, strtox_ull, "12x", 10, EINVAL);
	expect_error(unsigned long long, strtox_ull, " 12", 10, EINVAL);
	expect_error(unsigned long long, strtox_ull, "12 ", 10, EINVAL);
	return 0;
}

TEST_DEFINE_POINT(strtox_ull_max)
{
	tap->description = "strtox_ull accepts ULLONG_MAX";

	expect_unsigned(unsigned long long, strtox_ull,
			"18446744073709551615", 10, ULLONG_MAX);
	return 0;
}

TEST_DEFINE_POINT(strtox_ull_overflow)
{
	tap->description = "strtox_ull rejects values above ULLONG_MAX";

	expect_error(unsigned long long, strtox_ull,
		     "18446744073709551616", 10, ERANGE);
	expect_error(unsigned long long, strtox_ull,
		     "4000000000000", 36, ERANGE);
	return 0;
}

TEST_DEFINE_POINT(strtox_unsigned_negative)
{
	tap->description = "unsigned conversions wrap negative inputs";

	expect_unsigned(unsigned long long, strtox_ull, "-1", 10, ULLONG_MAX);
	expect_unsigned(unsigned long long, strtox_ull, "-42", 10,
			ULLONG_MAX - 41);
	expect_unsigned(uint64_t, strtox_u64, "-1", 10, UINT64_MAX);
	expect_unsigned(unsigned long, strtox_ul, "-1", 10, ULONG_MAX);
	expect_unsigned(unsigned long, strtox_ul, "-42", 10, ULONG_MAX - 41);
	expect_unsigned(unsigned int, strtox_u, "-1", 10, UINT_MAX);
	expect_unsigned(unsigned int, strtox_u, "-42", 10, UINT_MAX - 41);
	expect_unsigned(uint32_t, strtox_u32, "-1", 10, UINT32_MAX);
	expect_unsigned(uint32_t, strtox_u32, "-42", 10, UINT32_MAX - 41);
	expect_unsigned(uint16_t, strtox_u16, "-1", 10, UINT16_MAX);
	expect_unsigned(uint16_t, strtox_u16, "-42", 10, UINT16_MAX - 41);
	expect_unsigned(uint8_t, strtox_u8, "-1", 10, UINT8_MAX);
	expect_unsigned(uint8_t, strtox_u8, "-42", 10, UINT8_MAX - 41);
	return 0;
}

TEST_DEFINE_POINT(strtox_unsigned_negative_overflow)
{
	tap->description = "unsigned conversions reject out-of-range negatives";

	expect_error(uint32_t, strtox_u32, "-4294967296", 10, ERANGE);
	expect_error(uint16_t, strtox_u16, "-65536", 10, ERANGE);
	expect_error(uint8_t, strtox_u8, "-256", 10, ERANGE);
	return 0;
}

TEST_DEFINE_POINT(strtox_ll_parse)
{
	tap->description = "strtox_ll parses signed decimal and hex input";

	expect_signed(long long, strtox_ll, "42", 0, 42ll);
	expect_signed(long long, strtox_ll, "+42", 0, 42ll);
	expect_signed(long long, strtox_ll, "-42", 0, -42ll);
	expect_signed(long long, strtox_ll, "-0x2a", 0, -42ll);
	return 0;
}

TEST_DEFINE_POINT(strtox_ll_max)
{
	tap->description = "strtox_ll accepts LLONG_MAX";

	expect_signed(long long, strtox_ll, "9223372036854775807", 10,
		      LLONG_MAX);
	return 0;
}

TEST_DEFINE_POINT(strtox_ll_min)
{
	tap->description = "strtox_ll accepts LLONG_MIN";

	expect_signed(long long, strtox_ll, "-9223372036854775808", 10,
		      LLONG_MIN);
	return 0;
}

TEST_DEFINE_POINT(strtox_ll_overflow)
{
	tap->description = "strtox_ll rejects values above LLONG_MAX";

	expect_error(long long, strtox_ll, "9223372036854775808", 10, ERANGE);
	return 0;
}

TEST_DEFINE_POINT(strtox_ll_underflow)
{
	tap->description = "strtox_ll rejects values below LLONG_MIN";

	expect_error(long long, strtox_ll, "-9223372036854775809", 10, ERANGE);
	return 0;
}

TEST_DEFINE_POINT(strtox_native_unsigned)
{
	tap->description = "strtox_ul and strtox_u parse unsigned integers";

	expect_unsigned(unsigned long, strtox_ul, "0x2a", 0, 42ul);
	expect_unsigned(unsigned int, strtox_u, "052", 0, 42u);
	return 0;
}

TEST_DEFINE_POINT(strtox_native_signed)
{
	tap->description = "strtox_l and strtox_s parse signed integers";

	expect_signed(long, strtox_l, "-42", 10, -42l);
	expect_signed(int, strtox_s, "2a", 16, 42);
	return 0;
}

TEST_DEFINE_POINT(strtox_fixed_unsigned_max)
{
	tap->description = "fixed-width unsigned conversions accept max values";

	expect_unsigned(uint64_t, strtox_u64, "18446744073709551615", 10,
			UINT64_MAX);
	expect_unsigned(uint32_t, strtox_u32, "4294967295", 10, UINT32_MAX);
	expect_unsigned(uint16_t, strtox_u16, "65535", 10, UINT16_MAX);
	expect_unsigned(uint8_t, strtox_u8, "255", 10, UINT8_MAX);
	return 0;
}

TEST_DEFINE_POINT(strtox_fixed_unsigned_overflow)
{
	tap->description = "fixed-width unsigned conversions reject overflow";

	expect_error(uint64_t, strtox_u64, "18446744073709551616", 10, ERANGE);
	expect_error(uint32_t, strtox_u32, "4294967296", 10, ERANGE);
	expect_error(uint16_t, strtox_u16, "65536", 10, ERANGE);
	expect_error(uint8_t, strtox_u8, "256", 10, ERANGE);
	return 0;
}

TEST_DEFINE_POINT(strtox_fixed_signed_max)
{
	tap->description = "fixed-width signed conversions accept max values";

	expect_signed(int64_t, strtox_s64, "9223372036854775807", 10,
		      INT64_MAX);
	expect_signed(int32_t, strtox_s32, "2147483647", 10, INT32_MAX);
	expect_signed(int16_t, strtox_s16, "32767", 10, INT16_MAX);
	expect_signed(int8_t, strtox_s8, "127", 10, INT8_MAX);
	return 0;
}

TEST_DEFINE_POINT(strtox_fixed_signed_min)
{
	tap->description = "fixed-width signed conversions accept min values";

	expect_signed(int64_t, strtox_s64, "-9223372036854775808", 10,
		      INT64_MIN);
	expect_signed(int32_t, strtox_s32, "-2147483648", 10, INT32_MIN);
	expect_signed(int16_t, strtox_s16, "-32768", 10, INT16_MIN);
	expect_signed(int8_t, strtox_s8, "-128", 10, INT8_MIN);
	return 0;
}

TEST_DEFINE_POINT(strtox_fixed_signed_overflow)
{
	tap->description = "fixed-width signed conversions reject overflow";

	expect_error(int64_t, strtox_s64, "9223372036854775808", 10, ERANGE);
	expect_error(int32_t, strtox_s32, "2147483648", 10, ERANGE);
	expect_error(int16_t, strtox_s16, "32768", 10, ERANGE);
	expect_error(int8_t, strtox_s8, "128", 10, ERANGE);
	return 0;
}

TEST_DEFINE_POINT(strtox_fixed_signed_underflow)
{
	tap->description = "fixed-width signed conversions reject underflow";

	expect_error(int64_t, strtox_s64, "-9223372036854775809", 10, ERANGE);
	expect_error(int32_t, strtox_s32, "-2147483649", 10, ERANGE);
	expect_error(int16_t, strtox_s16, "-32769", 10, ERANGE);
	expect_error(int8_t, strtox_s8, "-129", 10, ERANGE);
	return 0;
}
