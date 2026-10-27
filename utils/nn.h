#pragma once

#include "matrix.h"


typedef enum {
    ACTIVATION_RELU,
    ACTIVATION_LEAKY_RELU,
    ACTIVATION_SIGMOID,
    ACTIVATION_TANH,
    ACTIVATION_SIGMOD_GELU,
    ACTIVATION_SILU,

} ActivationType;

typedef struct {
    size_t input_size;
    size_t output_size;

    vMatrix weight;
    vMatrix bias;

    vMatrix grad_weight;
    vMatrix grad_bias;

    vMatrix input_cache;
    vMatrix _Z_cache;
    vMatrix output_cache;

    ActivationType activation;

} NNLayer;

typedef struct {
    NNLayer* layers;
    size_t num_layers;
    double learning_rate;
} NeuralNetwork;

typedef NeuralNetwork NN;
