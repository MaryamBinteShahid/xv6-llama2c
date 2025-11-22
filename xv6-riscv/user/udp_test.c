#include "kernel/types.h"
#include "user/user.h"
#include "udp_client.h"

int main() {
    printf("Starting UDP client test...\n");
    
    // Bind to our port
    if (bind(CLIENT_PORT) < 0) {
        printf("Failed to bind to port %d\n", CLIENT_PORT);
        exit(1);
    }
    
    printf("Bound to port %d, server at %d.%d.%d.%d:%d\n",
           CLIENT_PORT, 
           (SERVER_IP >> 24) & 0xFF, (SERVER_IP >> 16) & 0xFF,
           (SERVER_IP >> 8) & 0xFF, SERVER_IP & 0xFF, SERVER_PORT);
    
    // Test fetching both files
    uint weights_size, tokenizer_size;
    char *weights = fetch_model_weights(&weights_size);
    char *tokenizer = fetch_tokenizer(&tokenizer_size);
    
    if (weights && tokenizer) {
        printf("\nSUCCESS: Downloaded weights (%d bytes) and tokenizer (%d bytes)\n",
               weights_size, tokenizer_size);
        
        free(weights);
        free(tokenizer);
        exit(0);
    } else {
        printf("\nFAILED: File download failed\n");
        exit(1);
    }
}
