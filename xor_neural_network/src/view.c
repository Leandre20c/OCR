#include "../include/neuron.h"
#include "../include/network.h"
#include "../include/training.h"
#include <stdlib.h>
#include <stdio.h>

void print_detailed_network(XORNetwork* net)
{
    printf("\n╔════════════════════════════════════════════════════════╗\n");
    printf("║            XOR NETWORK ARCHITECTURE                    ║\n");
    printf("╚════════════════════════════════════════════════════════╝\n\n");
    
    printf("  Input A ──┐\n");
    printf("            ├──> [H1] ──┐\n");
    printf("  Input B ──┤           ├──> [Output]\n");
    printf("            └──> [H2] ──┘\n\n");
    
    printf("╔════════════════════════════════════════════════════════╗\n");
    printf("║                  HIDDEN LAYER                          ║\n");
    printf("╚════════════════════════════════════════════════════════╝\n\n");
    
    for (int i = 0; i < 2; i++) {
        printf("  Neuron H%d:\n", i+1);
        printf("    ├─ Weight A → H%d : %+.6f\n", i+1, 
                net->hidden_weights[i][0]);

        printf("    ├─ Weight B → H%d : %+.6f\n", i+1, 
                net->hidden_weights[i][1]);

        printf("    └─ Bias          : %+.6f\n", net->hidden_bias[i]);
        if (net->hidden_output[i] != 0.0) {
            printf("       Last output: %.6f\n", net->hidden_output[i]);
        }
        printf("\n");
    }
    
    printf("╔════════════════════════════════════════════════════════╗\n");
    printf("║                  OUTPUT LAYER                          ║\n");
    printf("╚════════════════════════════════════════════════════════╝\n\n");
    
    printf("  Output neuron:\n");
    printf("    ├─ Weight H1 → Output : %+.6f\n", net->output_weights[0]);
    printf("    ├─ Weight H2 → Output : %+.6f\n", net->output_weights[1]);
    printf("    └─ Bias               : %+.6f\n", net->output_bias);
    if (net->output != 0.0) {
        printf("       Last output: %.6f\n", net->output);
    }
    printf("\n");
    
    // Calculate and display cost
    double cost = compute_network_cost(net);
    printf("╔════════════════════════════════════════════════════════╗\n");
    printf("║                    PERFORMANCE                         ║\n");
    printf("╚════════════════════════════════════════════════════════╝\n\n");
    printf("  Average cost: %.8f\n", cost);
    
    // squared error = cost, a low cost is low a low error rate
    if (cost < 0.001) {
        printf("  Status: ✓ Excellent\n");
    } else if (cost < 0.01) {
        printf("  Status: ✓ Very good\n");
    } else if (cost < 0.1) {
        printf("  Status: ~ Acceptable\n");
    } else {
        printf("  Status: ✗ Needs more training\n");
    }
    printf("\n");
}

int main()
{
    char* save_file = "xor_network.dat";
    
    // Load network
    XORNetwork* net = malloc(sizeof(XORNetwork));
    
    if (!load_network(net, save_file)) {
        printf("\n  Error: Cannot load network from '%s'\n\n", save_file);
        printf("  The network has not been trained yet.\n");
        printf("   Run first: ./train\n\n");
        free(net);
        return 1;
    }
    
    printf("\n   Network loaded from: %s\n", save_file);
    
    print_detailed_network(net);
    
    destroy_xor_network(net);
    return 0;
}
