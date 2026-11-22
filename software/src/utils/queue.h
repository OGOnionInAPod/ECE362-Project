#include <stddef.h>

#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wunused-macros" // If you don't use every function you get a warning. Annoying
/*
 *  Defines a buffer and set of functions for interacting with said buffer
 *  such that it behaves as a queue.
 *  
 *  QUEUE_SIZE:     The maximum number of elements the queue should be able to hold 
 * 
 *  ELEMENT_TYPE:   The concrete type of an element of this queue
 * 
 *  INSTANCE_NAME:  A unique prefix for generating the user-facing functions
 */
#define QUEUE(QUEUE_SIZE, ELEMENT_TYPE, INSTANCE_NAME)                                                    \
    static ELEMENT_TYPE INSTANCE_NAME##_BUF[QUEUE_SIZE];                                                  \
                                                                                                          \
    static size_t INSTANCE_NAME##_HEAD = 0;                                                               \
    static size_t INSTANCE_NAME##_TAIL = 0;                                                               \
                                                                                                          \
    static bool INSTANCE_NAME##_FULL_FLAG = false;                                                        \
                                                                                                          \
    static size_t INSTANCE_NAME##_CAPACITY() {                                                            \
        return QUEUE_SIZE;                                                                                \
    }                                                                                                     \
                                                                                                          \
    static size_t INSTANCE_NAME##_OCCUPANCY() {                                                           \
        if (INSTANCE_NAME##_HEAD > INSTANCE_NAME##_TAIL) {                                                \
            return INSTANCE_NAME##_HEAD - INSTANCE_NAME##_TAIL;                                           \
        } else if (INSTANCE_NAME##_HEAD < INSTANCE_NAME##_TAIL) {                                         \
            return QUEUE_SIZE - INSTANCE_NAME##_TAIL + INSTANCE_NAME##_HEAD - 1;                          \
        } else {                                                                                          \
            return 0;                                                                                     \
        }                                                                                                 \
    }                                                                                                     \
                                                                                                          \
    static bool INSTANCE_NAME##_IS_EMPTY() {                                                              \
        return (INSTANCE_NAME##_HEAD == INSTANCE_NAME##_TAIL) & !INSTANCE_NAME##_FULL_FLAG;               \
    }                                                                                                     \
                                                                                                          \
    static bool INSTANCE_NAME##_IS_FULL() {                                                               \
        return INSTANCE_NAME##_FULL_FLAG;                                                                 \
    }                                                                                                     \
                                                                                                          \
    static bool INSTANCE_NAME##_PUSH(ELEMENT_TYPE IN) {                                                   \
        if (INSTANCE_NAME##_IS_FULL()) { return false; }                                                  \
        INSTANCE_NAME##_BUF[INSTANCE_NAME##_HEAD] = IN;                                                   \
        INSTANCE_NAME##_HEAD = ((INSTANCE_NAME##_HEAD + 1) % QUEUE_SIZE);                                 \
        if (INSTANCE_NAME##_HEAD == INSTANCE_NAME##_TAIL) {                                               \
            INSTANCE_NAME##_FULL_FLAG = true;                                                             \
        }                                                                                                 \
        return true;                                                                                      \
    }                                                                                                     \
                                                                                                          \
    static bool INSTANCE_NAME##_BACK(ELEMENT_TYPE * OUT) {                                                \
        if (INSTANCE_NAME##_IS_EMPTY()) { return false; }                                                 \
        if (INSTANCE_NAME##_HEAD == 0) {                                                                  \
            *OUT = INSTANCE_NAME##_BUF[QUEUE_SIZE-1];                                                     \
        } else {                                                                                          \
            *OUT = INSTANCE_NAME##_BUF[INSTANCE_NAME##_HEAD - 1];                                         \
        }                                                                                                 \
        return true;                                                                                      \
    }                                                                                                     \
                                                                                                          \
    static bool INSTANCE_NAME##_POP(ELEMENT_TYPE * OUT) {                                                 \
        if (INSTANCE_NAME##_IS_EMPTY()) { return false; }                                                 \
        *OUT = INSTANCE_NAME##_BUF[INSTANCE_NAME##_TAIL];                                                 \
        INSTANCE_NAME##_TAIL = ((INSTANCE_NAME##_TAIL + 1) % QUEUE_SIZE);                                 \
        INSTANCE_NAME##_FULL_FLAG = false;                                                                \
        return true;                                                                                      \
    }                                                                                                     \
                                                                                                          \
    static bool INSTANCE_NAME##_FRONT(ELEMENT_TYPE * OUT) {                                               \
        if (INSTANCE_NAME##_IS_EMPTY()) { return false; }                                                 \
        *OUT = INSTANCE_NAME##_BUF[INSTANCE_NAME##_TAIL];                                                 \
        return true;                                                                                      \
    }                                                                                                     \

#pragma GCC diagnostic pop