#ifndef LOGGER_H
#define LOGGER_H

#define LOG_FILE "campuscompute.log"
#define BUFFER_SIZE 5
#define N_PRODUCERS 3
#define MSGS_PER_PRODUCER 4

int logger_start(void);
void menu_logger(void);

#endif
