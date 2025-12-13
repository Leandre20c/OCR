#ifndef TRAINING_H
#define TRAINING_H

#include "network.h"

// ===============================
// DATA AND LEARNINGi
// ===============================

typedef struct {
    double input[2];    // x1, x2
    double expected;    // predictive output
} XORExample;

/**
 * 4 cases for training
 */
extern XORExample XOR_DATA[4];

/**
 * Train network on 1 exemple
 * net: network to train
 * example: training example
 * learning_rate: training speed (ex 0,5)
 */
void train_single_example(XORNetwork* net, XORExample example, double learning_rate);

/**
 * Train on each exemple
 * net: network to traing
 * epochs:  number of iteration
 * learning_rate: learning speed
*/
void train_xor_network(XORNetwork* net, int epochs, double learning_rate, int verbose);

/**
 * Calcul the error cost
 */
double compute_network_cost(XORNetwork* net);

/**
 * Sauve the weights of the network
 */
void save_network(XORNetwork* net, const char* filename);

/**
 * Load the weights
 */
int load_network(XORNetwork* net, const char* filename);

#endif
