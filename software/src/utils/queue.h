#include <stddef.h>
#include <stdbool.h>

#include "hardware/sync.h"

#define IF_1(true_branch, false_branch) true_branch
#define IF_0(true_branch, false_branch) false_branch

#define CONCAT_IMPL(a, b) a##b
#define CONCAT(a, b) CONCAT_IMPL(a, b)

#define STATIC_IF(cond, true_branch, false_branch) \
    CONCAT(IF_, cond)(true_branch, false_branch)

#define ALLOCATE_ALIGNED(QUEUE_SIZE, ELEMENT_TYPE, NAME)                                                                    \
    static_assert((QUEUE_SIZE & (QUEUE_SIZE - 1)) == 0, "QUEUE_SIZE must be a power of 2");                                 \
    static_assert((sizeof(ELEMENT_TYPE) & (sizeof(ELEMENT_TYPE) - 1)) == 0, "Size of ELEMENT_TYPE must be a power of 2");   \
    static ELEMENT_TYPE NAME##_BUF[QUEUE_SIZE] __attribute__((aligned(QUEUE_SIZE * sizeof(ELEMENT_TYPE))));

#define ALLOCATE_UNALIGNED(QUEUE_SIZE, ELEMENT_TYPE, NAME)                                                                  \
    static ELEMENT_TYPE NAME##_BUF[QUEUE_SIZE];

/*
 *  Defines a buffer and set of functions for interacting with said buffer
 *  such that it behaves as a queue.
 *  
 *  QUEUE_SIZE:     The maximum number of elements the queue should be able to hold 
 * 
 *  ELEMENT_TYPE:   The concrete type of an element of this queue
 * 
 *  NAME:  A unique prefix for generating the user-facing functions
 */
#define QUEUE(QUEUE_SIZE, ELEMENT_TYPE, NAME, ALIGNMENT)                                                                    \
    STATIC_IF(ALIGNMENT,                                                                                                    \
        ALLOCATE_ALIGNED(QUEUE_SIZE, ELEMENT_TYPE, NAME),                                                                   \
        ALLOCATE_UNALIGNED(QUEUE_SIZE, ELEMENT_TYPE, NAME)                                                                  \
    );                                                                                                                      \
                                                                                                                            \
    static volatile uint32_t NAME##_HEAD, NAME##_TAIL;                                                                      \
                                                                                                                            \
    static inline size_t NAME##_CAPACITY (void) { return QUEUE_SIZE;                            }                           \
    static inline size_t NAME##_OCCUPANCY(void) { return (uint32_t)(NAME##_HEAD - NAME##_TAIL); }                           \
    static inline bool   NAME##_IS_EMPTY (void) { return (NAME##_HEAD == NAME##_TAIL);          }                           \
    static inline bool   NAME##_IS_FULL  (void) { return (NAME##_OCCUPANCY() == QUEUE_SIZE);    }                           \
                                                                                                                            \
    static inline bool NAME##_PUSH(ELEMENT_TYPE IN) {                                                                       \
        if (NAME##_IS_FULL()) { return false; }                                                                             \
        NAME##_BUF[NAME##_HEAD & (QUEUE_SIZE - 1)] = IN;                                                                    \
        __dmb();                                                                                                            \
        NAME##_HEAD++;                                                                                                      \
        return true;                                                                                                        \
    }                                                                                                                       \
                                                                                                                            \
    static inline bool NAME##_POP(ELEMENT_TYPE * OUT) {                                                                     \
        if (NAME##_IS_EMPTY()) { return false; }                                                                            \
        *OUT = NAME##_BUF[NAME##_TAIL & (QUEUE_SIZE - 1)];                                                                  \
        __dmb();                                                                                                            \
        NAME##_TAIL++;                                                                                                      \
        return true;                                                                                                        \
    }                                                                                                                       \
                                                                                                                            \
    static inline bool NAME##_FRONT(ELEMENT_TYPE * OUT) {                                                                   \
        if (NAME##_IS_EMPTY()) { return false; }                                                                            \
        *OUT = NAME##_BUF[NAME##_TAIL & (QUEUE_SIZE - 1)];                                                                  \
        return true;                                                                                                        \
    }                                                                                                                       \
                                                                                                                            \
    static inline ELEMENT_TYPE *NAME##_FRONT_PTR(void) {                                                                    \
        return NAME##_IS_EMPTY() ? NULL : &NAME##_BUF[NAME##_TAIL & (QUEUE_SIZE - 1)];                                      \
    }                                                                                                                       \
                                                                                                                            \
    static inline bool NAME##_BACK(ELEMENT_TYPE * OUT) {                                                                    \
        if (NAME##_IS_EMPTY()) { return false; }                                                                            \
        *OUT = NAME##_BUF[NAME##_HEAD & (QUEUE_SIZE - 1)];                                                                  \
        return true;                                                                                                        \
    }                                                                                                                       \
                                                                                                                            \
    static inline ELEMENT_TYPE *NAME##_BACK_PTR(void) {                                                                     \
        return NAME##_IS_EMPTY() ? NULL : &NAME##_BUF[NAME##_HEAD & (QUEUE_SIZE - 1)];                                      \
    }
