#include "../include/neuron.h"
#include "../include/network.h"
#include "../include/training.h"
#include <stdlib.h>
#include <stdio.h>
#include <string.h>

int main(int argc, char* argv[])
{
    // Default parameters
    int epochs = 50000;
    double learning_rate = 0.5;
    int verbose = 0;
    char* save_file = "xor_network.dat";
    
    // Handle command line arguments
    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "-e") == 0 && i + 1 < argc) {
            epochs = atoi(argv[i + 1]);
            i++;
        }
        else if (strcmp(argv[i], "-lr") == 0 && i + 1 < argc) {
            learning_rate = atof(argv[i + 1]);
            i++;
        }
        else if (strcmp(argv[i], "-v") == 0) {
            verbose = 1;
        }
        else if (strcmp(argv[i], "-h") == 0) {
            printf("Usage: %s [-e epochs] [-lr rate] [-v]\n", argv[0]);
            printf("  -e epochs    : Number of epochs (default: 50000)\n");
            printf("  -lr rate     : Learning rate (default: 0.5)\n");
            printf("  -v           : Verbose mode\n");
            printf("\nExample: ./train -e 100000 -lr 0.3\n");
            return 0;
        }
    }
    
    printf("\n╔════════════════════════════════════╗\n");
    printf("║      XOR NETWORK TRAINING          ║\n");
    printf("╚════════════════════════════════════╝\n\n");
    
    printf("Configuration:\n");
    printf("  - Epochs: %d\n", epochs);
    printf("  - Learning rate: %.2f\n\n", learning_rate);
    
    // Create network
    XORNetwork* xor_network = create_xor_network();
    
    printf("Before training:\n");
    test_xor_network(xor_network);
    
    printf("\nTraining in progress...\n");
    train_xor_network(xor_network, epochs, learning_rate, verbose);
    printf("\nTraining completed!\n\n");
    
    printf("After training:\n");
    test_xor_network(xor_network);
    
    // Save network
    save_network(xor_network, save_file);
    printf("\nNetwork saved to: %s\n", save_file);
    
    destroy_xor_network(xor_network);

    return 0;
}
