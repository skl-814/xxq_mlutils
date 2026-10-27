#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>

#include "func.h"
#include "matrix.h"
// #include "smath.h"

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

        // temp store and cache layer output
        vMatrix output;
        vMatrix_init(&output, (Mshape) {current.shape.lines, net->layers[i].weight.shape.rows});
        
        // linear transform
        vMatrix_mul(net->layers[i].weight, current, &output);
        vMatrix_add_broadcast_lines(net->layers[i].output_cache, net->layers[i].bias, &output);

        vMatrix_init(&net->layers[i]._Z_cache, output.shape);
        vMatrix_copy(output, &net->layers[i]._Z_cache);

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
                break;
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

/*
z = w*x +b
a = unlinear(z)
loss_mse = (a-y)^2
         X,   activation', loss'
dC/dw = dz/dw * da/dz * dC/da
dz/dw = x,
da/dz = activation'
dC/da = loss' ,or 2*(a-y)
*/
vMatrix NN_backword(NeuralNetwork* net, const vMatrix target, const vMatrix loss_grad) {
    vMatrix dA = loss_grad;
    for (size_t i=net->num_layers-1;i>=0;i--) {
        vMatrix dZ;
        vMatrix_init(&dZ, net->layers[i].output_cache.shape);

        switch (net->layers->activation) {
            case ACTIVATION_RELU: {
                vMatrix_apply_elementwise(net->layers[i]._Z_cache, &dZ, grad_ReLU);
                break;
            }
            case ACTIVATION_LEAKY_RELU: {
                vMatrix_apply_elementwise(net->layers[i]._Z_cache, &dZ, grad_leaky_ReLU);
                break;
            }
            case ACTIVATION_SIGMOID: {
                vMatrix_apply_elementwise(net->layers[i]._Z_cache, &dZ, grad_sigmoid);
                break;
            }
            case ACTIVATION_TANH: {
                vMatrix_apply_elementwise(net->layers[i]._Z_cache, &dZ, grad_tanh);
                break;
            }
            case ACTIVATION_SIGMOD_GELU: {
                vMatrix_apply_elementwise(net->layers[i]._Z_cache, &dZ, grad_sigmoid_GELU);
                break;
            }
            case ACTIVATION_SILU: {
                vMatrix_apply_elementwise(net->layers[i]._Z_cache, &dZ, grad_SiLU);
                break;
            }
        }
        vMatrix_handmard_mul(dA, dZ, &dZ);

        // dW
        vMatrix dX;
        vMatrix_init(&dX, net->layers[i].input_cache.shape);
        vMatrix_grad_mul(net->layers[i].input_cache, net->layers[i].weight, dZ, &net->layers[i].grad_weight, &dX, &net->layers[i].grad_bias);

        // calc the dA for prev layer
        // vMatrix dA_prev;
        // vMatrix_init(&dA_prev, net->layers[i].input_cache.shape);
        // // dZ*W^t

        // vMatrix dW_t;
        // vMatrix_init(&dW_t, (Mshape) {net->layers[i].weight.shape.rows, net->layers[i].weight.shape.lines});
        // vMatrix_transpose(net->layers[i].weight, &dW_t);

        // vMatrix_mul(dZ, dW_t, &dA_prev);

        // vMatrix_free(&dW_t);

        // free res
        vMatrix_free(&dZ);

        if (i!=net->num_layers-1) { // avoid free external ptr
            vMatrix_free(&dA);
        }
        

        dA = dX;

    }
    return dA;
}

void NN_update(NeuralNetwork* net) {
    const double learning_rate = net->learning_rate;
    for (size_t k=0;k<net->num_layers;k++) {
        NNLayer* layer = &net->layers[k];
        // update weights
        for (size_t i=0;i<layer->weight.shape.lines;i++) {
            for (size_t j=0;j<layer->weight.shape.rows;j++) {
                double weight = layer->weight.data[layer->weight.shape.rows*i + j];
                double grad = layer->grad_weight.data[layer->weight.shape.rows*i + j];
                vMatrix_set(layer->weight, (Mposition) {i, j}, weight - learning_rate * grad);
            }
        }
        // update bias
        for (size_t i=0;i<layer->bias.shape.lines;i++) {
            for (size_t j=0;j<layer->bias.shape.rows;j++) {
                double bias = layer->bias.data[layer->bias.shape.rows*i + j];
                double grad = layer->grad_bias.data[layer->grad_bias.shape.rows*i + j];
                vMatrix_set(layer->bias, (Mposition) {i ,j}, bias - learning_rate * grad);
            }
        }
    }
}