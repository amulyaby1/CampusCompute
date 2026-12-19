#include <errno.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "banker.h"
#include "ipc.h"
#include "logger.h"
#include "scheduler.h"
#include "worker.h"

static void print_help(void)
{
    printf("\nCampusCompute - Command Reference\n"
           "---------------------------------\n"
           "1  CPU scheduler (FR1 + FR2)\n"
           "2  Concurrent producer-consumer logger (FR3)\n"
           "3  Shared-memory IPC and semaphores (FR4)\n"
           "4  Banker's safety algorithm (FR5)\n"
           "5  Worker processes and failure detection (FR6)\n"
           "6  Process resource limits (FR7)\n"
           "7  Integrated demonstration\n"
           "h  Show this help\n"
           "0  Exit\n");
}

static int run_integrated(void)
{
    Job jobs[5] = {
        {1, 0, 6, 3, "READY", 0, 0, 0, 6},
        {2, 1, 4, 1, "READY", 0, 0, 0, 4},
        {3, 2, 8, 4, "READY", 0, 0, 0, 8},
        {4, 3, 2, 2, "READY", 0, 0, 0, 2},
        {5, 4, 5, 2, "READY", 0, 0, 0, 5}
    };
    int result = 0;

    puts("\n========== CampusCompute integrated run ==========");
    puts("[1/8] Scheduling comparison using one fixed job set");
    compare_scheduling(jobs, 5, 3);
    puts("\n[2/8] Concurrent logger");
    if (logger_start() != 0) result = 1;
    puts("\n[3/8] Shared-memory IPC");
    if (run_ipc_demo() != 0) result = 1;
    puts("\n[4/8] Banker's safe state");
    run_banker_safe();
    puts("\n[5/8] Banker's unsafe state");
    run_banker_unsafe();
    puts("\n[6/8] Worker process lifecycle");
    run_workers();
    puts("\n[7/8] Resource-limit demonstration");
    demo_resource_limits();
    puts("\n[8/8] Integrated run finished");
    puts("===================================================");
    return result;
}

int main(void)
{
    char line[128];
    int choice;

    puts("\n===============================================");
    puts(" CampusCompute v2.0");
    puts(" Intelligent Job Scheduling & Resource Management");
    puts("===============================================");
    print_help();

    for (;;) {
        char *end;
        long parsed;
        printf("\n[PES2UG25CS339] cc> ");
        fflush(stdout);
        if (fgets(line, sizeof(line), stdin) == NULL) {
            puts("\nEnd of input. Exiting.");
            break;
        }
        if (strchr(line, '\n') == NULL && !feof(stdin)) {
            int ch;
            while ((ch = getchar()) != '\n' && ch != EOF) {}
            fprintf(stderr, "[ERROR] Command is too long. Type h for help.\n");
            continue;
        }
        line[strcspn(line, "\r\n")] = '\0';
        if (line[0] == '\0')
            continue;
        if (strcmp(line, "h") == 0 || strcmp(line, "H") == 0 || strcmp(line, "?") == 0) {
            print_help();
            continue;
        }
        errno = 0;
        parsed = strtol(line, &end, 10);
        while (*end == ' ' || *end == '\t') ++end;
        if (end == line || *end != '\0' || errno == ERANGE ||
            parsed < INT_MIN || parsed > INT_MAX) {
            fprintf(stderr, "[ERROR] Invalid command '%s'. Type h for help.\n", line);
            continue;
        }
        choice = (int)parsed;
        switch (choice) {
        case 0:
            puts("Goodbye.");
            return 0;
        case 1: menu_scheduler(); break;
        case 2: menu_logger(); break;
        case 3: menu_ipc(); break;
        case 4: menu_banker(); break;
        case 5: menu_workers(); break;
        case 6: menu_resource_limits(); break;
        case 7: (void)run_integrated(); break;
        default:
            fprintf(stderr, "[ERROR] Unknown command '%s'. Type h for help.\n", line);
            break;
        }
    }
    return 0;
}
