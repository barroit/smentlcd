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

TEST_DEFINE_POINT(strxtoull_parse)
{
	tap->description = "strxtoull parses explicit and auto-detected bases";

	expect_unsigned(unsigned long long, strxtoull, "42", 0, 42ull);
	expect_unsigned(unsigned long long, strxtoull, "052", 0, 42ull);
	expect_unsigned(unsigned long long, strxtoull, "0x2a", 0, 42ull);
	expect_unsigned(unsigned long long, strxtoull, "+0x2a", 0, 42ull);
	expect_unsigned(unsigned long long, strxtoull, "101010", 2, 42ull);
	expect_unsigned(unsigned long long, strxtoull, "2a", 16, 42ull);
	return 0;
}

TEST_DEFINE_POINT(strxtoull_invalid)
{
	tap->description = "strxtoull rejects invalid input";

	expect_error(unsigned long long, strxtoull, "", 0, EINVAL);
	expect_error(unsigned long long, strxtoull, "+", 0, EINVAL);
	expect_error(unsigned long long, strxtoull, "0x", 0, EINVAL);
	expect_error(unsigned long long, strxtoull, "08", 0, EINVAL);
	expect_error(unsigned long long, strxtoull, "12x", 10, EINVAL);
	expect_error(unsigned long long, strxtoull, " 12", 10, EINVAL);
	expect_error(unsigned long long, strxtoull, "12 ", 10, EINVAL);
	return 0;
}

TEST_DEFINE_POINT(strxtoull_max)
{
	tap->description = "strxtoull accepts ULLONG_MAX";

	expect_unsigned(unsigned long long, strxtoull,
			"18446744073709551615", 10, ULLONG_MAX);
	return 0;
}

TEST_DEFINE_POINT(strxtoull_overflow)
{
	tap->description = "strxtoull rejects values above ULLONG_MAX";

	expect_error(unsigned long long, strxtoull,
		     "18446744073709551616", 10, ERANGE);
	expect_error(unsigned long long, strxtoull,
		     "4000000000000", 36, ERANGE);
	return 0;
}

TEST_DEFINE_POINT(strxto_unsigned_negative)
{
	tap->description = "unsigned conversions wrap negative inputs";

	expect_unsigned(unsigned long long, strxtoull, "-1", 10, ULLONG_MAX);
	expect_unsigned(unsigned long long, strxtoull, "-42", 10,
			ULLONG_MAX - 41);
	expect_unsigned(uint64_t, strxtou64, "-1", 10, UINT64_MAX);
	expect_unsigned(unsigned long, strxtoul, "-1", 10, ULONG_MAX);
	expect_unsigned(unsigned long, strxtoul, "-42", 10, ULONG_MAX - 41);
	expect_unsigned(unsigned int, strxtou, "-1", 10, UINT_MAX);
	expect_unsigned(unsigned int, strxtou, "-42", 10, UINT_MAX - 41);
	expect_unsigned(uint32_t, strxtou32, "-1", 10, UINT32_MAX);
	expect_unsigned(uint32_t, strxtou32, "-42", 10, UINT32_MAX - 41);
	expect_unsigned(uint16_t, strxtou16, "-1", 10, UINT16_MAX);
	expect_unsigned(uint16_t, strxtou16, "-42", 10, UINT16_MAX - 41);
	expect_unsigned(uint8_t, strxtou8, "-1", 10, UINT8_MAX);
	expect_unsigned(uint8_t, strxtou8, "-42", 10, UINT8_MAX - 41);
	return 0;
}

TEST_DEFINE_POINT(strxto_unsigned_negative_overflow)
{
	tap->description = "unsigned conversions reject out-of-range negatives";

	expect_error(uint32_t, strxtou32, "-4294967296", 10, ERANGE);
	expect_error(uint16_t, strxtou16, "-65536", 10, ERANGE);
	expect_error(uint8_t, strxtou8, "-256", 10, ERANGE);
	return 0;
}

TEST_DEFINE_POINT(strxtoll_parse)
{
	tap->description = "strxtoll parses signed decimal and hex input";

	expect_signed(long long, strxtoll, "42", 0, 42ll);
	expect_signed(long long, strxtoll, "+42", 0, 42ll);
	expect_signed(long long, strxtoll, "-42", 0, -42ll);
	expect_signed(long long, strxtoll, "-0x2a", 0, -42ll);
	return 0;
}

TEST_DEFINE_POINT(strxtoll_max)
{
	tap->description = "strxtoll accepts LLONG_MAX";

	expect_signed(long long, strxtoll, "9223372036854775807", 10,
		      LLONG_MAX);
	return 0;
}

TEST_DEFINE_POINT(strxtoll_min)
{
	tap->description = "strxtoll accepts LLONG_MIN";

	expect_signed(long long, strxtoll, "-9223372036854775808", 10,
		      LLONG_MIN);
	return 0;
}

TEST_DEFINE_POINT(strxtoll_overflow)
{
	tap->description = "strxtoll rejects values above LLONG_MAX";

	expect_error(long long, strxtoll, "9223372036854775808", 10, ERANGE);
	return 0;
}

TEST_DEFINE_POINT(strxtoll_underflow)
{
	tap->description = "strxtoll rejects values below LLONG_MIN";

	expect_error(long long, strxtoll, "-9223372036854775809", 10, ERANGE);
	return 0;
}

TEST_DEFINE_POINT(strxto_native_unsigned)
{
	tap->description = "strxtoul and strxtou parse unsigned integers";

	expect_unsigned(unsigned long, strxtoul, "0x2a", 0, 42ul);
	expect_unsigned(unsigned int, strxtou, "052", 0, 42u);
	return 0;
}

TEST_DEFINE_POINT(strxto_native_signed)
{
	tap->description = "strxtol and strxtos parse signed integers";

	expect_signed(long, strxtol, "-42", 10, -42l);
	expect_signed(int, strxtos, "2a", 16, 42);
	return 0;
}

TEST_DEFINE_POINT(strxto_fixed_unsigned_max)
{
	tap->description = "fixed-width unsigned conversions accept max values";

	expect_unsigned(uint64_t, strxtou64, "18446744073709551615", 10,
			UINT64_MAX);
	expect_unsigned(uint32_t, strxtou32, "4294967295", 10, UINT32_MAX);
	expect_unsigned(uint16_t, strxtou16, "65535", 10, UINT16_MAX);
	expect_unsigned(uint8_t, strxtou8, "255", 10, UINT8_MAX);
	return 0;
}

TEST_DEFINE_POINT(strxto_fixed_unsigned_overflow)
{
	tap->description = "fixed-width unsigned conversions reject overflow";

	expect_error(uint64_t, strxtou64, "18446744073709551616", 10, ERANGE);
	expect_error(uint32_t, strxtou32, "4294967296", 10, ERANGE);
	expect_error(uint16_t, strxtou16, "65536", 10, ERANGE);
	expect_error(uint8_t, strxtou8, "256", 10, ERANGE);
	return 0;
}

TEST_DEFINE_POINT(strxto_fixed_signed_max)
{
	tap->description = "fixed-width signed conversions accept max values";

	expect_signed(int64_t, strxtos64, "9223372036854775807", 10, INT64_MAX);
	expect_signed(int32_t, strxtos32, "2147483647", 10, INT32_MAX);
	expect_signed(int16_t, strxtos16, "32767", 10, INT16_MAX);
	expect_signed(int8_t, strxtos8, "127", 10, INT8_MAX);
	return 0;
}

TEST_DEFINE_POINT(strxto_fixed_signed_min)
{
	tap->description = "fixed-width signed conversions accept min values";

	expect_signed(int64_t, strxtos64, "-9223372036854775808", 10,
		      INT64_MIN);
	expect_signed(int32_t, strxtos32, "-2147483648", 10, INT32_MIN);
	expect_signed(int16_t, strxtos16, "-32768", 10, INT16_MIN);
	expect_signed(int8_t, strxtos8, "-128", 10, INT8_MIN);
	return 0;
}

TEST_DEFINE_POINT(strxto_fixed_signed_overflow)
{
	tap->description = "fixed-width signed conversions reject overflow";

	expect_error(int64_t, strxtos64, "9223372036854775808", 10, ERANGE);
	expect_error(int32_t, strxtos32, "2147483648", 10, ERANGE);
	expect_error(int16_t, strxtos16, "32768", 10, ERANGE);
	expect_error(int8_t, strxtos8, "128", 10, ERANGE);
	return 0;
}

TEST_DEFINE_POINT(strxto_fixed_signed_underflow)
{
	tap->description = "fixed-width signed conversions reject underflow";

	expect_error(int64_t, strxtos64, "-9223372036854775809", 10, ERANGE);
	expect_error(int32_t, strxtos32, "-2147483649", 10, ERANGE);
	expect_error(int16_t, strxtos16, "-32769", 10, ERANGE);
	expect_error(int8_t, strxtos8, "-129", 10, ERANGE);
	return 0;
}
