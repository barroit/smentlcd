// SPDX-License-Identifier: GPL-3.0-or-later
/*
 * Copyright 2026 Jiamu Sun <39@barroit.sh>
 */

#include "test.h"

#include <stdlib.h>
#include <string.h>

void test_free(void *p)
{
	void *ptr;

	/* The cleanup argument can point to different pointer types. */
	memcpy(&ptr, p, sizeof(ptr));
	free(ptr);
}
