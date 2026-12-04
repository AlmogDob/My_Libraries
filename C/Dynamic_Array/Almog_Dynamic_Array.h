/*
 * Requirements:
 *
 * - Compile as C99 or later.
 * - The header must have length, capacity, and elements fields.
 * - Pass a simple header lvalue without side effects.
 * - Indices must be integer values representable as size_t.
 * - Element types must support assignment.
 * - Custom allocation hooks must be compatible with each other and with
 *   the deallocator used by the caller.
 *
 * Allocation failures, invalid capacities, and invalid indices are fatal.
 * A zero initial capacity is allowed; the first insertion allocates storage.
 * Explicit resizing to zero is not supported.
 */

#ifndef ALMOG_DYNAMIC_ARRAY_H_
#define ALMOG_DYNAMIC_ARRAY_H_

#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

#ifndef ADA_INIT_CAPACITY
    #define ADA_INIT_CAPACITY 5
#endif

#ifndef ADA_MALLOC
    #include <stdlib.h>
    #define ADA_MALLOC malloc
#endif

#ifndef ADA_REALLOC
    #include <stdlib.h>
    #define ADA_REALLOC realloc
#endif

#ifndef ADA_FREE
    #include <stdlib.h>
    #define ADA_FREE free
#endif

#ifndef ADA_EXIT
    #include <stdlib.h>
    #define ADA_EXIT exit
    #define ADA_EXIT_FAILURE EXIT_FAILURE
    #define ADA_EXIT_SUCCESS EXIT_SUCCESS
#endif

#ifndef ADA_ASSERT
    #include <assert.h>
    #define ADA_ASSERT assert
#endif

#define ada_dprintINFO(...)                                         \
    do {                                                            \
        fprintf(stdout, "[INFO] %s:%d:\n%*sIn function '%s':\n%*s", \
                __FILE__, __LINE__, 7, "", __func__, 7, "");        \
        fprintf(stdout, __VA_ARGS__);                               \
        fputc('\n', stdout);                                        \
    } while (0)
#define ada_dprintWARNING(...)                                          \
    do {                                                                \
        fprintf(stderr, "[WARNING] %s:%d:\n%*sIn function '%s':\n%*s",  \
                __FILE__, __LINE__, 10, "", __func__, 10, "");          \
        fprintf(stderr, __VA_ARGS__);                                   \
        fputc('\n', stderr);                                            \
    } while (0)
#define ada_dprintERROR(...)                                        \
    do {                                                            \
        fprintf(stderr, "[Error] %s:%d:\n%*sIn function '%s':\n%*s",\
                __FILE__, __LINE__, 8, "", __func__, 8, "");        \
        fprintf(stderr, __VA_ARGS__);                               \
        fputc('\n', stderr);                                        \
    } while (0)

static inline void ada_internal_fail(const char *message) {
    ada_dprintERROR("%s", message); 
    ADA_EXIT(ADA_EXIT_FAILURE);
}

static inline void *ada_internal_allocate(size_t capacity, size_t element_size) {
    if (capacity > SIZE_MAX / element_size) {
        ada_internal_fail("Dynamic array allocation size overflow");
    }
    if (capacity == 0) {
        return NULL;
    }
    void *pointer = ADA_MALLOC(capacity * element_size);
    if (pointer == NULL) {
        ada_internal_fail("Dynamic array allocation failed");
    }
    return pointer;
}

static inline void *ada_internal_resize(void *pointer, size_t length, size_t capacity, size_t element_size) {
    if (capacity == 0 || capacity < length || capacity > SIZE_MAX / element_size) {
        ada_internal_fail("Invalid dynamic array capacity");
    }
    void *new_pointer = ADA_REALLOC(pointer, capacity * element_size);
    if (new_pointer == NULL) {
        ada_internal_fail("Dynamic array allocation failed");
    }
    return new_pointer;
}

static inline size_t ada_internal_grown_capacity(size_t capacity, size_t element_size) {
    size_t max_capacity = SIZE_MAX / element_size;
    if (capacity >= max_capacity) {
        ada_internal_fail("Dynamic array capacity overflow");
    }
    size_t increase = capacity / 2 + 1;
    if (increase > max_capacity - capacity) {
        return max_capacity;
    }
    return capacity + increase;
}

#define ada_init_array(type, header)                        \
    do {                                                    \
        size_t ada_internal_capacity = (ADA_INIT_CAPACITY); \
        ADA_FREE((header).elements);                        \
        (header).elements = (type *)ada_internal_allocate(  \
            ada_internal_capacity, sizeof(type));           \
        (header).length = 0;                                \
        (header).capacity = ada_internal_capacity;          \
    } while (0)

#define ada_resize(type, header, new_capacity)                          \
    do {                                                                \
        size_t ada_internal_capacity = (new_capacity);                  \
        (header).elements = (type *)ada_internal_resize(                \
            (header).elements, (header).length, ada_internal_capacity,  \
            sizeof(type));                                              \
        (header).capacity = ada_internal_capacity;                      \
    } while (0)

#define ada_append(type, header, value)                                     \
    do {                                                                    \
        type ada_internal_value = (value);                                  \
        if ((header).length == (header).capacity) {                         \
            size_t ada_internal_capacity = ada_internal_grown_capacity(     \
                (header).capacity, sizeof(type));                           \
            (header).elements = (type *)ada_internal_resize(                \
                (header).elements, (header).length, ada_internal_capacity,  \
                sizeof(type));                                              \
            (header).capacity = ada_internal_capacity;                      \
        }                                                                   \
        (header).elements[(header).length] = ada_internal_value;            \
        (header).length++;                                                  \
    } while (0)

#define ada_insert(type, header, value, index)                                  \
    do {                                                                        \
        size_t ada_internal_index = (size_t)(index);                            \
        if (ada_internal_index > (header).length) {                             \
            ada_internal_fail("Dynamic array insertion index out of bounds");   \
        }                                                                       \
        type ada_internal_value = (value);                                      \
        if ((header).length == (header).capacity) {                             \
            size_t ada_internal_capacity = ada_internal_grown_capacity(         \
                (header).capacity, sizeof(type));                               \
            (header).elements = (type *)ada_internal_resize(                    \
                (header).elements, (header).length, ada_internal_capacity,      \
                sizeof(type));                                                  \
            (header).capacity = ada_internal_capacity;                          \
        }                                                                       \
        for (size_t ada_internal_i = (header).length;                           \
            ada_internal_i > ada_internal_index; ada_internal_i--) {            \
            (header).elements[ada_internal_i] =                                 \
                (header).elements[ada_internal_i - 1];                          \
        }                                                                       \
        (header).elements[ada_internal_index] = ada_internal_value;             \
        (header).length++;                                                      \
    } while (0)

#define ada_insert_unordered(type, header, value, index)                        \
    do {                                                                        \
        size_t ada_internal_index = (size_t)(index);                            \
        if (ada_internal_index > (header).length) {                             \
            ada_internal_fail("Dynamic array insertion index out of bounds");   \
        }                                                                       \
        type ada_internal_value = (value);                                      \
        if ((header).length == (header).capacity) {                             \
            size_t ada_internal_capacity = ada_internal_grown_capacity(         \
                (header).capacity, sizeof(type));                               \
            (header).elements = (type *)ada_internal_resize(                    \
                (header).elements, (header).length, ada_internal_capacity,      \
                sizeof(type));                                                  \
            (header).capacity = ada_internal_capacity;                          \
        }                                                                       \
        if (ada_internal_index < (header).length) {                             \
            (header).elements[(header).length] =                                \
                (header).elements[ada_internal_index];                          \
        }                                                                       \
        (header).elements[ada_internal_index] = ada_internal_value;             \
        (header).length++;                                                      \
    } while (0)

#define ada_remove(type, header, index)                                     \
    do {                                                                    \
        size_t ada_internal_index = (size_t)(index);                        \
        if (ada_internal_index >= (header).length) {                        \
            ada_internal_fail("Dynamic array removal index out of bounds"); \
        }                                                                   \
        for (size_t ada_internal_i = ada_internal_index;                    \
            ada_internal_i < (header).length - 1; ada_internal_i++) {       \
            (header).elements[ada_internal_i] =                             \
                (header).elements[ada_internal_i + 1];                      \
        }                                                                   \
        (header).length--;                                                  \
    } while (0)

#define ada_remove_unordered(type, header, index)                           \
    do {                                                                    \
        size_t ada_internal_index = (size_t)(index);                        \
        if (ada_internal_index >= (header).length) {                        \
            ada_internal_fail("Dynamic array removal index out of bounds"); \
        }                                                                   \
        (header).elements[ada_internal_index] =                             \
            (header).elements[(header).length - 1];                         \
        (header).length--;                                                  \
    } while (0)

#endif /* ALMOG_DYNAMIC_ARRAY_H_ */