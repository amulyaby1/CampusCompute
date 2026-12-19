#include "logger.h"

#include <errno.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>

typedef struct {
    char messages[BUFFER_SIZE][160];
    int head;
    int tail;
    int count;
    int producers_remaining;
    int failed;
    pthread_mutex_t mutex;
    pthread_cond_t not_empty;
    pthread_cond_t not_full;
    FILE *log_file;
} Logger;

typedef struct {
    Logger *logger;
    int producer_id;
} ProducerArgs;

static void make_timestamp(char *buffer, size_t size)
{
    time_t now = time(NULL);
    struct tm local;
    if (localtime_r(&now, &local) == NULL) {
        snprintf(buffer, size, "time-unavailable");
        return;
    }
    strftime(buffer, size, "%Y-%m-%d %H:%M:%S", &local);
}

static void *producer_thread(void *argument)
{
    ProducerArgs args = *(ProducerArgs *)argument;
    int event;
    free(argument);

    for (event = 1; event <= MSGS_PER_PRODUCER; ++event) {
        char message[160];
        char timestamp[32];
        Logger *logger = args.logger;
        make_timestamp(timestamp, sizeof(timestamp));
        snprintf(message, sizeof(message), "[%s] Producer-%d: event %d/%d",
                 timestamp, args.producer_id, event, MSGS_PER_PRODUCER);

        pthread_mutex_lock(&logger->mutex);
        while (logger->count == BUFFER_SIZE && !logger->failed)
            pthread_cond_wait(&logger->not_full, &logger->mutex);
        if (logger->failed) {
            pthread_mutex_unlock(&logger->mutex);
            break;
        }
        snprintf(logger->messages[logger->tail],
                 sizeof(logger->messages[logger->tail]), "%s", message);
        logger->tail = (logger->tail + 1) % BUFFER_SIZE;
        ++logger->count;
        printf("  [Producer-%d] queued: %s (buffer %d/%d)\n",
               args.producer_id, message, logger->count, BUFFER_SIZE);
        pthread_cond_signal(&logger->not_empty);
        pthread_mutex_unlock(&logger->mutex);
        usleep(50000);
    }

    pthread_mutex_lock(&args.logger->mutex);
    --args.logger->producers_remaining;
    pthread_cond_broadcast(&args.logger->not_empty);
    pthread_mutex_unlock(&args.logger->mutex);
    return NULL;
}

static void *consumer_thread(void *argument)
{
    Logger *logger = argument;
    for (;;) {
        char message[160];
        pthread_mutex_lock(&logger->mutex);
        while (logger->count == 0 && logger->producers_remaining > 0 && !logger->failed)
            pthread_cond_wait(&logger->not_empty, &logger->mutex);
        if ((logger->count == 0 && logger->producers_remaining == 0) || logger->failed) {
            pthread_mutex_unlock(&logger->mutex);
            break;
        }
        snprintf(message, sizeof(message), "%s", logger->messages[logger->head]);
        logger->head = (logger->head + 1) % BUFFER_SIZE;
        --logger->count;
        printf("  [Consumer] received: %s (buffer %d/%d)\n",
               message, logger->count, BUFFER_SIZE);
        pthread_cond_signal(&logger->not_full);
        pthread_mutex_unlock(&logger->mutex);

        if (fprintf(logger->log_file, "%s\n", message) < 0 || fflush(logger->log_file) != 0) {
            perror("[ERROR] writing log file");
            pthread_mutex_lock(&logger->mutex);
            logger->failed = 1;
            pthread_cond_broadcast(&logger->not_full);
            pthread_cond_broadcast(&logger->not_empty);
            pthread_mutex_unlock(&logger->mutex);
            break;
        }
        usleep(80000);
    }
    return NULL;
}

int logger_start(void)
{
    Logger logger;
    pthread_t producers[N_PRODUCERS];
    pthread_t consumer;
    int created_producers = 0;
    int consumer_created = 0;
    int mutex_initialized = 0;
    int not_empty_initialized = 0;
    int not_full_initialized = 0;
    int i;
    int status = 0;

    memset(&logger, 0, sizeof(logger));
    /* Count all planned producers before starting the consumer.
     * Otherwise the consumer may observe zero and exit before producers start. */
    logger.producers_remaining = N_PRODUCERS;
    logger.log_file = fopen(LOG_FILE, "a");
    if (logger.log_file == NULL) {
        perror("[ERROR] opening log file");
        return -1;
    }

    if (pthread_mutex_init(&logger.mutex, NULL) != 0) {
        fprintf(stderr, "[ERROR] Unable to initialize logger mutex.\n");
        status = -1;
        goto finish;
    }
    mutex_initialized = 1;
    if (pthread_cond_init(&logger.not_empty, NULL) != 0) {
        fprintf(stderr, "[ERROR] Unable to initialize not-empty condition.\n");
        status = -1;
        goto finish;
    }
    not_empty_initialized = 1;
    if (pthread_cond_init(&logger.not_full, NULL) != 0) {
        fprintf(stderr, "[ERROR] Unable to initialize not-full condition.\n");
        status = -1;
        goto finish;
    }
    not_full_initialized = 1;

    printf("\n  Starting %d producer threads and one consumer (bounded buffer=%d).\n",
           N_PRODUCERS, BUFFER_SIZE);
    if (pthread_create(&consumer, NULL, consumer_thread, &logger) != 0) {
        fprintf(stderr, "[ERROR] Could not create consumer thread.\n");
        status = -1;
        goto finish;
    }
    consumer_created = 1;

    for (i = 0; i < N_PRODUCERS; ++i) {
        ProducerArgs *args = malloc(sizeof(*args));
        if (args == NULL) {
            perror("[ERROR] allocating producer arguments");
            pthread_mutex_lock(&logger.mutex);
            --logger.producers_remaining; /* this planned producer will not run */
            pthread_cond_broadcast(&logger.not_empty);
            pthread_mutex_unlock(&logger.mutex);
            status = -1;
            break;
        }
        args->logger = &logger;
        args->producer_id = i + 1;
        if (pthread_create(&producers[i], NULL, producer_thread, args) != 0) {
            fprintf(stderr, "[ERROR] Could not create producer %d.\n", i + 1);
            free(args);
            pthread_mutex_lock(&logger.mutex);
            --logger.producers_remaining;
            pthread_cond_broadcast(&logger.not_empty);
            pthread_mutex_unlock(&logger.mutex);
            status = -1;
            break;
        }
        ++created_producers;
    }

    /* Wake the consumer if creation stopped before all producers existed. */
    pthread_mutex_lock(&logger.mutex);
    pthread_cond_broadcast(&logger.not_empty);
    pthread_mutex_unlock(&logger.mutex);
    for (i = 0; i < created_producers; ++i)
        pthread_join(producers[i], NULL);

    pthread_mutex_lock(&logger.mutex);
    pthread_cond_broadcast(&logger.not_empty);
    pthread_mutex_unlock(&logger.mutex);
    if (consumer_created) {
        pthread_join(consumer, NULL);
        consumer_created = 0;
    }
    if (logger.failed)
        status = -1;
    else if (status == 0)
        printf("  All producer threads joined; consumer drained the queue.\n");

finish:
    if (consumer_created) {
        pthread_mutex_lock(&logger.mutex);
        logger.failed = 1;
        /* Count all planned producers before starting the consumer.
     * Otherwise the consumer may observe zero and exit before producers start. */
    logger.producers_remaining = N_PRODUCERS;
        pthread_cond_broadcast(&logger.not_empty);
        pthread_cond_broadcast(&logger.not_full);
        pthread_mutex_unlock(&logger.mutex);
        pthread_join(consumer, NULL);
    }
    if (not_full_initialized)
        pthread_cond_destroy(&logger.not_full);
    if (not_empty_initialized)
        pthread_cond_destroy(&logger.not_empty);
    if (mutex_initialized)
        pthread_mutex_destroy(&logger.mutex);
    if (fclose(logger.log_file) != 0) {
        perror("[ERROR] closing log file");
        status = -1;
    }
    if (status == 0)
        printf("  Log entries appended to '%s'.\n", LOG_FILE);
    return status;
}

void menu_logger(void)
{
    puts("\n=== Concurrent Producer-Consumer Logger (FR3) ===");
    puts("The bounded queue is protected by a mutex and two condition variables.");
    (void)logger_start();
}
