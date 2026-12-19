#include "banker.h"

#include <stdio.h>
#include <string.h>

static void print_vector(const char *label, const int values[B_RES])
{
    printf("  %-12s A=%d B=%d C=%d\n", label,
           values[0], values[1], values[2]);
}

static void print_matrix(const char *label, int matrix[B_PROCS][B_RES])
{
    int i;
    printf("  %s\n", label);
    for (i = 0; i < B_PROCS; ++i)
        printf("    P%d: %2d %2d %2d\n", i,
               matrix[i][0], matrix[i][1], matrix[i][2]);
}

static int safety_algorithm(const int available[B_RES],
                            int allocation[B_PROCS][B_RES],
                            int need[B_PROCS][B_RES],
                            int safe_sequence[B_PROCS])
{
    int work[B_RES];
    int finished[B_PROCS] = {0};
    int completed = 0;
    int i, resource;
    memcpy(work, available, sizeof(work));

    while (completed < B_PROCS) {
        int progress = 0;
        for (i = 0; i < B_PROCS; ++i) {
            int can_finish = 1;
            if (finished[i])
                continue;
            for (resource = 0; resource < B_RES; ++resource) {
                if (need[i][resource] > work[resource]) {
                    can_finish = 0;
                    break;
                }
            }
            if (can_finish) {
                printf("    P%d can finish: Need <= Work; releasing its allocation.\n", i);
                for (resource = 0; resource < B_RES; ++resource)
                    work[resource] += allocation[i][resource];
                finished[i] = 1;
                safe_sequence[completed++] = i;
                progress = 1;
            }
        }
        if (!progress)
            return 0;
    }
    return 1;
}

static void derive_need_and_available(const int total[B_RES],
                                      int allocation[B_PROCS][B_RES],
                                      int maximum[B_PROCS][B_RES],
                                      int need[B_PROCS][B_RES],
                                      int available[B_RES])
{
    int i, j;
    for (j = 0; j < B_RES; ++j) {
        int allocated = 0;
        for (i = 0; i < B_PROCS; ++i)
            allocated += allocation[i][j];
        available[j] = total[j] - allocated;
    }
    for (i = 0; i < B_PROCS; ++i)
        for (j = 0; j < B_RES; ++j)
            need[i][j] = maximum[i][j] - allocation[i][j];
}

void run_banker_safe(void)
{
    const int total[B_RES] = {10, 5, 7};
    int allocation[B_PROCS][B_RES] = {
        {0, 1, 0}, {2, 0, 0}, {3, 0, 2}, {2, 1, 1}, {0, 0, 2}
    };
    int maximum[B_PROCS][B_RES] = {
        {7, 5, 3}, {3, 2, 2}, {9, 0, 2}, {2, 2, 2}, {4, 3, 3}
    };
    int need[B_PROCS][B_RES], available[B_RES], sequence[B_PROCS];
    int i;

    derive_need_and_available(total, allocation, maximum, need, available);
    puts("\n  === Banker's algorithm: safe-state test ===");
    print_vector("Total", total);
    print_vector("Available", available);
    print_matrix("Allocation:", allocation);
    print_matrix("Maximum:", maximum);
    print_matrix("Need (Maximum - Allocation):", need);
    if (safety_algorithm(available, allocation, need, sequence)) {
        printf("  SAFE state. Safe sequence: ");
        for (i = 0; i < B_PROCS; ++i)
            printf("P%d%s", sequence[i], i + 1 == B_PROCS ? "\n" : " -> ");
    } else {
        puts("  UNSAFE state (unexpected for this test data).");
    }
}

void run_banker_unsafe(void)
{
    const int total[B_RES] = {7, 7, 7};
    int allocation[B_PROCS][B_RES] = {
        {3, 0, 0}, {0, 3, 0}, {0, 0, 3}, {1, 1, 1}, {0, 0, 0}
    };
    int maximum[B_PROCS][B_RES] = {
        {7, 7, 7}, {7, 7, 7}, {7, 7, 7}, {7, 7, 7}, {7, 7, 7}
    };
    int need[B_PROCS][B_RES], available[B_RES], sequence[B_PROCS];
    int safe;

    derive_need_and_available(total, allocation, maximum, need, available);
    puts("\n  === Banker's algorithm: unsafe-state test ===");
    print_vector("Total", total);
    print_vector("Available", available);
    print_matrix("Allocation:", allocation);
    print_matrix("Maximum:", maximum);
    print_matrix("Need (Maximum - Allocation):", need);
    safe = safety_algorithm(available, allocation, need, sequence);
    if (!safe)
        puts("  UNSAFE state detected: no unfinished process can satisfy its remaining need.");
    else
        puts("  State is safe (unexpected for this test data).");
}

void menu_banker(void)
{
    char line[64];
    int choice;
    puts("\n=== Banker's Resource-Safety Analysis (FR5) ===");
    puts("1. Safe-state test");
    puts("2. Unsafe-state test");
    puts("0. Back");
    fputs("Choice: ", stdout);
    if (fgets(line, sizeof(line), stdin) == NULL)
        return;
    if (sscanf(line, "%d", &choice) != 1) {
        puts("[ERROR] Enter 0, 1, or 2.");
        return;
    }
    switch (choice) {
    case 1: run_banker_safe(); break;
    case 2: run_banker_unsafe(); break;
    case 0: break;
    default: puts("[ERROR] Enter 0, 1, or 2."); break;
    }
}
