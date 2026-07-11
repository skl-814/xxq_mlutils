#pragma once

#include <math.h>
#include <stdbool.h>
#include <stdint.h>
#include <string.h>

typedef struct {
    size_t size;
    size_t capacity;
    double* arr;
} Arraylf;

const size_t initial_capacity = 8;
const float resize_factor = 1.5;

typedef struct {
    size_t index;
    bool found;
} arraylf_found_result;