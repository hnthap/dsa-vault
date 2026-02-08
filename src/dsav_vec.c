#include <limits.h>
#include <stdlib.h>
#include <string.h>
#include "dsav_vec.h"

#ifndef SIZE_MAX
#define SIZE_MAX ((size_t)-1)
#endif

#ifndef DSAV_INLINE
    #if defined(__STDC_VERSION__) && __STDC_VERSION__ >= 199901L
        /* C99 or newer */
        #define DSAV_INLINE inline
    #elif defined(__GNUC__)
        /* GCC in C90 mode */
        #define DSAV_INLINE __inline__
    #elif defined(_MSC_VER)
        /* Visual Studio in C90 mode */
        #define DSAV_INLINE __inline
    #else
        /* Fallback for strict C90 compilers that know nothing */
        #define DSAV_INLINE
    #endif
#endif

/**
 * @brief Validates a vector pointer.
 *
 * @param[in]   vec     Pointer to the vector, or `NULL`
 *
 * @returns @ref DSAV_VEC_OK if valid,
 *          @ref DSAV_VEC_ERR_NULL if `vec` is `NULL`,
 *          @ref DSAV_VEC_ERR_INVALID_STATE if `vec`'s state is invalid
 */
static DSAV_INLINE int dsav_vec_validate(const dsav_vec *vec) {
    if (vec == NULL) {
        return DSAV_VEC_ERR_NULL;
    }
    if (vec->capacity == 0 && vec->items != NULL) {
        return DSAV_VEC_ERR_INVALID_STATE;
    }
    if (vec->capacity > 0 && vec->items == NULL) {
        return DSAV_VEC_ERR_INVALID_STATE;
    }
    if (vec->capacity < vec->count) {
        return DSAV_VEC_ERR_INVALID_STATE;
    }
    return DSAV_VEC_OK;
}

/**
 * @brief Reallocates an array of void pointers to a new size.
 *
 * @param[in]   vec             Array of void pointers
 * @param[in]   new_size_bytes  New size in bytes
 *
 * @returns @ref DSAV_VEC_OK if success,
 *          @ref DSAV_VEC_ERR_NO_MEMORY if allocation fails
 */
static DSAV_INLINE int dsav_realloc(void **ptr, size_t new_size_bytes) {
    void *temp;
    /* Case 1: Treat size 0 as free */
    if (new_size_bytes == 0) {
        free(*ptr);
        *ptr = NULL;
        return DSAV_VEC_OK;
    }
    /* Case 2: Calloc for NULL pointer */
    if (*ptr == NULL) {
        temp = calloc(1, new_size_bytes);
        if (!temp) {
            return DSAV_VEC_ERR_NO_MEMORY;
        }
        *ptr = temp;
        return DSAV_VEC_OK;
    }
    /* Case 3: Standard realloc */
    temp = realloc(*ptr, new_size_bytes);
    if (temp == NULL) {
        return DSAV_VEC_ERR_NO_MEMORY;
    }
    *ptr = temp;
    return DSAV_VEC_OK;
}

/**
 * @brief Shifts elements in a range inside an array of void pointers.
 *
 * @param[in, out]  items       Array of void pointers
 * @param[in]       dest_idx    Destination index of the first element in
 *                              the range
 * @param[in]       src_idx     Original index of the first element in the
 *                              range
 * @param[in]       count       Range size (number of elements)
 *
 * @returns Does not return
 */
static DSAV_INLINE void dsav_shift_elements(
    void **items, size_t dest_idx, size_t src_idx, size_t count
) {
    if (items != NULL && dest_idx != src_idx && count > 0) {
        memmove(&items[dest_idx], &items[src_idx], count * sizeof(void *));
    }
}

int dsav_vec_init(dsav_vec *vec) {
    size_t new_capacity = DSAV_VEC_INITIAL_CAPACITY;
    size_t new_size_bytes;
    int rc;

    if (vec == NULL) {
        return DSAV_VEC_ERR_NULL;
    }

    if (new_capacity > (SIZE_MAX / sizeof(void *))) {
        return DSAV_VEC_ERR_OVERFLOW;
    }
    new_size_bytes = new_capacity * sizeof(void *);

    vec->capacity = new_capacity;
    vec->count = 0;
    vec->items = NULL;
    
    rc = dsav_realloc((void **)&(vec->items), new_size_bytes);
    if (rc) {
        vec->capacity = 0;
        return rc;
    }

    return DSAV_VEC_OK;
}

void dsav_vec_free(dsav_vec *vec) {
    if (vec == NULL) {
        return;
    }
    if (vec->items != NULL) {
        free(vec->items);
        vec->items = NULL;
    }
    vec->capacity = 0;
    vec->count = 0;
}

int dsav_vec_push(dsav_vec *vec, void *value) {
    size_t new_capacity;
    size_t new_size_bytes;
    int rc;

    rc = dsav_vec_validate(vec) != 0;
    if (rc) {
        return rc;
    }

    if (vec->count == vec->capacity) {
        if (vec->capacity == 0) {
            new_capacity = DSAV_VEC_INITIAL_CAPACITY;
        } else {
            if (vec->capacity > (SIZE_MAX / 2)) {
                return DSAV_VEC_ERR_OVERFLOW;
            }
            new_capacity = vec->capacity * 2;
        }
        
        if (new_capacity > (SIZE_MAX / sizeof(void *))) {
            return DSAV_VEC_ERR_OVERFLOW;
        }
        new_size_bytes = new_capacity * sizeof(void *);

        rc = dsav_realloc((void **)&(vec->items), new_size_bytes);
        if (rc) {
            return rc;
        }

        vec->capacity = new_capacity;
    }

    vec->items[vec->count] = value;
    vec->count++;

    return DSAV_VEC_OK;
}

int dsav_vec_pop(dsav_vec *vec, void **p_value) {
    int rc;

    if (p_value == NULL) {
        return DSAV_VEC_ERR_NULL;
    }

    rc = dsav_vec_validate(vec);
    if (rc) {
        return rc;
    }

    if (vec->count == 0) {
        return DSAV_VEC_ERR_EMPTY;
    }

    *p_value = vec->items[vec->count - 1];
    vec->count--;

    return DSAV_VEC_OK;
}

int dsav_vec_insert(dsav_vec *vec, void *value, size_t position) {
    int rc;

    rc = dsav_vec_validate(vec);
    if (rc) {
        return rc;
    }

    if (position > vec->count) {
        return DSAV_VEC_ERR_OUT_OF_BOUNDS;
    }

    if (vec->count == vec->capacity) {
        size_t new_capacity, new_size_bytes;

        if (vec->capacity == 0) {
            new_capacity = DSAV_VEC_INITIAL_CAPACITY;
        } else {
            if (vec->capacity > (SIZE_MAX / 2)) {
                return DSAV_VEC_ERR_OVERFLOW;
            }
            new_capacity = vec->capacity * 2;
        }
        
        if (new_capacity > (SIZE_MAX / sizeof(void *))) {
            return DSAV_VEC_ERR_OVERFLOW;
        }
        new_size_bytes = new_capacity * sizeof(void *);

        rc = dsav_realloc((void **)&(vec->items), new_size_bytes);
        if (rc) {
            return rc;
        }

        vec->capacity = new_capacity;
    }

    /** To avoid shifting with a size of 0 */
    if (vec->count > position) {
        dsav_shift_elements(
            vec->items,
            position + 1,
            position,
            vec->count - position
        );
    }

    vec->items[position] = value;
    vec->count++;

    return DSAV_VEC_OK;
}

int dsav_vec_remove(dsav_vec *vec, size_t position) {
    int rc;

    rc = dsav_vec_validate(vec);
    if (rc) {
        return rc;
    }

    /* This also prevents the case where count = 0 */
    if (position >= vec->count) {
        return DSAV_VEC_ERR_OUT_OF_BOUNDS;
    }

    dsav_shift_elements(
        vec->items,
        position,
        position + 1,
        (vec->count - 1) - position
    );

    vec->count--;

    return DSAV_VEC_OK;
}

int dsav_vec_at(const dsav_vec *vec, size_t position, void **p_value) {
    int rc;

    if (p_value == NULL) {
        return DSAV_VEC_ERR_NULL;
    }

    rc = dsav_vec_validate(vec);
    if (rc) {
        return rc;
    }

    if (position >= vec->count) {
        return DSAV_VEC_ERR_OUT_OF_BOUNDS;
    }

    *p_value = vec->items[position];

    return DSAV_VEC_OK;
}

int dsav_vec_shrink(dsav_vec *vec) {
    size_t new_capacity;
    size_t new_size_bytes;
    int rc;

    rc = dsav_vec_validate(vec);
    if (rc) {
        return rc;
    }

    new_capacity = vec->count > 0 ? vec->count : 1;

    if (vec->capacity == new_capacity) {
        return DSAV_VEC_OK;
    }

    if (new_capacity > (SIZE_MAX / sizeof(void *))) {
        return DSAV_VEC_ERR_OVERFLOW;
    }
    
    new_size_bytes = new_capacity * sizeof(void *);

    rc = dsav_realloc((void **)&vec->items, new_size_bytes);
    if (rc) {
        return rc;
    }

    vec->capacity = new_capacity;

    return DSAV_VEC_OK;
}

int dsav_vec_reserve(dsav_vec *vec, size_t new_capacity) {
    size_t new_size_bytes;
    int rc;

    rc = dsav_vec_validate(vec);
    if (rc) {
        return rc;
    }

    /**
     * Since vec->capacity >= vec->count in the following case,
     * handling vec->capacity >= new_capacity effectively eliminates
     * the case where new_capacity < vec->count, which would have caused
     * data lost.
     */
    if (vec->capacity >= new_capacity) {
        return DSAV_VEC_OK;
    }

    if (new_capacity > (SIZE_MAX / sizeof(void *))) {
        return DSAV_VEC_ERR_OVERFLOW;
    }

    new_size_bytes = new_capacity * sizeof(void *);

    rc = dsav_realloc((void **)&(vec->items), new_size_bytes);
    if (rc) {
        return rc;
    }

    vec->capacity = new_capacity;

    return DSAV_VEC_OK;
}

int dsav_vec_set(
    dsav_vec *vec, size_t position, void *value, void **p_value
) {
    int rc;

    rc = dsav_vec_validate(vec);
    if (rc) {
        return rc;
    }

    if (position >= vec->count) {
        return DSAV_VEC_ERR_OUT_OF_BOUNDS;
    }

    if (p_value != NULL) {
        *p_value = vec->items[position];
    }
    vec->items[position] = value;

    return DSAV_VEC_OK;
}

void dsav_vec_clear(dsav_vec *vec) {
    if (dsav_vec_validate(vec) != 0) {
        return;
    }

    vec->count = 0;
}

const char * dsav_vec_error_string(int error_code) {
    switch (error_code) {
        case DSAV_VEC_OK: return "Success";
        case DSAV_VEC_ERR_NULL: return "NULL pointer argument";
        case DSAV_VEC_ERR_INVALID_STATE: return "Invalid vector state";
        case DSAV_VEC_ERR_OUT_OF_BOUNDS: return "Index out of bounds";
        case DSAV_VEC_ERR_EMPTY: return "Operation requires non-empty vector";
        case DSAV_VEC_ERR_NO_MEMORY: return "Memory allocation failed";
        case DSAV_VEC_ERR_OVERFLOW: return "Size calculation would overflow";
        default: return "Unknown error";
    }
}
