#include "header.h"

extern int current_job_id;
extern int foreground_pid;
extern int last_status;

void insert_at_first(int pid, char *command) {
    Job *new_job = (Job*)malloc(sizeof(Job));
    
    new_job->pid = pid;
    strncpy(new_job->command, command, MAX_COMMAND_LENGTH-1);
    new_job->command[MAX_COMMAND_LENGTH-1] = '\0';
    new_job->job_id = current_job_id++;
    new_job->status = JOB_RUNNING;
    new_job->next = job_list;
    
    job_list = new_job;
}

void delete_job(int pid) {
    Job *prev = NULL;
    Job *current = job_list;
    
    while (current != NULL) {
        if (current->pid == pid) {
            if (prev == NULL) {
                job_list = current->next;
            } else {
                prev->next = current->next;
            }
            free(current);
            return;
        }
        prev = current;
        current = current->next;
    }
}

void print_jobs() {
    Job *current = job_list;
    
    while (current != NULL) {
        const char *status_str;
        switch (current->status) {
            case JOB_RUNNING:
                status_str = "Running";
                break;
            case JOB_STOPPED:
                status_str = "Stopped";
                break;
            case JOB_DONE:
                status_str = "Done";
                break;
            default:
                status_str = "Unknown";
        }
        
        printf("[%d] %d %s (%s)\n", 
               current->job_id, current->pid, current->command, status_str);
        current = current->next;
    }
    
    if (job_list == NULL) {
        printf("No jobs\n");
    }
}

Job* find_stopped_job() {
    Job *current = job_list;
    
    while (current != NULL) {
        if (current->status == JOB_STOPPED) {
            return current;
        }
        current = current->next;
    }
    
    return NULL;
}

// NEW FUNCTION: Find job by job_id
Job* find_job_by_id(int job_id) {
    Job *current = job_list;
    while (current != NULL) {
        if (current->job_id == job_id) {
            return current;
        }
        current = current->next;
    }
    return NULL;
}

void move_job_to_background(int job_id) {
    Job *job = find_job_by_id(job_id);
    
    if (job == NULL) {
        printf("bg: job %d not found\n", job_id);
        last_status = 1;
        return;
    }
    
    if (job->status == JOB_STOPPED) {
        kill(job->pid, SIGCONT);
        job->status = JOB_RUNNING;
        printf("[%d] %d\n", job->job_id, job->pid);
        last_status = 0;
    } else {
        printf("bg: job %d is not stopped\n", job_id);
        last_status = 1;
    }
}

void move_job_to_foreground(int job_id) {
    Job *job = find_job_by_id(job_id);
    
    if (job == NULL) {
        printf("fg: job %d not found\n", job_id);
        last_status = 1;
        return;
    }
    
    if (job->status == JOB_STOPPED) {
        kill(job->pid, SIGCONT);
        job->status = JOB_RUNNING;
    }
    
    printf("%s\n", job->command);
    
    // Set as foreground process
    foreground_pid = job->pid;
    
    // Wait for the process
    int status;
    waitpid(job->pid, &status, WUNTRACED);
    
    if (WIFEXITED(status)) {
        last_status = WEXITSTATUS(status);
        delete_job(job->pid);
        foreground_pid = 0;
    } else if (WIFSTOPPED(status)) {
        job->status = JOB_STOPPED;
        foreground_pid = 0;
        printf("\n[%d] Stopped\n", job->pid);
    } else if (WIFSIGNALED(status)) {
        last_status = 128 + WTERMSIG(status);
        delete_job(job->pid);
        foreground_pid = 0;
    } else {
        foreground_pid = 0;
    }
}