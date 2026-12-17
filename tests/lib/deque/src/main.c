/*
 * SPDX-FileCopyrightText: Copyright The Zephyr Project Contributors
 * SPDX-License-Identifier: Apache-2.0
 */

#include <zephyr/ztest.h>
#include <zephyr/sys/deque.h>

struct element {
	uint32_t id;
	uint8_t data[6];
};

SYS_DEQUE_DEFINE(test_deque_global, sizeof(struct element), 4);

static struct element mkelement(uint32_t id)
{
	struct element e = {.id = id};

	(void)memset(e.data, (int)(id & 0xFFU), sizeof(e.data));

	return e;
}

static void check_element(const struct element *e, uint32_t id)
{
	struct element expected = mkelement(id);

	zassert_not_null(e);
	zassert_mem_equal(e, &expected, sizeof(expected), "unexpected element, wanted %u",
			  (unsigned int)id);
}

ZTEST(sys_deque, test_init)
{
	struct element buf[5];
	struct sys_deque dq;
	struct element e;

	sys_deque_init(&dq, (uint8_t *)buf, sizeof(buf), sizeof(buf[0]));

	zassert_equal(sys_deque_capacity(&dq), ARRAY_SIZE(buf));
	zassert_equal(sys_deque_size(&dq), 0U);
	zassert_true(sys_deque_is_empty(&dq));
	zassert_false(sys_deque_is_full(&dq));
	zassert_equal(sys_deque_peek_front(&dq, &e), -ENOENT);
	zassert_equal(sys_deque_peek_back(&dq, &e), -ENOENT);
}

ZTEST(sys_deque, test_define)
{
	SYS_DEQUE_DEFINE_STATIC(local_deque, sizeof(uint16_t), 3);

	zassert_equal(sys_deque_capacity(&test_deque_global), 4U);
	zassert_true(sys_deque_is_empty(&test_deque_global));
	zassert_equal(sys_deque_capacity(&local_deque), 3U);
	zassert_true(sys_deque_is_empty(&local_deque));
}

ZTEST(sys_deque, test_push_back_pop_front)
{
	struct element buf[4];
	struct sys_deque dq;
	struct element e;

	sys_deque_init(&dq, (uint8_t *)buf, sizeof(buf), sizeof(buf[0]));

	for (uint32_t i = 0U; i < ARRAY_SIZE(buf); i++) {
		e = mkelement(i);
		zassert_ok(sys_deque_push_back(&dq, &e));
		zassert_equal(sys_deque_size(&dq), i + 1U);
	}

	for (uint32_t i = 0U; i < ARRAY_SIZE(buf); i++) {
		zassert_ok(sys_deque_pop_front(&dq, &e));
		check_element(&e, i);
	}

	zassert_true(sys_deque_is_empty(&dq));
	zassert_equal(sys_deque_pop_front(&dq, &e), -ENOENT);
}

ZTEST(sys_deque, test_push_front_pop_back)
{
	struct element buf[4];
	struct sys_deque dq;
	struct element e;

	sys_deque_init(&dq, (uint8_t *)buf, sizeof(buf), sizeof(buf[0]));

	for (uint32_t i = 0U; i < ARRAY_SIZE(buf); i++) {
		e = mkelement(i);
		zassert_ok(sys_deque_push_front(&dq, &e));
	}

	for (uint32_t i = 0U; i < ARRAY_SIZE(buf); i++) {
		zassert_ok(sys_deque_pop_back(&dq, &e));
		check_element(&e, i);
	}

	zassert_true(sys_deque_is_empty(&dq));
	zassert_equal(sys_deque_pop_back(&dq, &e), -ENOENT);
}

ZTEST(sys_deque, test_stack_order)
{
	struct element buf[4];
	struct sys_deque dq;
	struct element e;

	sys_deque_init(&dq, (uint8_t *)buf, sizeof(buf), sizeof(buf[0]));

	for (uint32_t i = 0U; i < ARRAY_SIZE(buf); i++) {
		e = mkelement(i);
		zassert_ok(sys_deque_push_front(&dq, &e));
	}

	for (uint32_t i = ARRAY_SIZE(buf); i > 0U; i--) {
		zassert_ok(sys_deque_pop_front(&dq, &e));
		check_element(&e, i - 1U);
	}

	for (uint32_t i = 0U; i < ARRAY_SIZE(buf); i++) {
		e = mkelement(i);
		zassert_ok(sys_deque_push_back(&dq, &e));
	}

	for (uint32_t i = ARRAY_SIZE(buf); i > 0U; i--) {
		zassert_ok(sys_deque_pop_back(&dq, &e));
		check_element(&e, i - 1U);
	}
}

ZTEST(sys_deque, test_full)
{
	struct element buf[3];
	struct sys_deque dq;
	struct element e;

	sys_deque_init(&dq, (uint8_t *)buf, sizeof(buf), sizeof(buf[0]));

	for (uint32_t i = 0U; i < ARRAY_SIZE(buf); i++) {
		e = mkelement(i);
		zassert_ok(sys_deque_push_back(&dq, &e));
	}

	zassert_true(sys_deque_is_full(&dq));

	e = mkelement(100U);
	zassert_equal(sys_deque_push_back(&dq, &e), -ENOSPC);
	zassert_equal(sys_deque_push_front(&dq, &e), -ENOSPC);
	zassert_equal(sys_deque_size(&dq), ARRAY_SIZE(buf));

	for (uint32_t i = 0U; i < ARRAY_SIZE(buf); i++) {
		zassert_ok(sys_deque_pop_front(&dq, &e));
		check_element(&e, i);
	}
}

ZTEST(sys_deque, test_mixed_wraparound)
{
	struct element buf[4];
	struct sys_deque dq;
	struct element e;

	sys_deque_init(&dq, (uint8_t *)buf, sizeof(buf), sizeof(buf[0]));

	for (uint32_t round = 0U; round < 10U; round++) {
		uint32_t base = round * 10U;

		e = mkelement(base + 1U);
		zassert_ok(sys_deque_push_back(&dq, &e));
		e = mkelement(base + 2U);
		zassert_ok(sys_deque_push_back(&dq, &e));
		e = mkelement(base);
		zassert_ok(sys_deque_push_front(&dq, &e));

		zassert_ok(sys_deque_peek_front(&dq, &e));
		check_element(&e, base);
		zassert_ok(sys_deque_peek_back(&dq, &e));
		check_element(&e, base + 2U);

		zassert_ok(sys_deque_pop_back(&dq, &e));
		check_element(&e, base + 2U);
		zassert_ok(sys_deque_pop_front(&dq, &e));
		check_element(&e, base);
		zassert_ok(sys_deque_pop_front(&dq, &e));
		check_element(&e, base + 1U);

		zassert_true(sys_deque_is_empty(&dq));
	}
}

ZTEST(sys_deque, test_capacity_one)
{
	struct element buf[1];
	struct sys_deque dq;
	struct element e;

	sys_deque_init(&dq, (uint8_t *)buf, sizeof(buf), sizeof(buf[0]));

	for (uint32_t i = 0U; i < 3U; i++) {
		e = mkelement(i);
		zassert_ok(sys_deque_push_front(&dq, &e));
		zassert_equal(sys_deque_push_back(&dq, &e), -ENOSPC);
		e = mkelement(100U);
		zassert_ok(sys_deque_peek_front(&dq, &e));
		check_element(&e, i);
		e = mkelement(100U);
		zassert_ok(sys_deque_peek_back(&dq, &e));
		check_element(&e, i);
		e = mkelement(100U);
		zassert_ok(sys_deque_pop_back(&dq, &e));
		check_element(&e, i);
		zassert_true(sys_deque_is_empty(&dq));
	}
}

ZTEST(sys_deque, test_reset)
{
	struct element buf[3];
	struct sys_deque dq;
	struct element e = mkelement(7U);

	sys_deque_init(&dq, (uint8_t *)buf, sizeof(buf), sizeof(buf[0]));

	zassert_ok(sys_deque_push_front(&dq, &e));
	zassert_ok(sys_deque_push_back(&dq, &e));
	sys_deque_reset(&dq);

	zassert_true(sys_deque_is_empty(&dq));
	zassert_equal(sys_deque_peek_front(&dq, &e), -ENOENT);
}

ZTEST_SUITE(sys_deque, NULL, NULL, NULL, NULL, NULL);
