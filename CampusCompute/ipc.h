#ifndef IPC_H
#define IPC_H

#define SHM_NAME "/campuscompute_shm"
#define SEM_WRITE "/campuscompute_sem_write"
#define SEM_READ "/campuscompute_sem_read"
#define SHM_SLOTS 5

int run_ipc_demo(void);
void menu_ipc(void);

#endif
