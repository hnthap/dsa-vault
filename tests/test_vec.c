#include <stdio.h>
#include <stdlib.h>
#include "dsav_vec.h"
#include "test_utils.h"


/* Helper to convert int to void* safely */
#define VAL(x) ((void*)(size_t)(x))

/* Helper to convert void* back to int */
#define INT(ptr) ((int)(size_t)(ptr))


/* --- Test Case 1: Initialization & Cleanup --- */
int test_lifecycle(void) {
    dsav_vec vec;

    /* Test 1: Init */
    ASSERT(dsav_vec_init(&vec) == 0, "Init should succeed");
    ASSERT(vec.capacity > 0, "Initial capacity must be positive");
    ASSERT(vec.count == 0, "Initial count should be 0");
    ASSERT(vec.items != NULL, "Items pointer should not be NULL");

    /* Test 2: Double Free Safety */
    dsav_vec_free(&vec);
    ASSERT(vec.items == NULL, "Items should be NULL after free");
    ASSERT(vec.capacity == 0, "Capacity should be 0 after free");
    ASSERT(vec.count == 0, "Count should be 0 after free");

    /* Test 3: Freeing NULL/Empty shouldn't crash */
    dsav_vec_free(&vec); 
    
    return 0;
}

/* --- Test Case 2: Basic Operations (Push/At) --- */
int test_basic_ops(void) {
    dsav_vec vec;
    void *val;
    int rc;
    
    dsav_vec_init(&vec);

    /* Test 1: Push Items */
    ASSERT(dsav_vec_push(&vec, VAL(100)) == 0, "Push 100 failed");
    ASSERT(dsav_vec_push(&vec, VAL(200)) == 0, "Push 200 failed");
    ASSERT(vec.count == 2, "Count should be 2");

    /* Test 2: Read Items */
    ASSERT(dsav_vec_at(&vec, 0, &val) == 0, "At(0) failed");
    ASSERT(INT(val) == 100, "Index 0 should be 100");

    ASSERT(dsav_vec_at(&vec, 1, &val) == 0, "At(1) failed");
    ASSERT(INT(val) == 200, "Index 1 should be 200");

    /* Test 3: Out of Bounds Access */
    rc = dsav_vec_at(&vec, 2, &val);
    ASSERT(rc == DSAV_VEC_ERR_OUT_OF_BOUNDS, "At(2) should fail (OOB)");
    
    rc = dsav_vec_at(&vec, 100, &val);
    ASSERT(rc == DSAV_VEC_ERR_OUT_OF_BOUNDS, "At(100) should fail (OOB)");

    dsav_vec_free(&vec);
    return 0;
}

/* --- Test Case 3: Automatic Resizing (The Growth Test) --- */
int test_growth(void) {
    dsav_vec vec;
    int i;
    void *val;
    size_t temp;

    dsav_vec_init(&vec);

    /* Test 1: Fill to capacity */
    ASSERT(vec.capacity > 0, "Capacity must be positive");
    for (i = 0; i < vec.capacity; ++i) {
        ASSERT(dsav_vec_push(&vec, VAL(i)) == 0, "Push failed during fill");
    }
    ASSERT(vec.capacity > 0, "Capacity must be positive");
    temp = vec.capacity;

    /* Test 2: Force Resize (9th item) */
    ASSERT(dsav_vec_push(&vec, VAL(999)) == 0, "Push triggering resize failed");
    
    /* Verify Growth */
    ASSERT(vec.capacity == temp * 2, "Capacity should double the last capacity");
    ASSERT(vec.count == temp + 1, "Count should be incremented by 1");

    /* Verify Data Integrity after realloc */
    dsav_vec_at(&vec, 0, &val);
    ASSERT(INT(val) == 0, "First item corrupted after resize");
    
    dsav_vec_at(&vec, temp, &val);
    ASSERT(INT(val) == 999, "Last item corrupted after resize");

    dsav_vec_free(&vec);
    return 0;
}

/* --- Test Case 4: Pop Logic --- */
int test_pop(void) {
    dsav_vec vec;
    void *val;
    int rc;

    dsav_vec_init(&vec);
    dsav_vec_push(&vec, VAL(10));
    dsav_vec_push(&vec, VAL(20));

    /* Test 1: Normal Pop */
    ASSERT(dsav_vec_pop(&vec, &val) == 0, "Pop failed");
    ASSERT(INT(val) == 20, "Popped value should be 20");
    ASSERT(vec.count == 1, "Count should decrease");

    /* Test 2: Pop Last Item */
    ASSERT(dsav_vec_pop(&vec, &val) == 0, "Pop last failed");
    ASSERT(INT(val) == 10, "Popped value should be 10");
    ASSERT(vec.count == 0, "Count should be 0");

    /* Test 3: Pop From Empty */
    rc = dsav_vec_pop(&vec, &val);
    ASSERT(rc == DSAV_VEC_ERR_EMPTY, "Pop empty should return error");
    dsav_vec_free(&vec);
    return 0;
}

/* --- Test Case 5: Insertion (Middle/Start/End) --- */
int test_insert(void) {
    dsav_vec vec;
    void *val;
    int rc;

    dsav_vec_init(&vec);
    dsav_vec_push(&vec, VAL(10)); /* [10] */
    dsav_vec_push(&vec, VAL(30)); /* [10, 30] */

    /* Test 1: Middle Insert */
    ASSERT(dsav_vec_insert(&vec, VAL(20), 1) == 0, "Insert middle failed");
    /* Expected: [10, 20, 30] */
    
    dsav_vec_at(&vec, 1, &val);
    ASSERT(INT(val) == 20, "Middle value incorrect");

    /* Test 2: Head Insert */
    ASSERT(dsav_vec_insert(&vec, VAL(5), 0) == 0, "Insert head failed");
    /* Expected: [5, 10, 20, 30] */
    
    dsav_vec_at(&vec, 0, &val);
    ASSERT(INT(val) == 5, "Head value incorrect");

    /* Test 3: Tail Insert (Append) */
    ASSERT(dsav_vec_insert(&vec, VAL(40), vec.count) == 0, "Insert tail failed");
    /* Expected: [5, 10, 20, 30, 40] */
    
    ASSERT(vec.count == 5, "Count incorrect after inserts");

    /* Test 4: Invalid Position */
    rc = dsav_vec_insert(&vec, VAL(99), 100);
    ASSERT(rc == DSAV_VEC_ERR_OUT_OF_BOUNDS, "OOB Insert should fail");

    dsav_vec_free(&vec);
    return 0;
}

/* --- Test Case 6: Removal (Middle/Start/End) --- */
int test_remove(void) {
    dsav_vec vec;
    void *val;
    int rc;

    dsav_vec_init(&vec);
    /* Setup: [10, 20, 30, 40] */
    dsav_vec_push(&vec, VAL(10));
    dsav_vec_push(&vec, VAL(20));
    dsav_vec_push(&vec, VAL(30));
    dsav_vec_push(&vec, VAL(40));

    /* Test 1: Remove Middle (Index 1 -> 20) */
    ASSERT(dsav_vec_remove(&vec, 1) == 0, "Remove middle failed");
    /* Expected: [10, 30, 40] */
    
    dsav_vec_at(&vec, 1, &val);
    ASSERT(INT(val) == 30, "Shift left failed (20 gone, 30 moved)");
    ASSERT(vec.count == 3, "Count not decremented");

    /* Test 2: Remove Head (Index 0 -> 10) */
    ASSERT(dsav_vec_remove(&vec, 0) == 0, "Remove head failed");
    /* Expected: [30, 40] */
    
    dsav_vec_at(&vec, 0, &val);
    ASSERT(INT(val) == 30, "Shift left head failed");

    /* Test 3: Remove Tail (Index 1 -> 40) */
    ASSERT(dsav_vec_remove(&vec, 1) == 0, "Remove tail failed");
    /* Expected: [30] */
    
    ASSERT(vec.count == 1, "Count wrong after tail remove");

    /* Test 4: Remove Last Remaining */
    ASSERT(dsav_vec_remove(&vec, 0) == 0, "Remove last item failed");
    ASSERT(vec.count == 0, "Should be empty");

    /* Test 5: Remove From Empty */
    rc = dsav_vec_remove(&vec, 0);
    ASSERT(rc == DSAV_VEC_ERR_OUT_OF_BOUNDS, "Remove empty should fail");

    dsav_vec_free(&vec);
    return 0;
}

/* --- Test Case 7: NULL Safety --- */
int test_null_safety(void) {
    void *val;
    /* Pass NULL to every function */
    
    ASSERT(dsav_vec_init((dsav_vec *)NULL) != 0, "Init(NULL) should fail");
    
    /* Free(NULL) should be safe (no crash, return void) */
    dsav_vec_free(NULL); 

    ASSERT(dsav_vec_push((dsav_vec *)NULL, VAL(1)) != 0, "Push(NULL) should fail");

    ASSERT(dsav_vec_pop((dsav_vec *)NULL, &val) != 0, "Pop(NULL) should fail");

    ASSERT(dsav_vec_insert((dsav_vec *)NULL, VAL(1), 0) != 0, "Insert(NULL) should fail");
    
    ASSERT(dsav_vec_remove((dsav_vec *)NULL, 0) != 0, "Remove(NULL) should fail");

    ASSERT(dsav_vec_at((dsav_vec *)NULL, 0, &val) != 0, "At(NULL) should fail");

    return 0;
}

/* --- Test Case 8: dsav_vec_shrink --- */
int test_shrink(void) {
    dsav_vec vec;
    void *val;
    size_t i;
    size_t original_capacity;
    size_t new_capacity;
    int rc;
    
    /* ===================================================================
     * SECTION 1: NULL POINTER DEFENSES
     * =================================================================== */
    
    /* Test 1.1: NULL vector pointer */
    ASSERT(dsav_vec_shrink((dsav_vec *)NULL) != 0, "Shrink NULL vector should fail");
    
    /* ===================================================================
     * SECTION 2: UNINITIALIZED / CORRUPTED STATE
     * =================================================================== */
    
    /* Test 2.1: Corrupted state - count > capacity */
    {
        dsav_vec corrupted;
        dsav_vec_init(&corrupted);
        corrupted.count = corrupted.capacity + 1;  /* Violate invariant */
        rc = dsav_vec_shrink(&corrupted);
        ASSERT(rc == DSAV_VEC_ERR_INVALID_STATE, 
               "Shrink corrupted vector (count > capacity) should fail");
        dsav_vec_free(&corrupted);
    }
    
    /* Test 2.2: Corrupted state - capacity > 0 but items == NULL */
    {
        dsav_vec corrupted;
        corrupted.items = NULL;
        corrupted.capacity = 8;
        corrupted.count = 0;
        rc = dsav_vec_shrink(&corrupted);
        ASSERT(rc == DSAV_VEC_ERR_INVALID_STATE, 
               "Shrink with NULL items but capacity > 0 should fail");
    }
    
    /* Test 2.3: Corrupted state - capacity == 0 but items != NULL */
    {
        dsav_vec corrupted;
        corrupted.items = (void **)malloc(sizeof(void *));
        corrupted.capacity = 0;
        corrupted.count = 0;
        rc = dsav_vec_shrink(&corrupted);
        ASSERT(rc == DSAV_VEC_ERR_INVALID_STATE, 
               "Shrink with items != NULL but capacity == 0 should fail");
        free(corrupted.items);  /* Clean up our mess */
    }
    
    /* ===================================================================
     * SECTION 3: EMPTY VECTOR EDGE CASES
     * =================================================================== */
    
    /* Test 3.1: Freshly initialized empty vector */
    dsav_vec_init(&vec);
    original_capacity = vec.capacity;
    ASSERT(dsav_vec_shrink(&vec) == 0, "Shrink empty initialized vector should succeed");
    /* Should shrink to minimum capacity or stay at initial */
    ASSERT(vec.capacity <= original_capacity, "Capacity should not grow on shrink");
    ASSERT(vec.count == 0, "Count should remain 0");
    ASSERT(vec.items != NULL || vec.capacity == 0, "Items invariant violated");
    dsav_vec_free(&vec);
    
    /* Test 3.2: Vector that was filled then emptied */
    dsav_vec_init(&vec);
    for (i = 0; i < 100; i++) {
        dsav_vec_push(&vec, VAL(i));
    }
    original_capacity = vec.capacity;
    /* Now remove everything */
    for (i = 0; i < 100; i++) {
        dsav_vec_pop(&vec, &val);
    }
    ASSERT(vec.count == 0, "Vector should be empty");
    ASSERT(vec.capacity == original_capacity, "Capacity shouldn't auto-shrink");
    
    ASSERT(dsav_vec_shrink(&vec) == 0, "Shrink after emptying should succeed");
    ASSERT(vec.capacity <= original_capacity, "Capacity should shrink after emptying");
    ASSERT(vec.count == 0, "Count should still be 0");
    dsav_vec_free(&vec);
    
    /* ===================================================================
     * SECTION 4: SINGLE ELEMENT SCENARIOS
     * =================================================================== */
    
    /* Test 4.1: Single element in oversized capacity */
    dsav_vec_init(&vec);
    for (i = 0; i < 50; i++) {
        dsav_vec_push(&vec, VAL(i));
    }
    /* Now remove all but one */
    for (i = 0; i < 49; i++) {
        dsav_vec_pop(&vec, &val);
    }
    ASSERT(vec.count == 1, "Should have 1 element");
    original_capacity = vec.capacity;
    
    ASSERT(dsav_vec_shrink(&vec) == 0, "Shrink to 1 element should succeed");
    ASSERT(vec.capacity < original_capacity, "Capacity should shrink");
    ASSERT(vec.count == 1, "Count should remain 1");
    
    /* Verify data integrity */
    dsav_vec_at(&vec, 0, &val);
    ASSERT(INT(val) == 0, "Data should be preserved after shrink");
    dsav_vec_free(&vec);
    
    /* ===================================================================
     * SECTION 5: PARTIAL FILL SCENARIOS
     * =================================================================== */
    
    /* Test 5.1: 25% filled */
    dsav_vec_init(&vec);
    for (i = 0; i < 100; i++) {
        dsav_vec_push(&vec, VAL(i * 2));  /* [0, 2, 4, 6, ...] */
    }
    /* Remove 75 items -> 25 remaining */
    for (i = 0; i < 75; i++) {
        dsav_vec_pop(&vec, &val);
    }
    ASSERT(vec.count == 25, "Should have 25 elements");
    original_capacity = vec.capacity;
    
    ASSERT(dsav_vec_shrink(&vec) == 0, "Shrink 25% filled should succeed");
    ASSERT(vec.capacity < original_capacity, "Capacity should shrink");
    ASSERT(vec.count == 25, "Count should remain 25");
    
    /* Verify all 25 elements are intact */
    for (i = 0; i < 25; i++) {
        dsav_vec_at(&vec, i, &val);
        ASSERT(INT(val) == (int)(i * 2), "Data corrupted after shrink");
    }
    dsav_vec_free(&vec);
    
    /* Test 5.2: 50% filled */
    dsav_vec_init(&vec);
    for (i = 0; i < 64; i++) {
        dsav_vec_push(&vec, VAL(i));
    }
    for (i = 0; i < 32; i++) {
        dsav_vec_pop(&vec, &val);
    }
    ASSERT(vec.count == 32, "Should have 32 elements");
    
    ASSERT(dsav_vec_shrink(&vec) == 0, "Shrink 50% filled should succeed");
    ASSERT(vec.count == 32, "Count should remain 32");
    
    /* Verify data */
    for (i = 0; i < 32; i++) {
        dsav_vec_at(&vec, i, &val);
        ASSERT(INT(val) == (int)i, "Data corrupted after 50% shrink");
    }
    dsav_vec_free(&vec);
    
    /* Test 5.3: 75% filled (shouldn't shrink much or at all) */
    dsav_vec_init(&vec);
    for (i = 0; i < 100; i++) {
        dsav_vec_push(&vec, VAL(i));
    }
    for (i = 0; i < 25; i++) {
        dsav_vec_pop(&vec, &val);
    }
    ASSERT(vec.count == 75, "Should have 75 elements");
    original_capacity = vec.capacity;
    
    ASSERT(dsav_vec_shrink(&vec) == 0, "Shrink 75% filled should succeed");
    /* Capacity might stay same or shrink slightly */
    ASSERT(vec.capacity >= vec.count, "Capacity must fit count");
    ASSERT(vec.count == 75, "Count should remain 75");
    dsav_vec_free(&vec);
    
    /* ===================================================================
     * SECTION 6: FULL VECTOR (NO-OP CASE)
     * =================================================================== */
    
    /* Test 6.1: Completely full vector */
    dsav_vec_init(&vec);
    ASSERT(vec.capacity > 0, "Capacity must be positive");
    for (i = 0; i < vec.capacity; i++) {
        dsav_vec_push(&vec, VAL(i));
    }
    ASSERT(vec.count == vec.capacity, "Vector should be full");
    original_capacity = vec.capacity;
    
    ASSERT(dsav_vec_shrink(&vec) == 0, "Shrink full vector should succeed");
    ASSERT(vec.capacity == original_capacity, "Full vector shouldn't shrink");
    ASSERT(vec.count == vec.capacity, "Count should remain 50");
    
    /* Verify all data */
    for (i = 0; i < vec.capacity; i++) {
        dsav_vec_at(&vec, i, &val);
        ASSERT(INT(val) == (int)i, "Data corrupted in full vector");
    }
    dsav_vec_free(&vec);
    
    /* ===================================================================
     * SECTION 7: MULTIPLE SHRINKS IN A ROW
     * =================================================================== */
    
    /* Test 7.1: Shrink -> remove more -> shrink again */
    dsav_vec_init(&vec);
    for (i = 0; i < 100; i++) {
        dsav_vec_push(&vec, VAL(i));
    }
    
    /* First wave: remove 50 */
    for (i = 0; i < 50; i++) {
        dsav_vec_pop(&vec, &val);
    }
    ASSERT(dsav_vec_shrink(&vec) == 0, "First shrink failed");
    new_capacity = vec.capacity;
    ASSERT(vec.count == 50, "Count should be 50");
    
    /* Second wave: remove 25 more */
    for (i = 0; i < 25; i++) {
        dsav_vec_pop(&vec, &val);
    }
    ASSERT(dsav_vec_shrink(&vec) == 0, "Second shrink failed");
    ASSERT(vec.capacity <= new_capacity, "Should shrink further");
    ASSERT(vec.count == 25, "Count should be 25");
    
    /* Third wave: remove 20 more */
    for (i = 0; i < 20; i++) {
        dsav_vec_pop(&vec, &val);
    }
    ASSERT(dsav_vec_shrink(&vec) == 0, "Third shrink failed");
    ASSERT(vec.count == 5, "Count should be 5");
    
    /* Verify remaining data */
    for (i = 0; i < 5; i++) {
        dsav_vec_at(&vec, i, &val);
        ASSERT(INT(val) == (int)i, "Data corrupted after multiple shrinks");
    }
    dsav_vec_free(&vec);
    
    /* Test 7.2: Redundant shrinks (shrink when already optimal) */
    dsav_vec_init(&vec);
    for (i = 0; i < 10; i++) {
        dsav_vec_push(&vec, VAL(i));
    }
    for (i = 0; i < 5; i++) {
        dsav_vec_pop(&vec, &val);
    }
    
    ASSERT(dsav_vec_shrink(&vec) == 0, "First shrink failed");
    original_capacity = vec.capacity;
    
    /* Shrink again without removing anything */
    ASSERT(dsav_vec_shrink(&vec) == 0, "Redundant shrink should succeed");
    ASSERT(vec.capacity == original_capacity, "Redundant shrink shouldn't change capacity");
    
    /* Shrink AGAIN */
    ASSERT(dsav_vec_shrink(&vec) == 0, "Third redundant shrink should succeed");
    ASSERT(vec.capacity == original_capacity, "Still no change expected");
    dsav_vec_free(&vec);
    
    /* ===================================================================
     * SECTION 8: INTERLEAVED OPERATIONS
     * =================================================================== */
    
    /* Test 8.1: Shrink -> Push -> Shrink */
    dsav_vec_init(&vec);
    for (i = 0; i < 50; i++) {
        dsav_vec_push(&vec, VAL(i));
    }
    for (i = 0; i < 40; i++) {
        dsav_vec_pop(&vec, &val);
    }
    
    ASSERT(dsav_vec_shrink(&vec) == 0, "Initial shrink failed");
    ASSERT(vec.count == 10, "Should have 10 items");
    
    /* Push 5 more */
    for (i = 10; i < 15; i++) {
        dsav_vec_push(&vec, VAL(i));
    }
    ASSERT(vec.count == 15, "Should have 15 items");
    
    /* Shrink again (should be no-op or minimal) */
    ASSERT(dsav_vec_shrink(&vec) == 0, "Shrink after push failed");
    
    /* Verify all 15 items */
    for (i = 0; i < 15; i++) {
        dsav_vec_at(&vec, i, &val);
        ASSERT(INT(val) == (int)i, "Data corrupted in interleaved ops");
    }
    dsav_vec_free(&vec);
    
    /* Test 8.2: Shrink -> Insert -> Shrink */
    dsav_vec_init(&vec);
    for (i = 0; i < 50; i++) {
        dsav_vec_push(&vec, VAL(i));
    }
    for (i = 0; i < 45; i++) {
        dsav_vec_pop(&vec, &val);
    }
    
    ASSERT(dsav_vec_shrink(&vec) == 0, "Shrink before insert failed");
    ASSERT(vec.count == 5, "Should have 5 items");
    
    /* Insert in middle */
    ASSERT(dsav_vec_insert(&vec, VAL(999), 2) == 0, "Insert failed");
    ASSERT(vec.count == 6, "Should have 6 items");
    
    ASSERT(dsav_vec_shrink(&vec) == 0, "Shrink after insert failed");
    
    /* Verify insertion */
    dsav_vec_at(&vec, 2, &val);
    ASSERT(INT(val) == 999, "Inserted value wrong");
    dsav_vec_free(&vec);
    
    /* ===================================================================
     * SECTION 9: BOUNDARY CONDITIONS
     * =================================================================== */
    
    /* Test 9.1: Shrink with count = 1, capacity = 2 (minimum non-empty) */
    dsav_vec_init(&vec);
    dsav_vec_push(&vec, VAL(42));
    dsav_vec_push(&vec, VAL(43));
    dsav_vec_pop(&vec, &val);
    
    ASSERT(vec.count == 1, "Should have 1 item");
    original_capacity = vec.capacity;
    
    ASSERT(dsav_vec_shrink(&vec) == 0, "Shrink to 1 element failed");
    /* Should shrink to minimum capacity */
    ASSERT(vec.capacity <= original_capacity, "Should shrink or stay same");
    
    dsav_vec_at(&vec, 0, &val);
    ASSERT(INT(val) == 42, "Data lost in minimum shrink");
    dsav_vec_free(&vec);
    
    /* Test 9.2: Oscillating pattern (stress test) */
    dsav_vec_init(&vec);
    for (i = 0; i < 5; i++) {
        size_t j;
        /* Grow */
        for (j = 0; j < 20; j++) {
            dsav_vec_push(&vec, VAL(j));
        }
        
        /* Shrink */
        for (j = 0; j < 15; j++) {
            dsav_vec_pop(&vec, &val);
        }
        
        ASSERT(dsav_vec_shrink(&vec) == 0, "Oscillation shrink failed");
        ASSERT(vec.count == (i + 1) * 5, "Count wrong in oscillation");
    }
    
    /* Final verification */
    ASSERT(vec.count == 25, "Final count wrong");
    for (i = 0; i < 25; i++) {
        dsav_vec_at(&vec, i, &val);
        ASSERT(INT(val) == (int)(i % 5), "Data corrupted in oscillation");
    }
    dsav_vec_free(&vec);
    
    /* ===================================================================
     * SECTION 10: CAPACITY INVARIANTS
     * =================================================================== */
    
    /* Test 10.1: Capacity never goes below minimum */
    dsav_vec_init(&vec);
    dsav_vec_push(&vec, VAL(1));
    
    for (i = 0; i < 100; i++) {
        ASSERT(dsav_vec_shrink(&vec) == 0, "Repeated shrink failed");
        ASSERT(vec.capacity >= 1, "Capacity below minimum");
        ASSERT(vec.capacity >= vec.count, "Capacity < count");
    }
    dsav_vec_free(&vec);
    
    /* Test 10.2: Shrink never corrupts items pointer */
    dsav_vec_init(&vec);
    for (i = 0; i < 100; i++) {
        dsav_vec_push(&vec, VAL(i));
    }
    
    for (i = 0; i < 95; i++) {
        dsav_vec_pop(&vec, &val);
    }
    
    ASSERT(dsav_vec_shrink(&vec) == 0, "Shrink failed");
    ASSERT(vec.items != NULL, "Items pointer corrupted");
    ASSERT(vec.capacity > 0, "Capacity went to 0");
    
    /* Verify items still accessible */
    for (i = 0; i < 5; i++) {
        dsav_vec_at(&vec, i, &val);
        ASSERT(INT(val) == (int)i, "Items pointer invalid after shrink");
    }
    dsav_vec_free(&vec);
    
    /* ===================================================================
     * SECTION 11: STRESS TEST - LARGE SCALE
     * =================================================================== */
    
    /* Test 11.1: Large vector shrink */
    dsav_vec_init(&vec);
    for (i = 0; i < 10000; i++) {
        dsav_vec_push(&vec, VAL(i % 256));
    }
    
    /* Remove 99% */
    for (i = 0; i < 9900; i++) {
        dsav_vec_pop(&vec, &val);
    }
    
    ASSERT(vec.count == 100, "Should have 100 items");
    original_capacity = vec.capacity;
    
    ASSERT(dsav_vec_shrink(&vec) == 0, "Large shrink failed");
    ASSERT(vec.capacity < original_capacity, "Should shrink significantly");
    ASSERT(vec.count == 100, "Count changed");
    
    /* Spot check data */
    for (i = 0; i < 100; i += 10) {
        dsav_vec_at(&vec, i, &val);
        ASSERT(INT(val) == (int)(i % 256), "Data corrupted in large shrink");
    }
    dsav_vec_free(&vec);
    
    /* ALL TESTS PASSED */
    return 0;
}

/* --- Test Case 9: Reserve (Capacity Optimization) --- */
int test_reserve(void) {
    dsav_vec vec;
    void *check_val;
    size_t cap_before;
    size_t target_cap;
    int rc;

    /* 1. Setup */
    ASSERT(dsav_vec_init(&vec) == 0, "Init failed");

    /* 2. Path: NULL Input */
    ASSERT(dsav_vec_reserve((dsav_vec *)NULL, 100) != 0, "Reserve(NULL) should fail");

    /* 3. Path: No-Op (Requesting <= Current Capacity) */
    cap_before = vec.capacity;
    /* Case A: Request exactly current capacity */
    ASSERT(dsav_vec_reserve(&vec, cap_before) == 0, "Reserve(current_cap) should succeed");
    ASSERT(vec.capacity == cap_before, "Capacity should not change when requesting same size");
    
    /* Case B: Request smaller than current capacity (Should NOT shrink) */
    if (cap_before > 0) {
        ASSERT(dsav_vec_reserve(&vec, cap_before - 1) == 0, "Reserve(smaller) should succeed (no-op)");
        ASSERT(vec.capacity == cap_before, "Reserve MUST NOT shrink capacity");
    }

    /* 4. Path: Standard Growth */
    /* Push one item to ensure data is preserved during growth */
    dsav_vec_push(&vec, VAL(123)); 
    
    target_cap = 50;
    ASSERT(dsav_vec_reserve(&vec, target_cap) == 0, "Valid reserve growth should succeed");
    ASSERT(vec.capacity == target_cap, "Capacity should exactly match requested size");
    ASSERT(vec.items != NULL, "Items pointer must be valid");

    /* Verify data integrity after realloc */
    ASSERT(dsav_vec_at(&vec, 0, &check_val) == 0, "Read failed");
    ASSERT(check_val == VAL(123), "Data lost/corrupted after reserve");

    /* 5. Path: Double Growth (Sequential Calls) */
    target_cap = 100;
    ASSERT(dsav_vec_reserve(&vec, target_cap) == 0, "Second reserve should succeed");
    ASSERT(vec.capacity == target_cap, "Capacity should update again");

    /* 6. Path: Extreme Allocation / Overflow Check */
    /* Attempt to reserve SIZE_MAX (or close to it) to force allocation failure or overflow check */
    /* This expects the function to catch (size * sizeof) overflow or malloc failure */
    rc = dsav_vec_reserve(&vec, (size_t)-1);
    ASSERT(rc == DSAV_VEC_ERR_OVERFLOW, "Reserve(SIZE_MAX) should fail safely");

    dsav_vec_free(&vec);
    return 0;
}

/* --- Test Case 10: Set (Safe Overwrite) --- */
int test_set(void) {
    dsav_vec vec;
    void *out_old = NULL;
    void *check_val;
    int rc;

    /* 1. Setup */
    ASSERT(dsav_vec_init(&vec) == 0, "Init failed");

    /* 2. Path: Invalid Inputs (NULLs) */
    ASSERT(dsav_vec_set((dsav_vec *)NULL, 0, VAL(1), &out_old) != 0, "Set(NULL vec) should fail");

    /* 3. Path: Bounds Checking (Empty Vector) */
    rc = dsav_vec_set(&vec, 0, VAL(1), &out_old);
    ASSERT(rc == DSAV_VEC_ERR_OUT_OF_BOUNDS, "Set on empty vector should fail");

    /* Populate: [10, 20, 30] */
    dsav_vec_push(&vec, VAL(10));
    dsav_vec_push(&vec, VAL(20));
    dsav_vec_push(&vec, VAL(30));

    /* 4. Path: Strict Bounds Checking */
    /* 'insert' allows index==count, but 'set' MUST NOT */
    rc = dsav_vec_set(&vec, 3, VAL(99), &out_old);
    ASSERT(rc == DSAV_VEC_ERR_OUT_OF_BOUNDS, "Set(index == count) should fail");

    rc = dsav_vec_set(&vec, 100, VAL(99), &out_old);
    ASSERT(rc == DSAV_VEC_ERR_OUT_OF_BOUNDS, "Set(OOB) should fail");

    /* 5. Path: Valid Set with Output Retrieval */
    /* Change index 1: 20 -> 999 */
    ASSERT(dsav_vec_set(&vec, 1, VAL(999), &out_old) == 0, "Valid Set should succeed");
    ASSERT(out_old == VAL(20), "Old value should be returned correctly");
    
    dsav_vec_at(&vec, 1, &check_val);
    ASSERT(check_val == VAL(999), "Vector content should be updated");

    /* 6. Path: Valid Set WITHOUT Output (NULL old_value ptr) */
    /* This tests if the code crashes when trying to write to *old_value */
    ASSERT(dsav_vec_set(&vec, 1, VAL(888), NULL) == 0, "Set with NULL output ptr should succeed");
    
    dsav_vec_at(&vec, 1, &check_val);
    ASSERT(check_val == VAL(888), "Content updated despite NULL output ptr");

    dsav_vec_free(&vec);
    return 0;
}

/* --- Test Case 11: Clear (Reset State) --- */
int test_clear(void) {
    dsav_vec vec;
    size_t cap_before;
    void *check_val;
    int i;

    /* 1. Setup */
    ASSERT(dsav_vec_init(&vec) == 0, "Init failed");

    /* 2. Path: NULL Safety */
    /* Since clear returns void, we just ensure it doesn't crash */
    dsav_vec_clear((dsav_vec *)NULL); 

    /* 3. Path: Clear Empty Vector */
    cap_before = vec.capacity;
    dsav_vec_clear(&vec);
    ASSERT(vec.count == 0, "Count should be 0");
    ASSERT(vec.capacity == cap_before, "Capacity should not change on empty clear");

    /* 4. Path: Clear Populated Vector */
    /* Fill with 50 items */
    for (i = 0; i < 50; i++) dsav_vec_push(&vec, VAL(i));
    
    cap_before = vec.capacity;
    ASSERT(vec.count == 50, "Setup check failed");
    ASSERT(cap_before >= 50, "Capacity sanity check failed");

    dsav_vec_clear(&vec);

    /* 5. Path: State Verification */
    ASSERT(vec.count == 0, "Count must be 0 after clear");
    ASSERT(vec.capacity == cap_before, "Capacity MUST be preserved (no free/shrink)");
    ASSERT(vec.items != NULL, "Items pointer must remain valid");

    /* 6. Path: Reuse After Clear */
    /* Ensure the pointers and memory block are still usable */
    ASSERT(dsav_vec_push(&vec, VAL(999)) == 0, "Push after clear should succeed");
    ASSERT(vec.count == 1, "Count should increment correctly");
    
    dsav_vec_at(&vec, 0, &check_val);
    ASSERT(check_val == VAL(999), "Data integrity on reused vector");

    dsav_vec_free(&vec);
    return 0;
}

int main(void) {
    printf("=== Running DSAV Vector Tests ===\n");
    
    RUN_TEST(test_lifecycle);
    RUN_TEST(test_basic_ops);
    RUN_TEST(test_growth);
    RUN_TEST(test_pop);
    RUN_TEST(test_insert);
    RUN_TEST(test_remove);
    RUN_TEST(test_null_safety);
    RUN_TEST(test_shrink);
    RUN_TEST(test_reserve);
    RUN_TEST(test_set);
    RUN_TEST(test_clear);
    
    printf("=== ALL TESTS PASSED ===\n");
    return 0;
}
