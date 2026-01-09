/*
 * Y2K38 (2038 Timestamp Overflow) Tests for wpa_supplicant
 * Copyright (c) 2024, SONiC Project
 *
 * This software may be distributed under the terms of the BSD license.
 * See README for more details.
 *
 * These tests verify that os_time_t is 64-bit and can handle timestamps
 * beyond the Y2K38 boundary (January 19, 2038 03:14:07 UTC).
 */

#include <stdio.h>
#include <stdint.h>
#include <assert.h>
#include <string.h>
#include <inttypes.h>

#include "utils/os.h"

#define Y2K38_BOUNDARY 2147483647LL      /* 2038-01-19 03:14:07 UTC */
#define YEAR_2040      2208988800LL      /* 2040-01-01 00:00:00 UTC */
#define YEAR_2050      2524608000LL      /* 2050-01-01 00:00:00 UTC */
#define YEAR_2100      4102444800LL      /* 2100-01-01 00:00:00 UTC */

static int tests_run = 0;
static int tests_passed = 0;

#define TEST_ASSERT(cond, msg) do { \
	tests_run++; \
	if (!(cond)) { \
		printf("FAIL: %s\n", msg); \
	} else { \
		printf("PASS: %s\n", msg); \
		tests_passed++; \
	} \
} while (0)

/*
 * Test that os_time_t is at least 64-bit
 */
static void test_os_time_t_size(void)
{
	printf("\n=== Test: os_time_t size ===\n");
	TEST_ASSERT(sizeof(os_time_t) >= 8,
		    "os_time_t should be at least 64-bit (8 bytes)");
	printf("sizeof(os_time_t) = %zu bytes\n", sizeof(os_time_t));
}

/*
 * Test that os_time_t can store values beyond 32-bit max
 */
static void test_os_time_t_range(void)
{
	os_time_t t;

	printf("\n=== Test: os_time_t range ===\n");

	/* Test Y2K38 boundary */
	t = Y2K38_BOUNDARY;
	TEST_ASSERT(t == 2147483647LL,
		    "os_time_t can store Y2K38 boundary value");

	/* Test one second past Y2K38 boundary */
	t = Y2K38_BOUNDARY + 1;
	TEST_ASSERT(t == 2147483648LL,
		    "os_time_t can store value past Y2K38 boundary");

	/* Test year 2040 */
	t = YEAR_2040;
	TEST_ASSERT(t == 2208988800LL,
		    "os_time_t can store year 2040 timestamp");

	/* Test year 2050 */
	t = YEAR_2050;
	TEST_ASSERT(t == 2524608000LL,
		    "os_time_t can store year 2050 timestamp");

	/* Test year 2100 */
	t = YEAR_2100;
	TEST_ASSERT(t == 4102444800LL,
		    "os_time_t can store year 2100 timestamp");
}

/*
 * Test arithmetic operations on os_time_t
 */
static void test_os_time_t_arithmetic(void)
{
	os_time_t t1, t2, diff, sum;

	printf("\n=== Test: os_time_t arithmetic ===\n");

	/* Test subtraction across Y2K38 boundary */
	t1 = Y2K38_BOUNDARY + 1000000;
	t2 = Y2K38_BOUNDARY - 1000000;
	diff = t1 - t2;
	TEST_ASSERT(diff == 2000000,
		    "Subtraction across Y2K38 boundary works correctly");

	/* Test addition beyond 32-bit max */
	t1 = Y2K38_BOUNDARY;
	sum = t1 + 1000000000LL;
	TEST_ASSERT(sum == 3147483647LL,
		    "Addition beyond 32-bit max works correctly");

	/* Test large timestamp differences */
	t1 = YEAR_2100;
	t2 = YEAR_2040;
	diff = t1 - t2;
	TEST_ASSERT(diff == (YEAR_2100 - YEAR_2040),
		    "Large timestamp differences calculated correctly");
}

/*
 * Test struct os_time with 64-bit values
 */
static void test_os_time_struct(void)
{
	struct os_time t1, t2, res;

	printf("\n=== Test: struct os_time operations ===\n");

	/* Test os_time_before with future timestamps */
	t1.sec = YEAR_2040;
	t1.usec = 0;
	t2.sec = YEAR_2050;
	t2.usec = 0;
	TEST_ASSERT(os_time_before(&t1, &t2) == 1,
		    "os_time_before works with future timestamps");

	/* Test os_time_sub with future timestamps */
	t1.sec = YEAR_2050;
	t1.usec = 500000;
	t2.sec = YEAR_2040;
	t2.usec = 300000;
	os_time_sub(&t1, &t2, &res);
	TEST_ASSERT(res.sec == (YEAR_2050 - YEAR_2040) && res.usec == 200000,
		    "os_time_sub works with future timestamps");
}

/*
 * Test struct os_reltime with 64-bit values
 */
static void test_os_reltime_struct(void)
{
	struct os_reltime t1, t2, res;

	printf("\n=== Test: struct os_reltime operations ===\n");

	/* Test os_reltime_before with large values */
	t1.sec = Y2K38_BOUNDARY;
	t1.usec = 0;
	t2.sec = Y2K38_BOUNDARY + 1;
	t2.usec = 0;
	TEST_ASSERT(os_reltime_before(&t1, &t2) == 1,
		    "os_reltime_before works at Y2K38 boundary");

	/* Test os_reltime_sub with large values */
	t1.sec = YEAR_2040;
	t1.usec = 999999;
	t2.sec = Y2K38_BOUNDARY;
	t2.usec = 500000;
	os_reltime_sub(&t1, &t2, &res);
	TEST_ASSERT(res.sec > 0,
		    "os_reltime_sub works across Y2K38 boundary");
}

/*
 * Test os_reltime_expired with future timestamps
 */
static void test_os_reltime_expired(void)
{
	struct os_reltime now, ts;
	os_time_t timeout;

	printf("\n=== Test: os_reltime_expired ===\n");

	/* Simulate a timestamp check in year 2040 */
	now.sec = YEAR_2040 + 100;
	now.usec = 0;
	ts.sec = YEAR_2040;
	ts.usec = 0;
	timeout = 50;

	TEST_ASSERT(os_reltime_expired(&now, &ts, timeout) == 1,
		    "os_reltime_expired works with year 2040 timestamps (expired)");

	timeout = 200;
	TEST_ASSERT(os_reltime_expired(&now, &ts, timeout) == 0,
		    "os_reltime_expired works with year 2040 timestamps (not expired)");
}

/*
 * Test os_mktime with dates beyond 2038
 */
static void test_os_mktime_future(void)
{
	os_time_t t;
	int ret;

	printf("\n=== Test: os_mktime with future dates ===\n");

	/* Test Y2K38 boundary date */
	ret = os_mktime(2038, 1, 19, 3, 14, 7, &t);
	if (ret == 0) {
		TEST_ASSERT(t == Y2K38_BOUNDARY,
			    "os_mktime handles Y2K38 boundary date");
	} else {
		printf("SKIP: os_mktime not available or failed\n");
		tests_run++;
	}

	/* Test one second past Y2K38 */
	ret = os_mktime(2038, 1, 19, 3, 14, 8, &t);
	if (ret == 0) {
		TEST_ASSERT(t == Y2K38_BOUNDARY + 1,
			    "os_mktime handles date past Y2K38 boundary");
	} else {
		printf("SKIP: os_mktime not available or failed\n");
		tests_run++;
	}

	/* Test year 2040 */
	ret = os_mktime(2040, 1, 1, 0, 0, 0, &t);
	if (ret == 0) {
		TEST_ASSERT(t == YEAR_2040,
			    "os_mktime handles year 2040");
	} else {
		printf("SKIP: os_mktime not available or failed\n");
		tests_run++;
	}
}

/*
 * Test os_gmtime with timestamps beyond 2038
 */
static void test_os_gmtime_future(void)
{
	struct os_tm tm;
	int ret;

	printf("\n=== Test: os_gmtime with future timestamps ===\n");

	/* Test Y2K38 boundary */
	ret = os_gmtime(Y2K38_BOUNDARY, &tm);
	if (ret == 0) {
		TEST_ASSERT(tm.year == 2038 && tm.month == 1 && tm.day == 19,
			    "os_gmtime handles Y2K38 boundary");
	} else {
		printf("SKIP: os_gmtime not available or failed\n");
		tests_run++;
	}

	/* Test year 2040 */
	ret = os_gmtime(YEAR_2040, &tm);
	if (ret == 0) {
		TEST_ASSERT(tm.year == 2040 && tm.month == 1 && tm.day == 1,
			    "os_gmtime handles year 2040");
	} else {
		printf("SKIP: os_gmtime not available or failed\n");
		tests_run++;
	}
}

int main(int argc, char *argv[])
{
	printf("========================================\n");
	printf("Y2K38 Tests for wpa_supplicant\n");
	printf("========================================\n");

	test_os_time_t_size();
	test_os_time_t_range();
	test_os_time_t_arithmetic();
	test_os_time_struct();
	test_os_reltime_struct();
	test_os_reltime_expired();
	test_os_mktime_future();
	test_os_gmtime_future();

	printf("\n========================================\n");
	printf("Results: %d/%d tests passed\n", tests_passed, tests_run);
	printf("========================================\n");

	return (tests_passed == tests_run) ? 0 : 1;
}
