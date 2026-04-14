#include "header.h"

// Global variables
Job *job_list = NULL;
int last_status = 0;
int last_pid = 0;
char shell_path[256];
char *external_commands[152];
int current_job_id = 1;
int foreground_pid = 0;

void signal_handler(int signum) {
    if (signum == SIGINT) {  // Ctrl+C
        if (foreground_pid == 0) {
            printf("\n");
            fflush(stdout);
        } else {
            kill(foreground_pid, SIGINT);
        }
    }
    else if (signum == SIGTSTP) {  // Ctrl+Z
        if (foreground_pid == 0) {
            printf("\n");
            fflush(stdout);
        } else {
            kill(foreground_pid, SIGTSTP);
            // Find the job by pid to get the correct job_id
            Job *current = job_list;
            while (current != NULL) {
                if (current->pid == foreground_pid) {
                    insert_at_first(foreground_pid, "Stopped process");
                    printf("\n[%d] Stopped\n", current->job_id);
                    foreground_pid = 0;
                    return;
                }
                current = current->next;
            }
            // If not found in job list, add it
            insert_at_first(foreground_pid, "Stopped process");
            printf("\n[%d] Stopped\n", current_job_id - 1);
            foreground_pid = 0;
        }
    }
    else if (signum == SIGCHLD) {  // Child process status change
        int status;
        int child_pid = waitpid(-1, &status, WNOHANG);
        
        if (child_pid > 0) {
            // Find the job to get its job_id
            Job *current = job_list;
            int job_id_found = 0;
            while (current != NULL) {
                if (current->pid == child_pid) {
                    job_id_found = current->job_id;
                    break;
                }
                current = current->next;
            }
            
            if (WIFEXITED(status)) {
                last_status = WEXITSTATUS(status);
                delete_job(child_pid);
                if (job_id_found > 0) {
                    printf("\n[%d] Done (%d)\n", job_id_found, last_status);
                }
            } else if (WIFSIGNALED(status)) {
                last_status = 128 + WTERMSIG(status);
                delete_job(child_pid);
                if (job_id_found > 0) {
                    printf("\n[%d] Terminated\n", job_id_found);
                }
            } else if (WIFSTOPPED(status)) {
                // Process stopped by Ctrl+Z, already handled in SIGTSTP
            }
            fflush(stdout);
        }
    }
}

void scan_input(char *prompt, char *input_string) {
    // Get shell path
    if (readlink("/proc/self/exe", shell_path, sizeof(shell_path)-1) == -1) {
        strcpy(shell_path, "/bin/minishell");
    }
    
    // Extract external commands
    extract_external_commands(external_commands);
    
    // Set signal handlers
    signal(SIGINT, signal_handler);
    signal(SIGTSTP, signal_handler);
    signal(SIGCHLD, signal_handler);
    
    while (1) {
        printf("%s", prompt);
        fflush(stdout);
        
        // Clear input buffer
        memset(input_string, 0, MAX_COMMAND_LENGTH);
        
        // Get input
        if (fgets(input_string, MAX_COMMAND_LENGTH, stdin) == NULL) {
            if (feof(stdin)) {  // Ctrl+D
                printf("\n");
                exit(0);
            }
            continue;
        }
        
        // Remove newline
        input_string[strcspn(input_string, "\n")] = '\0';
        
        // Skip empty input
        if (strlen(input_string) == 0) {
            continue;
        }
        
        // Check for PS1= change
        if (strncmp(input_string, "PS1=", 4) == 0) {
            if (input_string[4] != ' ') {
                strcpy(prompt, input_string + 4);
            }
        } else {
            char *command = get_command(input_string);
            int type = check_command_type(command);
            
            if (type == INTERNAL) {
                execute_internal_commands(input_string);
            } else if (type == EXTERNAL) {
                // Check if it's a background process
                int background = 0;
                int len = strlen(input_string);
                
                if (len > 0 && input_string[len-1] == '&') {
                    background = 1;
                    input_string[len-1] = '\0';
                    // Remove trailing spaces
                    while (len > 1 && input_string[len-2] == ' ') {
                        input_string[len-2] = '\0';
                        len--;
                    }
                }
                
                // Check for pipes
                if (strchr(input_string, '|') != NULL) {
                    execute_pipe_command(input_string);
                } else {
                    pid_t pid = fork();
                    
                    if (pid == 0) {  // Child process
                        // Reset signal handlers to default
                        signal(SIGINT, SIG_DFL);
                        signal(SIGTSTP, SIG_DFL);
                        
                        // Execute external command
                        execute_external_command(input_string);
                        exit(1);  // Should not reach here
                    } else if (pid > 0) {  // Parent process
                        last_pid = pid;
                        
                        if (background) {
                            insert_at_first(pid, input_string);
                            printf("[%d] %d\n", current_job_id-1, pid);
                        } else {
                            foreground_pid = pid;
                            int status;
                            waitpid(pid, &status, WUNTRACED);
                            foreground_pid = 0;
                            
                            if (WIFEXITED(status)) {
                                last_status = WEXITSTATUS(status);
                            } else if (WIFSIGNALED(status)) {
                                last_status = 128 + WTERMSIG(status);
                            }
                        }
                    }
                }
            } else {
                printf("minishell: command not found: %s\n", command);
                last_status = 127;
            }
        }
    }
}