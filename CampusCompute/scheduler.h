#ifndef SCHEDULER_H
#define SCHEDULER_H

#define MAX_JOBS 20
#define DEFAULT_QUANTUM 2

typedef struct {
    int job_id;
    int arrival_time;
    int cpu_burst;
    int priority;              /* Lower value means higher priority. */
    char status[16];           /* READY or COMPLETED. */
    int completion_time;
    int turnaround_time;
    int waiting_time;
    int remaining_burst;
} Job;

int input_jobs(Job jobs[MAX_JOBS], int *count);
void copy_jobs(const Job *source, Job *destination, int count);
void print_job_metrics(const Job *jobs, int count, const char *algorithm);
void run_fcfs(Job *jobs, int count);
void run_rr(Job *jobs, int count, int quantum);
void run_priority(Job *jobs, int count);
void compare_scheduling(const Job *original, int count, int quantum);
void menu_scheduler(void);

#endif
