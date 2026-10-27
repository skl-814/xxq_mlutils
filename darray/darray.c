#include <math.h>
#include <stdlib.h>
#include <stdio.h>

#include "darray.h"

// void _arraylf_init(Arraylf* array) {
//     array->arr = NULL;
//     array->capacity = 0;
//     array->size = 0;
// }

size_t arraylf_init(Arraylf* array, size_t capacity) {
    //
    // if (array->arr!=NULL) {
    //     // if there is a array has already init, we clean the memory and mallc for new
    //     free(array->arr);

    // }
    // don't auto free mem to avoid wild ptr from statement like `arraylf array`(array.arr is unknown)
    array->size = 0;

    if (capacity<=0) {
        capacity = _array_initial_capacity; //default to 8
    }
    

    array->arr = (double*) calloc(capacity, sizeof(double));

    if (array->arr==NULL) {
        printf("Debug: cannot malloc memory for Arraylf, capacity set to 0\n");

        array->capacity = 0;
        return array->capacity;
    }

    array->capacity = capacity;
    return array->capacity; // indicator for sucessful malloc
   
}

void arraylf_clear(Arraylf* array) {
    array->size = 0;
}

void arraylf_destory(Arraylf* array) {
    free(array->arr);
    array->capacity = 0;
    array->size = 0;
}

size_t calc_new_capacity(size_t capacity, size_t ncapacity) {
    size_t new_capacity = capacity * _array_resize_factor;
    while (ncapacity > new_capacity && new_capacity*_array_resize_factor < new_capacity) { // also test to prevent bigger tha SIZE_MAX
        new_capacity *= _array_resize_factor; // increase newcapacity to fit the required size
    }
    if (new_capacity*_array_resize_factor < new_capacity) {
        printf("Debug: the required capacity ( %zu ) is biggger than SIZE_MAX\n", ncapacity);
    }
    return new_capacity;
}

// return new array.capacity
size_t arraylf_reserve(Arraylf* array, size_t new_capacity) {
    double* ptr = (double*) realloc(array->arr, new_capacity* sizeof(double));
    if (ptr==NULL) {
        printf("Debug: cannot reserve mem for Arraylf\n");
        return array->capacity;
    }
    array->capacity = new_capacity;
    return array->capacity;
}

// return new array.size
size_t arraylf_resize(Arraylf* array, size_t size) {
    if (size < array->size) {
        array->size = size;

    } else if (size > array->size) {
        //
        // printf("Info:resized to %zu\n", size);
        //
        size_t new_capacity = array->capacity;
        while (size > new_capacity && new_capacity*_array_resize_factor > new_capacity) { // also test to prevent bigger tha SIZE_MAX
            new_capacity *= _array_resize_factor; // increase new_capacity to fit the required size
        }
        if (new_capacity*_array_resize_factor < new_capacity) {
            printf("Info: the required capacity is bigger than size_t, set new_capacity = size\n");
            new_capacity = size;
        }
        
        if ( !(array->size<_array_initial_capacity) ) { // avoid realloc if new size is smaller than _array_initial_capacity
            double* ptr = (double*) realloc(array->arr, new_capacity* sizeof(double));
            if (ptr==NULL) {
                printf("Debug: cannot resize the Arraylf for bigger size as realloc failed\n");
                return array->size;
            }
            array->arr = ptr;
        }
        
        array->size = size;        
        array->capacity = new_capacity;
    }

    return array->size;
}

// return new array.capacity
// it doesn't process with the situation that array.size>array.capacity
size_t arraylf_shrink_tofit(Arraylf* array) {
    if (array->size < array->capacity) {
        double* ptr = (double*) realloc(array->arr, array->size* sizeof(double));
        if (ptr==NULL) {
            printf("Debug: cannot shrink arraylf as realloc failed\n");
            return array->capacity;
        }
        array->capacity = array->size;
        array->arr = ptr;
    }
    return array->capacity;
}

double arraylf_at(Arraylf array, size_t index) {
    if (index < array.size && index >= 0) {
        return array.arr[index];
    }
    printf("Debug: using incorect index to get element: index= %zu (need >=0, <%zu)\n", index, array.size);
    return 0; // default return 0 for inexisting element
}

double* arraylf_at_p(Arraylf array, size_t index) {
    if (index < array.size) {//size_t is unsigned,skip test index >= 0
        return &array.arr[index];
    }
    printf("Debug: using incorect index to get element: index= %zu (> %zu), bigger than size\n", index, array.size);
    return NULL; // default return 0 for inexisting element
}

array_found_result arraylf_find(Arraylf array, const double query, const size_t start) {
    array_found_result rt = {0};
    for (size_t i=start;i<array.size;i++) {
        if (fabs(array.arr[i]-query)<1e-6) {
            rt.found = 1;
            rt.index = i;
            return rt;
        }
    }
    return rt; // rt = {0 , false}
}

// rerturn the index of the new element.
size_t arraylf_push_back(Arraylf* array, const double elem) {
    size_t index = array->size;
    size_t prev_size = array->size;

    size_t newsize = arraylf_resize(array, array->size+1);
    if (newsize == prev_size) { // failed to push back
        printf("Debug: failed to push element to the back of arraylf: failed to resize the array\n");
        printf("prev_size=%zu, newsize=%zu\n", prev_size,newsize);
        return 0;
    }

    array->arr[index] = elem;

    return index;

}

// pop out at the back of arraylf and return it's value
double arraylf_pop_back(Arraylf* array) {
    double poped_elem = array->arr[array->size-1];
    array->size--;
    return poped_elem;
}

// return index of inserted element
size_t arraylf_insert(Arraylf* array, const size_t index, const double elem) {
    size_t newsize = arraylf_resize(array, array->size+1);
    if (newsize == array->size) {
        printf("Debug: failed to insert element to the back of arraylf: failed to resize the array\n");
        return 0;
    }
    // move the elements
    for (size_t i=array->size;i>index;i++) {
        array->arr[i] = array->arr[i-1];
    }
    // insert
    array->arr[index] = elem;
    return index;
}

// erase the elements before pos. (pos is also included in the array after this operation)
// if pos > array.size, array.size will be set to 0
// return the new array.size
size_t arraylf_erase(Arraylf array, size_t pos) {
    if (pos > array.size-1) {
        printf("Debug: a abnormal pos(bigger than size of array %zu) is required: %zu . clear all elements of array\n", array.size, pos);
        array.size = 0;
        return array.size;
    }
    size_t newsize = array.size - pos;
    for (size_t i=0;i<pos+1;i++) {
        array.arr[i] = array.arr[i+pos];
    }
    array.size = newsize;
    return newsize;
}

size_t arraylf_append_double_arr(Arraylf* array, const double* darr, const size_t elem_count) {
    arraylf_resize(array, array->size+elem_count);
    memcpy(array->arr+array->size, darr, elem_count* sizeof(double));
    return array->size;
}