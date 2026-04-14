#include "header.h"

int main() {
    system("clear");
    
    char prompt[25] = "minishell$ ";
    char input_string[MAX_COMMAND_LENGTH];
    
    printf("========================================\n");
    printf("          MINI SHELL v1.0              \n");
    printf("========================================\n");
    
    scan_input(prompt, input_string);
    
    return 0;
}