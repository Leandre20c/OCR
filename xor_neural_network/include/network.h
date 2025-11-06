#ifndef NETWORK_H
#define NETWORK_H

// ===============================
// XOR NEURON NETWORK STRUCTURE
// ===============================

typedef struct {
    // Hidden layer
    double hidden_weights[2][2];  // [neuron][entry]
    double hidden_bias[2];        // [neuron]
    double hidden_output[2];      // Then give to the output
    
    // Ouput neuron
    double output_weights[2];     // Hidden entry
    double output_bias;
    double output;
    
    // Statistics
    int training_epochs;
    double final_cost;
} XORNetwork;

/**
 * Create and initialize a XOR network
 * Weigts are randomly initalized
 */
XORNetwork* create_xor_network(void);

/**
 * Free the nerwork
 */
void destroy_xor_network(XORNetwork* net);

/**
 * Forward propagation: calcul the network output
 * net: pointer to the network
 * x1, x2: entries (0 or 1)
 * retourn: 0 or 1
 */
double forward_pass(XORNetwork* net, double x1, double x2);

/**
 * Print network state for debbuging purposes
 */
void print_network_state(XORNetwork* net);

/**
 * Test the network
 */
void test_xor_network(XORNetwork* net);

#endif
