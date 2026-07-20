#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>

#include "func.h"
#include "matrix.h"

#include "nn.h"

/*
weight:
i_dim\neuron_dim . . . . . . . 
.
.
.
.
.

bias:
i_dim
.
.
.
.
.

*/


NeuralNetwork* NN_init(NeuralNetwork* net, const size_t *layer_sizes, const int num_layers, ActivationType activation, const double learning_rate) {
    net->num_layers = num_layers;
    net->learning_rate = learning_rate;

    net->layers = (NNLayer*) calloc(num_layers, sizeof(NNLayer));
    if (net->layers==NULL) {
        printf("Debug: cannot alloc mem for net.layers\n");
        return NULL;
    }

    for (size_t i=0;i<num_layers;i++) {
        // init weight,bias
        vMatrix_init(&net->layers[i].weight, (Mshape) {layer_sizes[i], layer_sizes[i+1]});
        vMatrix_init(&net->layers[i].bias, (Mshape) {layer_sizes[i+1], 1});
        
        if (net->layers[i].weight.data==NULL||net->layers[i].bias.data==NULL) {
            printf("Debug: cannot alloc mem for net.weight,net.bias\n");
            return NULL;
        }

        // init the weight matrix with random numbers
        for (size_t j=0;j<net->layers[i].weight.shape.lines;j++) {
            for (size_t k=0;k<net->layers[i].weight.shape.rows;k++) {
                vMatrix_set(net->layers[i].weight, (Mposition) {j, k}, 0.1*( (double)rand()/RAND_MAX - 0.5 ));
            }
        }

        // init grad_weight, grad_bias
        vMatrix_init(&net->layers[i].grad_weight, net->layers[i].weight.shape);
        vMatrix_init(&net->layers[i].grad_bias, net->layers[i].bias.shape);
        if (net->layers[i].grad_weight.data==NULL||net->layers[i].grad_bias.data==NULL) {
            printf("Debug: cannot alloc mem for net.grad_weight,net.grad_bias\n");
            return NULL;
        }

        net->layers[i].activation = activation;
    }
    return net;
}

void NN_free(NeuralNetwork* net) {
    for (size_t i=0;i<net->num_layers;i++) {
        vMatrix_free(&net->layers[i].weight);
        vMatrix_free(&net->layers[i].grad_weight);
        vMatrix_free(&net->layers[i].bias);
        vMatrix_free(&net->layers[i].grad_bias);
        vMatrix_free(&net->layers[i].input_cache);
        vMatrix_free(&net->layers[i].output_cache);
    }
    
}

vMatrix* NN_forward(NeuralNetwork* net, const vMatrix input) {
    vMatrix current = input;
    for (size_t i=0;i<net->num_layers;i++) {
        // cache layer input
        vMatrix_copy(current, &net->layers[i].input_cache);

        vMatrix output;
        vMatrix_init(&output, (Mshape) {current.shape.lines, net->layers[i].weight.shape.rows});
        
        // linear transform
        vMatrix_mul(net->layers[i].weight, current, &output);
        vMatrix_add_broadcast_lines(net->layers[i].output_cache, net->layers[i].bias, &output);

        // no-linear transform
        switch (net->layers->activation) {
            case ACTIVATION_RELU: {
                vMatrix_ReLU(output, &output);
                break;
            }
            case ACTIVATION_LEAKY_RELU: {
                vMatrix_leaky_ReLU(output, &output);
                break;
            }
            case ACTIVATION_SIGMOID: {
                vMatrix_sigmoid(output, &output);
                break;
            }
            case ACTIVATION_TANH: {
                vMatrix_tanh(output, &output);
            }
            case ACTIVATION_SIGMOD_GELU: {
                vMatrix_sigmoid_GELU(output, &output);
                break;
            }
            case ACTIVATION_SILU: {
                vMatrix_SiLU(output, &output);
                break;
            }
        
        }
        vMatrix_copy(output, &net->layers[i].output_cache);

        // free the current
        vMatrix_free(&current);
        current = output;
    }
    return &net->layers[net->num_layers-1].output_cache;
}

