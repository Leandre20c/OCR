#ifndef NEURON_H
#define NEURON_H

// ===============================
// MATHEMATICALS FUNCTIONS
// ===============================

/**
 * Sigmoid, transform any number 0 to 1
 * Used to transform each output to 0 or 1
 */
double sigmoid(double x);

/**
 * Sigmoid derivative
 */
double sigmoid_derivative(double x);

/**
 * Calculate output of the network
 * inputs: entry table
 * weights: weigths table
 * bias: biais of network
 * n: entry number
 */
double compute_neuron_output(double* inputs, double* weights,
                             double bias, int n);

/**
 * Details of calculs
 */
void debug_neuron(double* inputs, double* weights, double bias, int n);

#endif
