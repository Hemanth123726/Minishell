#ifndef HEADER_H
#define HEADER_H

#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <unistd.h>
#include <signal.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <sys/stat.h>
#include <fcntl.h>

// Constants
#define MAX_COMMAND_LENGTH 100
#define MAX_ARGS 20
#define MAX_JOBS 100
#define EXTERNAL_CMD_FILE "external_commands.txt"

// Command types
#define INTERNAL 1
#define EXTERNAL 2
#define NO_COMMAND 3

// Job status
#define JOB_RUNNING 0
#define JOB_STOPPED 1
#define JOB_DONE 2

// Job structure
typedef struct Job {
    int pid;
    char command[MAX_COMMAND_LENGTH];
    int job_id;
    int status;
    struct Job *next;
} Job;

// Global variables
extern int foreground_pid;
extern Job *job_list;
extern int last_status;
extern int last_pid;
extern char shell_path[256];
extern char *external_commands[152];
extern int current_job_id;

// Function declarations
void scan_input(char *prompt, char *input_string);
void signal_handler(int signum);
void extract_external_commands(char **external_commands);
char *get_command(char *input_string);
int check_command_type(char *command);
void execute_internal_commands(char *input_string);
void execute_external_command(char *input_string);
void execute_pipe_command(char *input_string);

// Job control functions
void insert_at_first(int pid, char *command);
void delete_job(int pid);
void print_jobs();
Job* find_stopped_job();
Job* find_job_by_id(int job_id);  // ADDED
void move_job_to_background(int job_id);  // Changed parameter type
void move_job_to_foreground(int job_id);  // Changed parameter type

// Helper functions
char** parse_arguments(char *input_string);
int count_pipes(char *input_string);

#endif