#include "ipc.h"

#include <errno.h>
#include <fcntl.h>
#include <semaphore.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <sys/wait.h>
#include <unistd.h>

typedef struct {
    int slot_id;
    char message[128];
    double value;
} SharedRecord;

static int wait_semaphore(sem_t *semaphore)
{
    int result;
    do {
        result = sem_wait(semaphore);
    } while (result == -1 && errno == EINTR);
    return result;
}

int run_ipc_demo(void)
{
    int shm_fd = -1;
    int shm_created = 0;
    int write_created = 0;
    int read_created = 0;
    int mapped = 0;
    int child_status = 0;
    pid_t child = -1;
    SharedRecord *shared = MAP_FAILED;
    sem_t *sem_write = SEM_FAILED;
    sem_t *sem_read = SEM_FAILED;
    int result = -1;
    int i;

    /* O_EXCL ensures this run never unlinks or reuses another run's objects. */
    shm_fd = shm_open(SHM_NAME, O_CREAT | O_EXCL | O_RDWR, 0600);
    if (shm_fd < 0) {
        perror("[ERROR] creating shared memory (object may already exist)");
        goto cleanup;
    }
    shm_created = 1;
    if (ftruncate(shm_fd, (off_t)sizeof(SharedRecord)) < 0) {
        perror("[ERROR] ftruncate");
        goto cleanup;
    }
    shared = mmap(NULL, sizeof(*shared), PROT_READ | PROT_WRITE, MAP_SHARED, shm_fd, 0);
    if (shared == MAP_FAILED) {
        perror("[ERROR] mmap");
        goto cleanup;
    }
    mapped = 1;
    close(shm_fd);
    shm_fd = -1;
    memset(shared, 0, sizeof(*shared));

    sem_write = sem_open(SEM_WRITE, O_CREAT | O_EXCL, 0600, 1);
    if (sem_write == SEM_FAILED) {
        perror("[ERROR] creating write semaphore (object may already exist)");
        goto cleanup;
    }
    write_created = 1;
    sem_read = sem_open(SEM_READ, O_CREAT | O_EXCL, 0600, 0);
    if (sem_read == SEM_FAILED) {
        perror("[ERROR] creating read semaphore (object may already exist)");
        goto cleanup;
    }
    read_created = 1;

    puts("\n  === POSIX shared-memory IPC (parent writes, child reads) ===");
    fflush(NULL); /* Do not let the child flush copies of the parent's buffered output. */
    child = fork();
    if (child < 0) {
        perror("[ERROR] fork");
        goto cleanup;
    }
    if (child == 0) {
        for (i = 0; i < SHM_SLOTS; ++i) {
            if (wait_semaphore(sem_read) < 0)
                _exit(2);
            printf("  [Child PID=%ld] read slot %d: %s (value=%.2f)\n",
                   (long)getpid(), shared->slot_id, shared->message, shared->value);
            fflush(stdout);
            if (sem_post(sem_write) < 0)
                _exit(3);
        }
        _exit(0);
    }

    for (i = 0; i < SHM_SLOTS; ++i) {
        if (wait_semaphore(sem_write) < 0) {
            perror("[ERROR] waiting for write semaphore");
            break;
        }
        shared->slot_id = i + 1;
        snprintf(shared->message, sizeof(shared->message), "job_event_%d", i + 1);
        shared->value = (double)(i + 1) * 12.5;
        printf("  [Parent PID=%ld] wrote slot %d: %s (value=%.2f)\n",
               (long)getpid(), shared->slot_id, shared->message, shared->value);
        fflush(stdout);
        if (sem_post(sem_read) < 0) {
            perror("[ERROR] posting read semaphore");
            break;
        }
    }
    if (i != SHM_SLOTS) {
        /* A failed exchange must not leave the child blocked on a semaphore. */
        (void)kill(child, SIGTERM);
    }
    if (waitpid(child, &child_status, 0) < 0) {
        perror("[ERROR] waitpid");
        child = -1;
        goto cleanup;
    }
    child = -1;
    if (WIFEXITED(child_status) && WEXITSTATUS(child_status) == 0) {
        puts("  [Parent] Child completed all IPC reads successfully.");
        result = 0;
    } else {
        fprintf(stderr, "[ERROR] Child did not complete normally.\n");
    }

cleanup:
    if (child > 0) {
        (void)kill(child, SIGTERM);
        while (waitpid(child, &child_status, 0) < 0 && errno == EINTR) {}
    }
    if (sem_write != SEM_FAILED)
        sem_close(sem_write);
    if (sem_read != SEM_FAILED)
        sem_close(sem_read);
    if (mapped && munmap(shared, sizeof(*shared)) < 0)
        perror("[ERROR] munmap");
    if (shm_fd >= 0)
        close(shm_fd);
    if (read_created && sem_unlink(SEM_READ) < 0)
        perror("[ERROR] unlink read semaphore");
    if (write_created && sem_unlink(SEM_WRITE) < 0)
        perror("[ERROR] unlink write semaphore");
    if (shm_created && shm_unlink(SHM_NAME) < 0)
        perror("[ERROR] unlink shared memory");
    puts("  [IPC] This run's shared-memory and semaphore objects have been cleaned up.");
    return result;
}

void menu_ipc(void)
{
    (void)run_ipc_demo();
}
