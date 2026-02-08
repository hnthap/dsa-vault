/**
 * @file dsav_vec.h
 *
 * @brief Implementation of the Vector structure, also known as the Dynamic
 *        Array, purely using strict C90 with safety criticality in mind.
 *
 * @copyright Copyright (c) 2026 Huynh Nhan Thap. All rights reserved.
 */

#ifndef DSAV_VEC_H
#define DSAV_VEC_H

#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief Status code indicates success.
 */
#define DSAV_VEC_OK                 (0)
/**
 * @brief Status code indicates NULL pointer errors.
 */
#define DSAV_VEC_ERR_NULL           (1)
/**
 * @brief Status code indicates invalid state.
 */
#define DSAV_VEC_ERR_INVALID_STATE  (2)
/**
 * @brief Status code indicates out-of-bounds indices.
 */
#define DSAV_VEC_ERR_OUT_OF_BOUNDS  (3)
/**
 * @brief Status code indicates empty containers for operations that requires
 *        otherwise.
 */
#define DSAV_VEC_ERR_EMPTY          (4)
/**
 * @brief Status code indicates memory allocation failures.
 */
#define DSAV_VEC_ERR_NO_MEMORY      (5)
/**
 * @brief Status code indicates calculation overflow.
 */
#define DSAV_VEC_ERR_OVERFLOW       (6)

#ifndef DSAV_VEC_INITIAL_CAPACITY
/**
 * @brief Initial capacity of a vector (by number of elements, not size in
 * bytes).
 *
 * @see dsav_vec_init(), dsav_vec_shrink()
 */
#define DSAV_VEC_INITIAL_CAPACITY (4)
#endif

/**
 * @brief A generic dynamic array (vector).
 *        Store void pointers.
 * 
 * @note This structure manages the memory of the *array itself*, NOT the
 *       lifecycle of the data pointed to by `items`. The user is responsible
 *       for freeing the allocated pointers inside.
 *
 * @details A dsav_vec has three possible states:
 *  - Uninitialized (the struct exists but @ref dsav_vec_init has not been
 *    called, fields contain undefined values),
 *  - Initialized (@ref dsav_vec_init has succeeded, the vector is ready for
 *    use),
 *  - Freed (@ref dsav_vec_free has been called, the vector should not be
 *    used without calling @ref dsav_vec_init again). 
 */
typedef struct dsav_vec_s {
    void **items;       /**< Pointer to the array of void pointers */
    size_t capacity;    /**< Total allocated slots */
    size_t count;       /**< Number of slots currently used */
} dsav_vec;

/**
 * @brief Initializes the vector with default capacity.
 *
 * @details Time complexity: O(1).
 *
 * @attention Memory: Allocate `vec->items` as an array of void pointers.
 *            On allocation failure or `NULL` input, no allocation happens
 *            (strong exception guarantee).
 *
 * @pre
 * - `vec` must be non-`NULL`
 *
 * @post (On success)
 * - `vec->items` is allocated with enough slots for the default capacity
 *   @ref DSAV_VEC_INITIAL_CAPACITY
 * - `vec->count` is set to 0
 * - `vec->capacity` is set to @ref DSAV_VEC_INITIAL_CAPACITY
 *
 * @param[in,out]   vec     Pointer to the vector
 *
 * @returns @ref DSAV_VEC_OK on success,
 *          @ref DSAV_VEC_ERR_NULL if `vec` is `NULL`,
 *          @ref DSAV_VEC_ERR_OVERFLOW on calculation overflow,
 *          @ref DSAV_VEC_ERR_NO_MEMORY on allocation failures
 *
 * @see DSAV_VEC_INITIAL_CAPACITY
 */
int dsav_vec_init(dsav_vec *vec);

/**
 * @brief Frees the internal memory of the vector.
 *
 * @details Time complexity: O(1).
 *
 * @attention Memory: Frees internal memory of initialized `vec`,
 *            or ignores if `vec` is `NULL` initially.
 *            This function is not responsible for freeing memory allocated
 *            by user, the memory of which the user takes full ownership.
 *            User must free their data before calling this function to avoid
 *            memory leaks.
 *
 * @pre
 * - `vec` may be initialized or `NULL`
 *
 * @post (On success)
 * - `vec->items` is set to `NULL`
 * - `vec->capacity` and `vec->count` are set to 0
 *
 * @param[in, out]  vec     Pointer to the vector
 *
 * @returns Does not return
 */
void dsav_vec_free(dsav_vec *vec);

/**
 * @brief Appends an item to the end of the vector.
 *
 * @details Time complexity: O(1). Occasional O(n) when reallocation occurs.
 *
 * @attention Memory: May allocate if `vec->count` reaches capacity.
 *            On allocation failure, vector state is unchanged
 *            (strong exception guarantee).
 *
 * @pre
 * - `vec` must be non-`NULL` and initialized
 * - value may be any pointer value, including `NULL`
 *
 * @post (On success)
 * - Item is stored at index `vec->count`
 * - `vec->count` increments by 1
 * - `vec->capacity >= vec->count` (may trigger reallocation)
 * - Original vector contents preserved
 *
 * @param[in, out]  vec     Pointer to the vector
 * @param[in]       value   Void pointer to insert
 *
 * @returns @ref DSAV_VEC_OK on success,
 *          @ref DSAV_VEC_ERR_NULL if `vec` is `NULL`,
 *          @ref DSAV_VEC_ERR_INVALID_STATE if `vec` is invalid/uninitialized,
 *          @ref DSAV_VEC_ERR_OVERFLOW on calculation overflow
 *
 * @see dsav_vec_insert()
 */
int dsav_vec_push(dsav_vec *vec, void *value);

/**
 * @brief Removes the last element of the vector and retrieves it.
 *
 * @details Time complexity: O(1).
 *
 * @note Memory: Does not allocate. Strong exception guarantee
 *       (state unchanged on failure).
 *
 * @pre
 * - `vec` must be non-`NULL`, initialized
 * - `vec` must have at least one element
 * - `p_value` must be non-`NULL` and must point to a valid pointer
 *
 * @post (On success)
 * - The pointer, which `p_value` points to, is set to the removed element,
 *   so that user can use it and take ownership of it
 * - `vec->count` decrements by 1
 *
 * @param[in, out]  vec     Pointer to the vector
 * @param[out]      p_value Pointer to the void pointer to set
 *
 * @returns @ref DSAV_VEC_OK on success,
 *          @ref DSAV_VEC_ERR_NULL if `p_value` is `NULL` or `vec` is NULL,
 *          @ref DSAV_VEC_ERR_INVALID_STATE if `vec` is invalid/uninitialized,
 *          @ref DSAV_VEC_ERR_EMPTY if `vec` is empty
 *
 * @see dsav_vec_clear(), dsav_vec_remove()
 */
int dsav_vec_pop(dsav_vec *vec, void **p_value);

/**
 * @brief Inserts an element to a vector at a specific position (0-based
 *        index).
 *
 * @details Time complexity: O(N) amortized due to element shifting.
 *          Best case: O(1) when inserting to the end while capacity is
 *          greater than actual size.
 *
 * @attention Memory: May allocate if `vec->count` reaches capacity.
 *            On allocation failure, vector state is unchanged
 *            (strong exception guarantee).
 *
 * @pre
 * - `vec` must be non-`NULL` and initialized
 * - `value` can be any pointer value, including `NULL`
 * - `position` must be an integer between 0 and `vec->count`, inclusively
 * - If `position == vec->count`, this function behaves similar to
 *   @ref dsav_vec_push()
 *
 * @post (On success)
 * - Vector is reallocated if capacity reaches count, then every element at
 *   position `i` would be shifted to position `i + 1`, with `i >= position`
 * - New item is stored at index `position`
 * - `vec->count` increments by 1
 * - `vec->capacity >= vec->count`
 * - Original vector contents preserved
 *
 * @param[in, out]  vec         Pointer to the vector
 * @param[in]       value       Void pointer to store
 * @param[in]       position    Index to insert at (0-based)
 *
 * @returns @ref DSAV_VEC_OK on success,
 *          @ref DSAV_VEC_ERR_NULL if `vec` is `NULL`,
 *          @ref DSAV_VEC_ERR_INVALID_STATE if `vec` is invalid/uninitialized,
 *          @ref DSAV_VEC_ERR_OUT_OF_BOUNDS if `position` is out of bounds,
 *          @ref DSAV_VEC_ERR_OVERFLOW on calculation overflow
 *          @ref DSAV_VEC_ERR_NO_MEMORY on allocation failures
 *
 * @see dsav_vec_push()
 */
int dsav_vec_insert(dsav_vec *vec, void *value, size_t position);

/**
 * @brief Removes an element from the vector at a specific position (0-based
 *        index) and retrieves it.
 *
 * @details Time complexity: O(N) amortized due to element shifting.
 *          Best case: O(1) when removing from the end.
 *
 * @note Memory: Does not allocate. Strong exception guarantee
 *       (state unchanged on failure).
 *
 * @pre
 * - `vec` must be non-`NULL`, initialized
 * - `vec` must have at least one element
 * - `position` must be an integer between 0 and `vec->count - 1`, inclusively
 *
 * @post (On success)
 * - Every element at position `i + 1` would be shifted to position `i`, with
 *   `i >= position`
 * - `vec->count` decrements by 1
 *
 * @param[in, out]  vec         Pointer to the vector
 * @param[in]       position    Index to remove at (0-based)
 *
 * @returns @ref DSAV_VEC_OK on success,
 *          @ref DSAV_VEC_ERR_NULL if `vec` is `NULL`,
 *          @ref DSAV_VEC_ERR_INVALID_STATE if `vec` is invalid/uninitialized,
 *          @ref DSAV_VEC_ERR_OUT_OF_BOUNDS if `position` is out of bounds
 *
 * @see dsav_vec_pop(), dsav_vec_clear()
 */
int dsav_vec_remove(dsav_vec *vec, size_t position);

/**
 * @brief Retrieves an element at a specific position (0-based index) without
 *        removing it.
 *
 * @details Time complexity: O(1).
 *
 * @note Memory: Does not allocate. Strong exception guarantee
 *       (state unchanged on failure).
 *
 * @pre
 * - `vec` must be non-`NULL` and initialized
 * - `vec` must have at least one element
 * - `position` must be an integer between 0 and `vec->count - 1`, inclusively
 * - `p_value` must be non-`NULL` and must point to a valid pointer
 *
 * @post (On success)
 * - `p_value` points to the retrieved void pointer
 * - Original vector contents preserved
 *
 * @param[in]       vec         Pointer to the vector
 * @param[in]       position    Index to retrieve (0-based)
 * @param[out]      p_value     Pointer to the void pointer to set
 *
 * @returns @ref DSAV_VEC_OK on success,
 *          @ref DSAV_VEC_ERR_NULL if `p_value` is `NULL` or `vec` is `NULL`,
 *          @ref DSAV_VEC_ERR_INVALID_STATE if `vec` is invalid/uninitialized,
 *          @ref DSAV_VEC_ERR_OUT_OF_BOUNDS if `position` is out of bounds
 */
int dsav_vec_at(const dsav_vec *vec, size_t position, void **p_value);

/**
 * @brief Shrinks vector capacity to match its count,
 *        or to 1 if the vector is empty.
 *
 * @details Time complexity: O(N) amortized.
 * 
 * @attention Memory:
 *            Frees unused memory. After shrinking, capacity will be exactly
 *            equal to count (or 1 if the vector is empty). If reallocation
 *            fails, the vector remains its original state.
 *            Strong exception guarantee.
 *            Adding new items after this may cause immediate reallocation.
 *
 * @pre
 * - `vec` must be non-`NULL` and initialized
 *
 * @post
 * - Unused internal memory freed
 * - `vec->capacity` reduced to `max(1, vec->count)`
 * - Original vector contents preserved
 *
 * @param[in, out]  vec         Pointer to the vector
 *
 * @returns @ref DSAV_VEC_OK on success,
 *          @ref DSAV_VEC_ERR_NULL if `vec` is `NULL`,
 *          @ref DSAV_VEC_ERR_INVALID_STATE if `vec` is invalid/uninitialized,
 *          @ref DSAV_VEC_ERR_OVERFLOW on calculation overflow,
 *          @ref DSAV_VEC_ERR_NO_MEMORY on allocation failures
 */
int dsav_vec_shrink(dsav_vec *vec);

/**
 * @brief Pre-allocates memory to store at least a specified number of
 *        elements
 *
 * @details Time complexity: O(N) amortized.
 *
 * @attention Memory:
 *            Pre-allocates memory to store at least `new_capacity` elements.
 *            If `new_capacity` is less than or equal to current capacity,
 *            this function does nothing.
 *
 * @pre
 * - `vec` must be non-`NULL` and initialized
 *
 * @post
 * - Designated memory allocated
 * - Original vector contents preserved
 *
 * @param[in, out]  vec             Pointer to the vector
 * @param[in]       new_capacity    The desired capacity (in number of items)
 *
 * @returns @ref DSAV_VEC_OK on success,
 *          @ref DSAV_VEC_ERR_NULL if `vec` is `NULL`,
 *          @ref DSAV_VEC_ERR_INVALID_STATE if `vec` is invalid/uninitialized,
 *          @ref DSAV_VEC_ERR_OVERFLOW on calculation overflow,
 *          @ref DSAV_VEC_ERR_NO_MEMORY on allocation failures
 */
int dsav_vec_reserve(dsav_vec *vec, size_t new_capacity);

/**
 * @brief Overwrites the element at a specified position (0-based index).
 *
 * @details Time complexity: O(1).
 *
 * @note Memory: Does not allocate. Strong exception guarantee
 *       (state unchanged on failure).
 *
 * @pre
 * - `vec` must be non-`NULL` and initialized
 * - `vec` must have at least one element
 * - `position` must be an integer from 0 to `vec->count - 1`, inclusively
 * - `value` can be any pointer
 * - `p_value` can be `NULL` or points to a valid pointer
 *
 * @post
 * - If `p_value` is not `NULL`, it stores the pointer that was previously at
 *   the overwritten position
 * - Original vector contents except the overwritten pointer is preserved
 *
 * @param[in, out]  vec         Pointer to the vector
 * @param[in]       position    Index to update
 * @param[in]       value       The new void pointer to store
 * @param[out]      p_value     Optional. If not NULL, stores the pointer that
 *                              was previously at this index.
 *
 * @returns @ref DSAV_VEC_OK on success,
 *          @ref DSAV_VEC_ERR_NULL if `vec` is `NULL`,
 *          @ref DSAV_VEC_ERR_INVALID_STATE if `vec` is invalid/uninitialized,
 *          @ref DSAV_VEC_ERR_OUT_OF_BOUNDS if `position` is out of bounds
 */
int dsav_vec_set(dsav_vec *vec, size_t position, void *value, void **p_value);

/**
 * @brief Removes all elements but keeps the allocated memory capacity.
 *
 * @details Time complexity: O(1).
 * 
 * @note Memory: Does NOT free the user's data pointers (user must take
 *       ownership). Does NOT shrink the allocated memory.
 *       Strong exception guarantee (state unchanged on failure).
 *
 * @pre
 * - `vec` can be any value
 *
 * @post
 * - If `vec` is non-`NULL` and initialized, `vec->count` is set to 0
 *
 * @param[in, out]  vec         Pointer to the vector
 *
 * @returns Does not return
 *
 * @see dsav_vec_pop(), dsav_vec_remove()
 */ 
void dsav_vec_clear(dsav_vec *vec);

/**
 * @brief Converts an error code to a human-readable string.
 *
 * @param[in]   error_code      Error code, one of
 *                              @ref DSAV_VEC_OK,
 *                              @ref DSAV_VEC_ERR_NULL,
 *                              @ref DSAV_VEC_ERR_INVALID_STATE,
 *                              @ref DSAV_VEC_ERR_OUT_OF_BOUNDS,
 *                              @ref DSAV_VEC_ERR_EMPTY,
 *                              @ref DSAV_VEC_ERR_NO_MEMORY,
 *                              and @ref DSAV_VEC_ERR_OVERFLOW.
 *
 * @returns A constant string describing the error. Never returns NULL.
 */
const char * dsav_vec_error_string(int error_code);


#ifdef __cplusplus
}
#endif

#endif /* DSAV_VEC_H */
