#include "header.h"

// Built-in commands array
char *builtins[] = {
    "echo", "cd", "pwd", "exit", "jobs", "fg", "bg",
    NULL
};

void extract_external_commands(char **external_commands) {
    // Try to read from file first
    FILE *fp = fopen(EXTERNAL_CMD_FILE, "r");
    int i = 0;
    
    if (fp != NULL) {
        char buffer[100];
        while (fgets(buffer, sizeof(buffer), fp) != NULL && i < 151) {
            buffer[strcspn(buffer, "\n")] = '\0';
            external_commands[i] = strdup(buffer);
            i++;
        }
        fclose(fp);
    }
    
    // Add some common commands if file doesn't exist
    if (i == 0) {
        const char *default_commands[] = {
            "ls", "cat", "grep", "ps", "kill", "sleep", "mkdir", "rm",
            "cp", "mv", "chmod", "whoami", "date", "touch", "wc", "sort",
            "uniq", "head", "tail", "find", "which", "clear", "man",
            "echo", "pwd", "cd", "exit", NULL
        };
        
        for (int j = 0; default_commands[j] != NULL && i < 151; j++) {
            external_commands[i++] = strdup(default_commands[j]);
        }
    }
    
    external_commands[i] = NULL;
}

char *get_command(char *input_string) {
    static char command[MAX_COMMAND_LENGTH];
    int i = 0;
    
    // Skip leading spaces
    while (input_string[i] == ' ') i++;
    
    int j = 0;
    while (input_string[i] != ' ' && input_string[i] != '\0' && 
           input_string[i] != '|' && input_string[i] != '&' && j < MAX_COMMAND_LENGTH-1) {
        command[j++] = input_string[i++];
    }
    command[j] = '\0';
    
    return command;
}

int check_command_type(char *command) {
    // Check if built-in
    for (int i = 0; builtins[i] != NULL; i++) {
        if (strcmp(command, builtins[i]) == 0) {
            return INTERNAL;
        }
    }
    
    // Check if external
    for (int i = 0; external_commands[i] != NULL; i++) {
        if (strcmp(command, external_commands[i]) == 0) {
            return EXTERNAL;
        }
    }
    
    return NO_COMMAND;
}

void execute_internal_commands(char *input_string) {
    char command[MAX_COMMAND_LENGTH];
    strcpy(command, get_command(input_string));
    
    if (strcmp(command, "pwd") == 0) {
        char buffer[256];
        if (getcwd(buffer, sizeof(buffer)) != NULL) {
            printf("%s\n", buffer);
            last_status = 0;
        } else {
            perror("pwd");
            last_status = 1;
        }
    }
    else if (strncmp(command, "cd", 2) == 0) {
        char *path = input_string + 2;
        while (*path == ' ') path++;
        
        if (strlen(path) == 0) {
            path = getenv("HOME");
            if (path == NULL) {
                path = "/";
            }
        }
        
        if (chdir(path) == 0) {
            last_status = 0;
        } else {
            perror("cd");
            last_status = 1;
        }
    }
    else if (strcmp(command, "exit") == 0) {
        printf("exit\n");
        exit(0);
    }
    else if (strcmp(command, "echo") == 0) {
        char *arg = input_string + 4;  // Skip "echo"
        while (*arg == ' ') arg++;
        
        if (strcmp(arg, "$?") == 0) {
            printf("%d\n", last_status);
        }
        else if (strcmp(arg, "$$") == 0) {
            printf("%d\n", getpid());
        }
        else if (strcmp(arg, "$SHELL") == 0) {
            printf("%s\n", shell_path);
        }
        else {
            printf("%s\n", arg);
        }
        last_status = 0;
    }
    else if (strcmp(command, "jobs") == 0) {
        print_jobs();
        last_status = 0;
    }
    else if (strcmp(command, "fg") == 0) {
        char *arg = strstr(input_string, "fg");
        if (arg == NULL) arg = input_string;
        arg += 2;  // Skip "fg"
        
        while (*arg == ' ') arg++;
        
        if (strlen(arg) == 0) {
            // Bring last stopped job to foreground
            Job *stopped_job = find_stopped_job();
            if (stopped_job != NULL) {
                move_job_to_foreground(stopped_job->job_id);
            } else {
                printf("fg: no current job\n");
                last_status = 1;
            }
        } else {
            // Handle job specification (e.g., "fg 1", "fg %1")
            if (arg[0] == '%') arg++;
            int job_id = atoi(arg);
            move_job_to_foreground(job_id);
        }
    }
    else if (strcmp(command, "bg") == 0) {
        char *arg = strstr(input_string, "bg");
        if (arg == NULL) arg = input_string;
        arg += 2;  // Skip "bg"
        
        while (*arg == ' ') arg++;
        
        if (strlen(arg) == 0) {
            // Resume last stopped job in background
            Job *stopped_job = find_stopped_job();
            if (stopped_job != NULL) {
                move_job_to_background(stopped_job->job_id);
            } else {
                printf("bg: no current job\n");
                last_status = 1;
            }
        } else {
            // Handle job specification (e.g., "bg 1", "bg %1")
            if (arg[0] == '%') arg++;
            int job_id = atoi(arg);
            move_job_to_background(job_id);
        }
    }
}

void execute_external_command(char *input_string) {
    char *argv[MAX_ARGS];
    int argc = 0;
    
    // Parse arguments
    char *token = strtok(input_string, " ");
    while (token != NULL && argc < MAX_ARGS-1) {
        argv[argc++] = token;
        token = strtok(NULL, " ");
    }
    argv[argc] = NULL;
    
    // Execute command
    execvp(argv[0], argv);
    
    // If execvp returns, there was an error
    perror("execvp");
    exit(1);
}

char** parse_arguments(char *input_string) {
    static char *argv[MAX_ARGS];
    int argc = 0;
    
    char *token = strtok(input_string, " ");
    while (token != NULL && argc < MAX_ARGS-1) {
        argv[argc++] = token;
        token = strtok(NULL, " ");
    }
    argv[argc] = NULL;
    
    return argv;
}

int count_pipes(char *input_string) {
    int count = 0;
    for (int i = 0; input_string[i] != '\0'; i++) {
        if (input_string[i] == '|') {
            count++;
        }
    }
    return count;
}