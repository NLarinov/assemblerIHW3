#ifndef SHARED_H
#define SHARED_H

#define _DEFAULT_SOURCE

#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <semaphore.h>
#include <signal.h>
#include <string.h>
#include <time.h>
#include <errno.h>
#include <sys/types.h>
#include <sys/wait.h>

#define MAX_SAVAGES 100
#define MAX_OBSERVERS 10
#define SHM_NAME "/cannibals_pot"
#define SEM_EMPTY_NAME "/cannibals_empty"
#define SEM_FULL_NAME "/cannibals_full"
#define SEM_MUTEX_NAME "/cannibals_mutex"
#define FIFO_NAME "/tmp/cannibals_fifo"
#define OBSERVER_SEM_NAME "/cannibals_obs_sem"
#define OBSERVER_SHM_NAME "/cannibals_obs_shm"

typedef struct {
    int pieces;
    int total_eaten;
    int cook_filled;
    int savages_count;
    int observers_count;
    volatile int running;
} Pot;

typedef struct {
    pid_t pid;
    char role[20];
    int savage_id;
    char action[100];
    int pot_pieces;
    time_t timestamp;
} ObserverMessage;

typedef struct {
    int observer_count;
    pid_t observer_pids[MAX_OBSERVERS];
} ObserverInfo;

Pot* get_shared_pot(int create);
void close_shared_pot(Pot* pot);
void unlink_shared_pot(void);

sem_t* create_semaphore(const char* name, int value);
sem_t* open_semaphore(const char* name);
void close_semaphore(sem_t* sem);
void unlink_semaphore(const char* name);

int create_fifo(void);
int open_fifo(int flags);
void close_fifo(int fd);
void unlink_fifo(void);

ObserverInfo* get_observer_info(int create);
void close_observer_info(ObserverInfo* info);
void unlink_observer_info(void);
void send_to_observers(ObserverMessage* msg);

void setup_signal_handler(void);
void cleanup_resources(void);

#endif

