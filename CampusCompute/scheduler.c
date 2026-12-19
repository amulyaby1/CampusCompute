#include "scheduler.h"

#include <errno.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int read_integer(const char *prompt, int *value)
{
    char line[128];
    char *end = NULL;
    long parsed;

    fputs(prompt, stdout);
    fflush(stdout);
    if (fgets(line, sizeof(line), stdin) == NULL)
        return 0;
    if (strchr(line, '\n') == NULL && !feof(stdin)) {
        int ch;
        while ((ch = getchar()) != '\n' && ch != EOF) {}
        fprintf(stderr, "[ERROR] Input line is too long.\n");
        return -1;
    }
    errno = 0;
    parsed = strtol(line, &end, 10);
    if (end == line || errno == ERANGE || parsed < INT_MIN || parsed > INT_MAX) {
        fprintf(stderr, "[ERROR] Please enter a valid integer.\n");
        return -1;
    }
    while (*end == ' ' || *end == '\t' || *end == '\r' || *end == '\n')
        ++end;
    if (*end != '\0') {
        fprintf(stderr, "[ERROR] Unexpected characters after the number.\n");
        return -1;
    }
    *value = (int)parsed;
    return 1;
}

static void reset_job(Job *job)
{
    job->remaining_burst = job->cpu_burst;
    job->completion_time = 0;
    job->turnaround_time = 0;
    job->waiting_time = 0;
    snprintf(job->status, sizeof(job->status), "READY");
}

static void finish_job(Job *job, int completion_time)
{
    job->completion_time = completion_time;
    job->turnaround_time = completion_time - job->arrival_time;
    job->waiting_time = job->turnaround_time - job->cpu_burst;
    snprintf(job->status, sizeof(job->status), "COMPLETED");
}

static int job_order_before(const Job *a, const Job *b)
{
    if (a->arrival_time != b->arrival_time)
        return a->arrival_time < b->arrival_time;
    return a->job_id < b->job_id;
}

void copy_jobs(const Job *source, Job *destination, int count)
{
    int i;
    for (i = 0; i < count; ++i) {
        destination[i] = source[i];
        reset_job(&destination[i]);
    }
}

int input_jobs(Job jobs[MAX_JOBS], int *count)
{
    int result;
    int i;
    int n;

    if (jobs == NULL || count == NULL)
        return 0;
    *count = 0;

    do {
        result = read_integer("Enter number of jobs (1-20): ", &n);
        if (result == 0)
            return 0;
    } while (result < 0 || n < 1 || n > MAX_JOBS);

    puts("Enter each job as: arrival_time cpu_burst priority");
    for (i = 0; i < n; ++i) {
        char line[160];
        int arrival, burst, priority;
        printf("  Job %2d: ", i + 1);
        fflush(stdout);
        if (fgets(line, sizeof(line), stdin) == NULL)
            return 0;
        {
            char *cursor = line;
            char *end = NULL;
            long values[3];
            int field;
            int valid = 1;
            for (field = 0; field < 3; ++field) {
                while (*cursor == ' ' || *cursor == '\t') ++cursor;
                errno = 0;
                values[field] = strtol(cursor, &end, 10);
                if (end == cursor || errno == ERANGE ||
                    values[field] < INT_MIN || values[field] > INT_MAX) {
                    valid = 0;
                    break;
                }
                cursor = end;
            }
            while (*cursor == ' ' || *cursor == '\t' || *cursor == '\r' || *cursor == '\n')
                ++cursor;
            if (*cursor != '\0')
                valid = 0;
            if (valid) {
                arrival = (int)values[0];
                burst = (int)values[1];
                priority = (int)values[2];
            } else {
                fprintf(stderr,
                        "[ERROR] Enter exactly three in-range integers; arrival >= 0, burst > 0, priority >= 0.\n");
                return 0;
            }
        }
        if (arrival < 0 || burst <= 0 || priority < 0) {
            fprintf(stderr,
                    "[ERROR] Enter exactly three integers; arrival >= 0, burst > 0, priority >= 0.\n");
            return 0;
        }
        jobs[i].job_id = i + 1;
        jobs[i].arrival_time = arrival;
        jobs[i].cpu_burst = burst;
        jobs[i].priority = priority;
        reset_job(&jobs[i]);
    }
    *count = n;
    return 1;
}

void print_job_metrics(const Job *jobs, int count, const char *algorithm)
{
    int i;
    double total_turnaround = 0.0;
    double total_waiting = 0.0;

    if (jobs == NULL || count <= 0)
        return;
    printf("\n  -- %s results --\n", algorithm);
    printf("  %-6s %-8s %-8s %-9s %-11s %-11s %-8s %-10s\n",
           "Job", "Arrival", "Burst", "Priority", "Completion",
           "Turnaround", "Waiting", "Status");
    for (i = 0; i < count; ++i) {
        printf("  %-6d %-8d %-8d %-9d %-11d %-11d %-8d %-10s\n",
               jobs[i].job_id, jobs[i].arrival_time, jobs[i].cpu_burst,
               jobs[i].priority, jobs[i].completion_time,
               jobs[i].turnaround_time, jobs[i].waiting_time, jobs[i].status);
        total_turnaround += jobs[i].turnaround_time;
        total_waiting += jobs[i].waiting_time;
    }
    printf("  Average turnaround time: %.2f\n", total_turnaround / count);
    printf("  Average waiting time   : %.2f\n", total_waiting / count);
}

void run_fcfs(Job *jobs, int count)
{
    int order[MAX_JOBS];
    int i, j, current_time = 0;

    if (jobs == NULL || count < 1 || count > MAX_JOBS)
        return;
    for (i = 0; i < count; ++i) {
        order[i] = i;
        reset_job(&jobs[i]);
    }
    for (i = 0; i < count - 1; ++i) {
        for (j = i + 1; j < count; ++j) {
            if (job_order_before(&jobs[order[j]], &jobs[order[i]])) {
                int temporary = order[i];
                order[i] = order[j];
                order[j] = temporary;
            }
        }
    }

    puts("\n  FCFS timeline (arrival-time order; ties by lower job ID):");
    for (i = 0; i < count; ++i) {
        Job *job = &jobs[order[i]];
        if (current_time < job->arrival_time) {
            printf("  [t=%d..%d] CPU idle\n", current_time, job->arrival_time);
            current_time = job->arrival_time;
        }
        printf("  [t=%d..%d] Job %d runs\n", current_time,
               current_time + job->cpu_burst, job->job_id);
        current_time += job->cpu_burst;
        finish_job(job, current_time);
    }
    print_job_metrics(jobs, count, "FCFS");
}

void run_rr(Job *jobs, int count, int quantum)
{
    int queue[MAX_JOBS];
    int head = 0, tail = 0, queued = 0;
    int order[MAX_JOBS], next_arrival = 0;
    int completed = 0, current_time = 0;
    int i, j;

    if (jobs == NULL || count < 1 || count > MAX_JOBS || quantum <= 0) {
        fprintf(stderr, "[ERROR] Round Robin requires 1-20 jobs and a positive quantum.\n");
        return;
    }
    for (i = 0; i < count; ++i) {
        order[i] = i;
        reset_job(&jobs[i]);
    }
    for (i = 0; i < count - 1; ++i) {
        for (j = i + 1; j < count; ++j) {
            if (job_order_before(&jobs[order[j]], &jobs[order[i]])) {
                int temporary = order[i];
                order[i] = order[j];
                order[j] = temporary;
            }
        }
    }

    printf("\n  Round Robin timeline (quantum=%d; arrivals at a slice boundary enter before the preempted job):\n",
           quantum);
    while (completed < count) {
        while (next_arrival < count &&
               jobs[order[next_arrival]].arrival_time <= current_time) {
            queue[tail] = order[next_arrival++];
            tail = (tail + 1) % MAX_JOBS;
            ++queued;
        }
        if (queued == 0) {
            int next_time = jobs[order[next_arrival]].arrival_time;
            if (next_time > current_time)
                printf("  [t=%d..%d] CPU idle\n", current_time, next_time);
            current_time = next_time;
            continue;
        }

        {
            int index = queue[head];
            int slice;
            head = (head + 1) % MAX_JOBS;
            --queued;
            slice = jobs[index].remaining_burst < quantum
                        ? jobs[index].remaining_burst : quantum;
            printf("  [t=%d..%d] Job %d runs (%d remaining)\n",
                   current_time, current_time + slice, jobs[index].job_id,
                   jobs[index].remaining_burst - slice);
            current_time += slice;
            jobs[index].remaining_burst -= slice;

            while (next_arrival < count &&
                   jobs[order[next_arrival]].arrival_time <= current_time) {
                queue[tail] = order[next_arrival++];
                tail = (tail + 1) % MAX_JOBS;
                ++queued;
            }
            if (jobs[index].remaining_burst == 0) {
                finish_job(&jobs[index], current_time);
                ++completed;
            } else {
                queue[tail] = index;
                tail = (tail + 1) % MAX_JOBS;
                ++queued;
            }
        }
    }
    print_job_metrics(jobs, count, "Round Robin");
}

void run_priority(Job *jobs, int count)
{
    int completed[MAX_JOBS] = {0};
    int current_time = 0, done = 0;
    int i;

    if (jobs == NULL || count < 1 || count > MAX_JOBS)
        return;
    for (i = 0; i < count; ++i)
        reset_job(&jobs[i]);

    puts("\n  Non-preemptive priority timeline (lower number = higher priority; ties by lower job ID):");
    while (done < count) {
        int best = -1;
        for (i = 0; i < count; ++i) {
            if (completed[i] || jobs[i].arrival_time > current_time)
                continue;
            if (best < 0 || jobs[i].priority < jobs[best].priority ||
                (jobs[i].priority == jobs[best].priority &&
                 jobs[i].job_id < jobs[best].job_id))
                best = i;
        }
        if (best < 0) {
            int next_time = INT_MAX;
            for (i = 0; i < count; ++i)
                if (!completed[i] && jobs[i].arrival_time < next_time)
                    next_time = jobs[i].arrival_time;
            printf("  [t=%d..%d] CPU idle\n", current_time, next_time);
            current_time = next_time;
            continue;
        }
        printf("  [t=%d..%d] Job %d (priority=%d) runs\n",
               current_time, current_time + jobs[best].cpu_burst,
               jobs[best].job_id, jobs[best].priority);
        current_time += jobs[best].cpu_burst;
        finish_job(&jobs[best], current_time);
        completed[best] = 1;
        ++done;
    }
    print_job_metrics(jobs, count, "Non-preemptive Priority");
}

void compare_scheduling(const Job *original, int count, int quantum)
{
    Job fcfs[MAX_JOBS], rr[MAX_JOBS], priority[MAX_JOBS];
    if (original == NULL || count < 1 || count > MAX_JOBS || quantum <= 0) {
        fprintf(stderr, "[ERROR] Invalid comparison input.\n");
        return;
    }
    copy_jobs(original, fcfs, count);
    copy_jobs(original, rr, count);
    copy_jobs(original, priority, count);
    puts("\n  Comparing all policies with the same original job set.");
    run_fcfs(fcfs, count);
    run_rr(rr, count, quantum);
    run_priority(priority, count);
}

void menu_scheduler(void)
{
    Job jobs[MAX_JOBS];
    int count = 0, quantum = DEFAULT_QUANTUM;
    int choice;
    int have_jobs = 0;

    for (;;) {
        puts("\n=== CPU Scheduler (FR1 + FR2) ===");
        puts("1. Enter / replace jobs");
        puts("2. FCFS");
        puts("3. Round Robin");
        puts("4. Non-preemptive Priority");
        puts("5. Compare all algorithms");
        printf("6. Set Round Robin quantum (current: %d)\n", quantum);
        puts("0. Back");
        if (read_integer("Choice: ", &choice) <= 0)
            return;
        switch (choice) {
        case 1:
            have_jobs = input_jobs(jobs, &count);
            if (!have_jobs)
                puts("[INFO] Job set was not changed.");
            break;
        case 2:
            if (have_jobs) run_fcfs(jobs, count);
            else puts("[ERROR] Enter a valid job set first.");
            break;
        case 3:
            if (have_jobs) run_rr(jobs, count, quantum);
            else puts("[ERROR] Enter a valid job set first.");
            break;
        case 4:
            if (have_jobs) run_priority(jobs, count);
            else puts("[ERROR] Enter a valid job set first.");
            break;
        case 5:
            if (have_jobs) compare_scheduling(jobs, count, quantum);
            else puts("[ERROR] Enter a valid job set first.");
            break;
        case 6:
            if (read_integer("New positive quantum: ", &quantum) <= 0)
                return;
            if (quantum <= 0) {
                puts("[ERROR] Quantum must be greater than zero.");
                quantum = DEFAULT_QUANTUM;
            }
            break;
        case 0:
            return;
        default:
            puts("[ERROR] Unknown scheduler option. Choose 0-6.");
        }
    }
}
