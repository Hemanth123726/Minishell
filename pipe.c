#include "header.h"

void execute_pipe_command(char *input_string) {
    char *commands[10];  // Max 10 commands in pipeline
    int cmd_count = 0;
    char input_copy[MAX_COMMAND_LENGTH];
    
    strcpy(input_copy, input_string);
    
    // Split by pipe
    char *token = strtok(input_copy, "|");
    while (token != NULL && cmd_count < 10) {
        // Trim whitespace
        while (*token == ' ') token++;
        char *end = token + strlen(token) - 1;
        while (end > token && *end == ' ') end--;
        *(end + 1) = '\0';
        
        commands[cmd_count] = strdup(token);
        cmd_count++;
        token = strtok(NULL, "|");
    }
    
    if (cmd_count < 2) {
        printf("Invalid pipe command\n");
        last_status = 1;
        return;
    }
    
    // Create pipes and execute commands
    int pipes[cmd_count-1][2];
    pid_t pids[cmd_count];
    
    // Create pipes
    for (int i = 0; i < cmd_count-1; i++) {
        if (pipe(pipes[i]) < 0) {
            perror("pipe");
            last_status = 1;
            return;
        }
    }
    
    // Fork and execute commands
    for (int i = 0; i < cmd_count; i++) {
        pids[i] = fork();
        
        if (pids[i] == 0) {  // Child process
            // Set signal handlers to default
            signal(SIGINT, SIG_DFL);
            signal(SIGTSTP, SIG_DFL);
            
            // Set up input redirection
            if (i > 0) {
                dup2(pipes[i-1][0], STDIN_FILENO);
            }
            
            // Set up output redirection
            if (i < cmd_count-1) {
                dup2(pipes[i][1], STDOUT_FILENO);
            }
            
            // Close all pipe ends
            for (int j = 0; j < cmd_count-1; j++) {
                close(pipes[j][0]);
                close(pipes[j][1]);
            }
            
            // Parse and execute command
            char *argv[MAX_ARGS];
            int argc = 0;
            char cmd_copy[MAX_COMMAND_LENGTH];
            
            strcpy(cmd_copy, commands[i]);
            char *cmd_token = strtok(cmd_copy, " ");
            
            while (cmd_token != NULL && argc < MAX_ARGS-1) {
                argv[argc++] = cmd_token;
                cmd_token = strtok(NULL, " ");
            }
            argv[argc] = NULL;
            
            execvp(argv[0], argv);
            perror("execvp");
            exit(1);
        }
    }
    
    // Parent process: close all pipe ends
    for (int i = 0; i < cmd_count-1; i++) {
        close(pipes[i][0]);
        close(pipes[i][1]);
    }
    
    // Wait for all child processes
    int status;
    for (int i = 0; i < cmd_count; i++) {
        waitpid(pids[i], &status, 0);
        free(commands[i]);
        
        if (i == cmd_count-1) {  // Last command's exit status
            if (WIFEXITED(status)) {
                last_status = WEXITSTATUS(status);
            } else if (WIFSIGNALED(status)) {
                last_status = 128 + WTERMSIG(status);
            }
        }
    }
}