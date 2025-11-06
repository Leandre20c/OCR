#include "../include/neuron.h"
#include "../include/network.h"
#include "../include/training.h"
#include <stdlib.h>
#include <stdio.h>
#include <string.h>

int main(int argc, char* argv[])
{
    char* save_file = "xor_network.dat";
    
    // Load network
    XORNetwork* net = malloc(sizeof(XORNetwork));
    
    if (!load_network(net, save_file)) {
        printf("   Error: Cannot load network from '%s'\n", save_file);
        printf("   Tip: Train the network first with './train'\n");
        free(net);
        return 1;
    }
    
    // Interactive mode if no arguments
    if (argc == 1) {
        printf("\n╔════════════════════════════════════╗\n");
        printf("║       XOR NETWORK TEST             ║\n");
        printf("╚════════════════════════════════════╝\n\n");
        
        printf("Automatic tests:\n");
        test_xor_network(net);
        
        printf("\n   Usage: ./test <A> <B>\n");
        printf("   Example: ./test 1 0\n");
    }
    // Command line mode
    else if (argc == 3) {
        double a = atof(argv[1]);
        double b = atof(argv[2]);
        
        // Validate inputs
        if ((a != 0.0 && a != 1.0) || (b != 0.0 && b != 1.0)) {
            printf("⚠️  Warning: Values should be 0 or 1\n");
        }
        
        double result = forward_pass(net, a, b);
        
        printf("\n╔════════════════════════════════════╗\n");
        printf("║         XOR RESULT                 ║\n");
        printf("╚════════════════════════════════════╝\n\n");
        
        printf("  Input:      %.0f XOR %.0f\n", a, b);
        printf("  Output:     %.6f\n", result);
        printf("  Rounded:    %d\n", result > 0.5 ? 1 : 0);
        
        // Show confidence
        double confidence = result > 0.5 ? result : (1.0 - result);
        printf("  Confidence: %.1f%%\n", confidence * 100);
        
        printf("\n");
    }
    else {
        printf("Usage: ./test [A] [B]\n");
        printf("  No arguments: test all cases\n");
        printf("  With 2 arguments: test A XOR B\n");
        printf("\nExamples:\n");
        printf("  ./test          # Test 00, 01, 10, 11\n");
        printf("  ./test 1 0      # Test 1 XOR 0\n");
        return 1;
    }
    
    destroy_xor_network(net);
    return 0;
}
