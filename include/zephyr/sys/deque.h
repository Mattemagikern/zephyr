/*
 * SPDX-FileCopyrightText: Copyright The Zephyr Project Contributors
 * SPDX-License-Identifier: Apache-2.0
 */

/**
 * @file
 * @brief Header-file for fixed size double-ended queue
 * @ingroup sys_deque_apis
 */

#ifndef ZEPHYR_INCLUDE_SYS_DEQUE_H_
#define ZEPHYR_INCLUDE_SYS_DEQUE_H_

#include <errno.h>

#include <zephyr/sys/util.h>
#include <zephyr/sys/zassert.h>
#include <zephyr/linker/section_tags.h>

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @defgroup sys_deque_apis Deque
 * @ingroup datastructure_apis
 * @brief Fixed size double-ended queue
 *
 * Elements of a fixed size are copied in and out of a user provided buffer
 * at either end in O(1) time. The API provides no concurrency control.
 *
 * @{
 */

/**
 * @brief Double-ended queue
 */
struct sys_deque {
	/** @cond INTERNAL_HIDDEN */
	uint8_t *buf;
	uint16_t head;
	uint16_t count;
	uint16_t capacity;
	uint16_t elem_size;
	/** @endcond */
};

/** @cond INTERNAL_HIDDEN */

#define Z_SYS_DEQUE_DEFINE(scope, name, _elem_size, _capacity)                                  \
	BUILD_ASSERT(((_elem_size) > 0) && ((_elem_size) <= UINT16_MAX));                       \
	BUILD_ASSERT(((_capacity) > 0) && ((_capacity) <= UINT16_MAX));                         \
	static uint8_t __noinit CONCAT(_sys_deque_buf_, name)[(_elem_size) * (_capacity)];      \
	scope struct sys_deque name =                                                           \
		SYS_DEQUE_INITIALIZER(CONCAT(_sys_deque_buf_, name), _elem_size, _capacity)

static inline uint8_t *z_sys_deque_slot(const struct sys_deque *dq, uint16_t idx)
{
	uint32_t pos = (uint32_t)dq->head + idx;

	if (pos >= dq->capacity) {
		pos -= dq->capacity;
	}

	return &dq->buf[(size_t)pos * dq->elem_size];
}

/** @endcond */

/**
 * @brief Static initializer for a deque using an existing buffer.
 *
 * @param _buf Backing buffer of @p _elem_size * @p _capacity bytes.
 * @param _elem_size Size of each element in bytes.
 * @param _capacity Maximum number of elements.
 */
#define SYS_DEQUE_INITIALIZER(_buf, _elem_size, _capacity)                                      \
	{                                                                                       \
		.buf = (uint8_t *)(_buf),                                                       \
		.capacity = (_capacity),                                                        \
		.elem_size = (_elem_size),                                                      \
	}

/**
 * @brief Define and initialize a deque.
 *
 * @param name Name of the deque instance.
 * @param elem_size Size of each element in bytes.
 * @param capacity Maximum number of elements.
 */
#define SYS_DEQUE_DEFINE(name, elem_size, capacity)                                             \
	Z_SYS_DEQUE_DEFINE(, name, elem_size, capacity)

/**
 * @brief Define and initialize a deque in a private (static) scope.
 *
 * @param name Name of the deque instance.
 * @param elem_size Size of each element in bytes.
 * @param capacity Maximum number of elements.
 */
#define SYS_DEQUE_DEFINE_STATIC(name, elem_size, capacity)                                      \
	Z_SYS_DEQUE_DEFINE(static, name, elem_size, capacity)

/**
 * @brief Initialize a deque.
 *
 * @param dq Address of the deque.
 * @param buf Backing buffer.
 * @param buf_size Size of the backing buffer in bytes, a multiple of @p elem_size.
 * @param elem_size Size of each element in bytes.
 */
static inline void sys_deque_init(struct sys_deque *dq, uint8_t *buf, size_t buf_size,
		uint16_t elem_size)
{
	ZASSERT_IN(DEFAULT, dq != NULL);
	ZASSERT_IN(DEFAULT, buf != NULL);
	ZASSERT_IN(DEFAULT, elem_size > 0U);
	ZASSERT_IN(DEFAULT, buf_size % elem_size == 0U);
	ZASSERT_IN(DEFAULT, (buf_size / elem_size > 0U) && (buf_size / elem_size <= UINT16_MAX));

	dq->buf = buf;
	dq->head = 0U;
	dq->count = 0U;
	dq->capacity = buf_size / elem_size;
	dq->elem_size = elem_size;
}

/**
 * @brief Remove all elements from a deque.
 *
 * @param dq Address of the deque.
 */
static inline void sys_deque_reset(struct sys_deque *dq)
{
	dq->head = 0U;
	dq->count = 0U;
}

/**
 * @brief Get the number of elements stored in a deque.
 *
 * @param dq Address of the deque.
 *
 * @return Number of stored elements.
 */
static inline uint16_t sys_deque_size(const struct sys_deque *dq)
{
	return dq->count;
}

/**
 * @brief Get the maximum number of elements a deque can hold.
 *
 * @param dq Address of the deque.
 *
 * @return Capacity in number of elements.
 */
static inline uint16_t sys_deque_capacity(const struct sys_deque *dq)
{
	return dq->capacity;
}

/**
 * @brief Determine if a deque is empty.
 *
 * @param dq Address of the deque.
 *
 * @return true if the deque is empty, else false.
 */
static inline bool sys_deque_is_empty(const struct sys_deque *dq)
{
	return dq->count == 0U;
}

/**
 * @brief Determine if a deque is full.
 *
 * @param dq Address of the deque.
 *
 * @return true if the deque is full, else false.
 */
static inline bool sys_deque_is_full(const struct sys_deque *dq)
{
	return dq->count == dq->capacity;
}

/**
 * @brief Copy the front element of a deque without removing it.
 *
 * @param dq Address of the deque.
 * @param elem Destination for the element.
 *
 * @retval 0 Element copied.
 * @retval -ENOENT Deque is empty.
 */
static inline int sys_deque_peek_front(const struct sys_deque *dq, void *elem)
{
	ZASSERT_IN(DEFAULT, elem != NULL);

	if (dq->count == 0U) {
		return -ENOENT;
	}

	memcpy(elem, z_sys_deque_slot(dq, 0U), dq->elem_size);
	return 0;
}

/**
 * @brief Copy the back element of a deque without removing it.
 *
 * @param dq Address of the deque.
 * @param elem Destination for the element.
 *
 * @retval 0 Element copied.
 * @retval -ENOENT Deque is empty.
 */
static inline int sys_deque_peek_back(const struct sys_deque *dq, void *elem)
{
	ZASSERT_IN(DEFAULT, elem != NULL);

	if (dq->count == 0U) {
		return -ENOENT;
	}

	memcpy(elem, z_sys_deque_slot(dq, dq->count - 1U), dq->elem_size);
	return 0;
}

/**
 * @brief Add an element to the front of a deque.
 *
 * @param dq Address of the deque.
 * @param elem Element to copy in.
 *
 * @retval 0 Element added.
 * @retval -ENOSPC Deque is full.
 */
static inline int sys_deque_push_front(struct sys_deque *dq, const void *elem)
{
	ZASSERT_IN(DEFAULT, elem != NULL);

	if (dq->count == dq->capacity) {
		return -ENOSPC;
	}

	dq->head = (dq->head == 0U) ? (dq->capacity - 1U) : (dq->head - 1U);
	dq->count++;
	memcpy(z_sys_deque_slot(dq, 0U), elem, dq->elem_size);
	return 0;
}

/**
 * @brief Add an element to the back of a deque.
 *
 * @param dq Address of the deque.
 * @param elem Element to copy in.
 *
 * @retval 0 Element added.
 * @retval -ENOSPC Deque is full.
 */
static inline int sys_deque_push_back(struct sys_deque *dq, const void *elem)
{
	ZASSERT_IN(DEFAULT, elem != NULL);

	if (dq->count == dq->capacity) {
		return -ENOSPC;
	}

	dq->count++;
	memcpy(z_sys_deque_slot(dq, dq->count - 1U), elem, dq->elem_size);
	return 0;
}

/**
 * @brief Remove an element from the front of a deque.
 *
 * @param dq Address of the deque.
 * @param elem Destination for the removed element.
 *
 * @retval 0 Element removed.
 * @retval -ENOENT Deque is empty.
 */
static inline int sys_deque_pop_front(struct sys_deque *dq, void *elem)
{
	int ret;

	ret = sys_deque_peek_front(dq, elem);
	if (ret == 0) {
		dq->head = (dq->head == (dq->capacity - 1U)) ? 0U : (dq->head + 1U);
		dq->count--;
	}

	return ret;
}

/**
 * @brief Remove an element from the back of a deque.
 *
 * @param dq Address of the deque.
 * @param elem Destination for the removed element.
 *
 * @retval 0 Element removed.
 * @retval -ENOENT Deque is empty.
 */
static inline int sys_deque_pop_back(struct sys_deque *dq, void *elem)
{
	int ret;

	ret = sys_deque_peek_back(dq, elem);
	if (ret == 0) {
		dq->count--;
	}

	return ret;
}

/**
 * @}
 */

#ifdef __cplusplus
}
#endif

#endif /* ZEPHYR_INCLUDE_SYS_DEQUE_H_ */
