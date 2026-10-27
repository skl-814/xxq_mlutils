#pragma once

#include <stdbool.h>
#include <string.h>
#include <math.h>
#include <stdlib.h>
#include <stdio.h>

const size_t _array_initial_capacity = 8;
const float _array_resize_factor = 1.5;
#define _abs(x) x>0 ? x : -x

typedef struct {
    size_t index;
    bool found;
} array_found_result;

static size_t calc_new_capacity(size_t capacity, size_t ncapacity) {
    size_t new_capacity = capacity * _array_resize_factor;
    while (ncapacity > new_capacity && new_capacity*_array_resize_factor < new_capacity) { /* also test to prevent bigger tha SIZE_MAX */
        new_capacity *= _array_resize_factor; /* increase new_capacity to fit the required size */
    }
    if (new_capacity*_array_resize_factor < new_capacity) {
        printf("Debug: the required capacity ( %zu ) is biggger than SIZE_MAX\n", ncapacity);
    }
    return new_capacity;
}

#define DEFINE_VECTOR(TYPE) \
\
typedef struct { \
    size_t size; \
    size_t capacity; \
    TYPE* arr; \
} Array_##TYPE; \
\
static inline size_t Array_##TYPE##_init(Array_##TYPE * array, size_t capacity) { \
    \
\
    array->size = 0; \
    if (capacity<=0) { \
        capacity = _array_initial_capacity; /*default to 8*/ \
    } \
\
    array->arr = (TYPE*) calloc(capacity, sizeof(TYPE)); \
\
    if (array->arr==NULL) { \
        printf("Debug: cannot malloc memory for Array, capacity set to 0\n"); \
\
        array->capacity = 0; \
        return array->capacity; \
    } \
\
    array->capacity = capacity; \
    return array->capacity; /* indicator for sucessful malloc*/ \
    \
} \
\
static inline void Array_##TYPE##_clear(Array_##TYPE * array) { \
    array->size = 0; \
} \
\
static inline void Array_##TYPE##_destroy(Array_##TYPE * array) { \
    free(array->arr); \
    array->capacity = 0; \
    array->size = 0; \
} \
\
/* return new array.capacity */ \
static inline size_t Array_##TYPE##_reserve(Array_##TYPE * array, size_t new_capacity) { \
    TYPE* ptr = (TYPE*) realloc(array->arr, new_capacity * sizeof(TYPE)); \
    if (ptr==NULL) { \
        printf("Debug: cannot reserve mem for Array\n"); \
        return array->capacity; \
    } \
    array->capacity = new_capacity; \
    return array->capacity; \
} \
\
/* return new array.size */ \
static size_t Array_##TYPE##_resize(Array_##TYPE * array, size_t size) { \
    if (size <= array->size) { \
        array->size = size; \
\
    } else if (size > array->size) { \
        size_t new_capacity = array->capacity; \
        while (size > new_capacity && new_capacity*_array_resize_factor > new_capacity) { /* also test to prevent bigger tha SIZE_MAX */ \
            new_capacity *= _array_resize_factor; /* increase new_capacity to fit the required size */ \
        } \
        if (new_capacity*_array_resize_factor < new_capacity) { \
            printf("Info: the required capacity is bigger than size_t, set new_capacity = size\n"); \
            new_capacity = size; \
        } \
        \
        if ( !(array->size < _array_initial_capacity) ) { /* avoid realloc if new size is smaller than initial_capacity */ \
            TYPE* ptr = (TYPE*) realloc(array->arr, new_capacity* sizeof(TYPE)); \
            if (ptr==NULL) { \
                printf("Debug: cannot resize the Array for bigger size as realloc failed\n"); \
                return array->size; \
            } \
            array->arr = ptr; \
        } \
        array->size = size; \
        array->capacity = new_capacity; \
    } \
\
    return array->size; \
} \
\
/* return new array.capacity */ \
/* it doesn't process with the situation that array.size>array.capacity */ \
static inline size_t Array_##TYPE##_shrink_tofit(Array_##TYPE * array) { \
    if (array->size < array->capacity) { \
        TYPE* ptr = (TYPE*) realloc(array->arr, array->size* sizeof(TYPE)); \
        if (ptr==NULL) { \
            printf("Debug: cannot shrink Array as realloc failed\n"); \
            return array->capacity; \
        } \
        array->capacity = array->size; \
        array->arr = ptr; \
    } \
    return array->capacity; \
} \
\
static inline TYPE Array_##TYPE##_at(Array_##TYPE array, size_t index) { \
    if (index < array.size && index >= 0) { \
        return array.arr[index]; \
    } \
    printf("Debug: using incorect index to get element: index= %zu (need >=0, <%zu)\n", index, array.size); \
    return 0; /* default return 0 for inexisting element */ \
} \
\
static inline TYPE* Array_##TYPE##_at_p(Array_##TYPE array, size_t index) { \
    if (index < array.size) { /* size_t is unsigned,skip test index >= 0 */ \
        return &array.arr[index]; \
    } \
    printf("Debug: using incorect index to get element: index= %zu (> %zu), bigger than size\n", index, array.size); \
    return NULL; /* default return 0 for inexisting element */ \
} \
\
static array_found_result Array_##TYPE##_find(Array_##TYPE array, const TYPE query, const size_t start) { \
    array_found_result rt = {0}; \
    for (size_t i=start;i<array.size;i++) { \
        if (_abs(array.arr[i]-query)<1e-6) { \
            rt.found = 1; \
            rt.index = i; \
            return rt; \
        } \
    } \
    return rt; /* rt = {0 , false} */ \
} \
\
/* return the index of the new element.*/ \
static inline size_t Array_##TYPE##_push_back(Array_##TYPE * array, const TYPE elem) { \
    size_t index = array->size; \
        size_t prev_size = array->size; \
\
    size_t newsize = Array_##TYPE##_resize(array, array->size+1); \
    if (newsize == prev_size) { /* failed to push back*/ \
        printf("Debug: failed to push element to the back of Array: failed to resize the array\n"); \
        printf("prev_size=%zu, newsize=%zu\n", prev_size,newsize); \
        return 0; \
    } \
\
    array->arr[index] = elem; \
\
    return index; \
\
} \
\
/* pop out at the back of Array and return it's value */ \
static inline TYPE Array_##TYPE##_pop_back(Array_##TYPE * array) { \
    TYPE poped_elem = array->arr[array->size-1]; \
    array->size--; \
    return poped_elem; \
} \
\
/* return index of inserted element */ \
static size_t Array_##TYPE##_insert(Array_##TYPE * array, const size_t index, const TYPE elem) { \
    size_t newsize = Array_##TYPE##_resize(array, array->size+1); \
    if (newsize == array->size) { \
        printf("Debug: failed to insert element to the back of Array: failed to resize the array\n"); \
        return 0; \
    } \
    /* move the elements */ \
    for (size_t i=array->size;i>index;i++) { \
        array->arr[i] = array->arr[i-1]; \
    } \
    /* insert */ \
    array->arr[index] = elem; \
    return index; \
} \
\
/* erase the elements before pos. (pos is also included in the array after this operation) */ \
/* if pos > array.size, array.size will be set to 0 */ \
/* return the new array.size */ \
\
static size_t Array_##TYPE##_erase(Array_##TYPE array, size_t pos) { \
    if (pos > array.size-1) { \
        printf("Debug: a abnormal pos(bigger than size of array %zu) is required: %zu . clear all elements of array\n", array.size, pos); \
        array.size = 0; \
        return array.size; \
    } \
    size_t newsize = array.size - pos; \
    for (size_t i=0;i<pos+1;i++) { \
        array.arr[i] = array.arr[i+pos]; \
    } \
    array.size = newsize; \
    return newsize; \
} \
\
static inline size_t Array_##TYPE##_append_TYPE_arr(Array_##TYPE * array, const TYPE* darr, const size_t elem_count) { \
    Array_##TYPE##_resize(array, array->size+elem_count); \
    memcpy(array->arr+array->size, darr, elem_count* sizeof(TYPE)); \
    return array->size; \
}