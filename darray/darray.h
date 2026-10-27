#pragma once

#include <stdbool.h>
#include <string.h>

typedef struct {
    size_t size;
    size_t capacity;
    double* arr;
} Arraylf;

static size_t _array_initial_capacity = 8;
static float _array_resize_factor = 1.5;

typedef struct {
    size_t index;
    bool found;
} array_found_result;


size_t arraylf_init(Arraylf* array, size_t size);

void arraylf_clear(Arraylf* array);
void arraylf_destory(Arraylf* array);

size_t calc_new_capacity(size_t capacity, size_t ncapacity);
size_t arraylf_reserve(Arraylf* array, size_t new_capacity);

size_t arraylf_resize(Arraylf* array, size_t size);

size_t arraylf_shrink_tofit(Arraylf* array);

double arraylf_at(Arraylf array, size_t index);
double arraylf_pop_back(Arraylf* array);


size_t arraylf_push_back(Arraylf* array, const double elem);
size_t arraylf_insert(Arraylf* array, const size_t index, const double elem);
size_t arraylf_append_double_arr(Arraylf* array, const double* darr, const size_t elem_count);

size_t arraylf_erase(Arraylf array, size_t pos);

array_found_result arraylf_find(Arraylf array, const double query, const size_t start);
