#include "worker.h"

#include <errno.h>
#include <fcntl.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/resource.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>

#define WORKER_COUNT 4

typedef struct {
    const char *name;
    useconds_t delay_us;
    int exit_code;
} WorkerDefinition;

static const WorkerDefinition worker_definitions[WORKER_COUNT] = {
    {"Simulation-A", 70000, 0},
    {"Simulation-B", 90000, 0},
    {"Simulation-C", 110000, 0},
    {"Simulation-FAIL", 80000, 7}
};

void run_workers(void)
{
    pid_t pids[WORKER_COUNT];
    int i;

    puts("\n=== Worker process lifecycle (FR6) ===");
    fflush(NULL); /* Avoid duplicated buffered output after fork(). */
    for (i = 0; i < WORKER_COUNT; ++i) {
        pid_t pid = fork();
        if (pid < 0) {
            perror("[ERROR] fork");
            pids[i] = -1;
            continue;
        }
        if (pid == 0) {
            printf("  [Child PID=%ld] %s started.\n",
                   (long)getpid(), worker_definitions[i].name);
            fflush(stdout);
            usleep(worker_definitions[i].delay_us);
            if (worker_definitions[i].exit_code != 0) {
                fprintf(stderr,
                        "  [Child PID=%ld] %s: controlled simulated failure (exit code %d).\n",
                        (long)getpid(), worker_definitions[i].name,
                        worker_definitions[i].exit_code);
                fflush(stderr);
            } else {
                printf("  [Child PID=%ld] %s completed normally.\n",
                       (long)getpid(), worker_definitions[i].name);
                fflush(stdout);
            }
            _exit(worker_definitions[i].exit_code);
        }
        pids[i] = pid;
        printf("  [Parent PID=%ld] forked %s as PID %ld.\n",
               (long)getpid(), worker_definitions[i].name, (long)pid);
    }

    puts("  Parent collecting every successfully created child with waitpid():");
    for (i = 0; i < WORKER_COUNT; ++i) {
        int status;
        pid_t waited;
        if (pids[i] < 0) {
            printf("  %s: not started because fork failed.\n", worker_definitions[i].name);
            continue;
        }
        do {
            waited = waitpid(pids[i], &status, 0);
        } while (waited < 0 && errno == EINTR);
        if (waited < 0) {
            perror("[ERROR] waitpid");
            continue;
        }
        if (WIFEXITED(status)) {
            int code = WEXITSTATUS(status);
            if (code == 0)
                printf("  [Parent] %s (PID %ld): NORMAL EXIT, status=%d.\n",
                       worker_definitions[i].name, (long)pids[i], code);
            else
                printf("  [Parent] %s (PID %ld): CONTROLLED SIMULATED FAILURE, exit status=%d.\n",
                       worker_definitions[i].name, (long)pids[i], code);
        } else if (WIFSIGNALED(status)) {
            printf("  [Parent] %s (PID %ld): terminated by signal %d.\n",
                   worker_definitions[i].name, (long)pids[i], WTERMSIG(status));
        } else {
            printf("  [Parent] %s (PID %ld): unexpected child state.\n",
                   worker_definitions[i].name, (long)pids[i]);
        }
    }
    puts("  All started worker processes have been collected.");
}

void menu_workers(void)
{
    run_workers();
}

void demo_resource_limits(void)
{
    struct rlimit original, restricted;
    int descriptors[32];
    char paths[32][64];
    int opened = 0;
    int i;
    int limit_changed = 0;

    if (getrlimit(RLIMIT_NOFILE, &original) < 0) {
        perror("[ERROR] getrlimit");
        return;
    }
    printf("\n  RLIMIT_NOFILE before: soft=%llu hard=%llu\n",
           (unsigned long long)original.rlim_cur,
           (unsigned long long)original.rlim_max);

    restricted = original;
    if (restricted.rlim_cur > 10)
        restricted.rlim_cur = 10;
    if (restricted.rlim_cur == original.rlim_cur) {
        puts("  Existing soft limit is already <= 10; keeping the current limit.");
    } else {
        if (setrlimit(RLIMIT_NOFILE, &restricted) < 0) {
            perror("[ERROR] setrlimit");
            return;
        }
        limit_changed = 1;
    }
    if (getrlimit(RLIMIT_NOFILE, &restricted) < 0) {
        perror("[ERROR] reading applied limit");
        goto restore;
    }
    printf("  RLIMIT_NOFILE applied: soft=%llu hard=%llu\n",
           (unsigned long long)restricted.rlim_cur,
           (unsigned long long)restricted.rlim_max);
    puts("  Opening unique temporary files until the descriptor limit is reached:");

    for (i = 0; i < 32; ++i) {
        snprintf(paths[i], sizeof(paths[i]), "/tmp/campuscompute_rlimit_XXXXXX");
        descriptors[i] = mkstemp(paths[i]);
        if (descriptors[i] < 0) {
            printf("  mkstemp stopped after %d successful opens: %s\n",
                   opened, strerror(errno));
            break;
        }
        ++opened;
        printf("  opened fd=%d (%s)\n", descriptors[i], paths[i]);
    }

    for (i = 0; i < opened; ++i) {
        if (close(descriptors[i]) < 0)
            perror("[ERROR] close temporary file");
        if (unlink(paths[i]) < 0)
            perror("[ERROR] remove temporary file");
    }
    puts("  Temporary files created by this run have been removed.");

restore:
    if (limit_changed) {
        if (setrlimit(RLIMIT_NOFILE, &original) < 0) {
            perror("[ERROR] restoring RLIMIT_NOFILE");
            return;
        }
    }
    if (getrlimit(RLIMIT_NOFILE, &restricted) < 0) {
        perror("[ERROR] verifying RLIMIT_NOFILE restoration");
        return;
    }
    printf("  RLIMIT_NOFILE restored/unchanged: soft=%llu hard=%llu\n",
           (unsigned long long)restricted.rlim_cur,
           (unsigned long long)restricted.rlim_max);
    puts("  Effect: once the soft descriptor limit is reached, further opens fail (normally EMFILE).");
}

void menu_resource_limits(void)
{
    puts("\n=== Process Resource Limit Demonstration (FR7) ===");
    puts("Uses setrlimit(RLIMIT_NOFILE) and removes only its own temporary files.");
    demo_resource_limits();
}
