#include "shared.h"

static volatile int cleanup_done = 0;

Pot* get_shared_pot(int create) {
    int fd;
    Pot* pot;
    
    if (create) {
        fd = shm_open(SHM_NAME, O_CREAT | O_RDWR, 0666);
        if (fd == -1) {
            perror("shm_open (create)");
            return NULL;
        }
        if (ftruncate(fd, sizeof(Pot)) == -1) {
            perror("ftruncate");
            close(fd);
            return NULL;
        }
    } else {
        fd = shm_open(SHM_NAME, O_RDWR, 0666);
        if (fd == -1) {
            perror("shm_open (open)");
            return NULL;
        }
    }
    
    pot = (Pot*)mmap(NULL, sizeof(Pot), PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0);
    close(fd);
    
    if (pot == MAP_FAILED) {
        perror("mmap");
        return NULL;
    }
    
    if (create) {
        pot->pieces = 0;
        pot->total_eaten = 0;
        pot->cook_filled = 0;
        pot->savages_count = 0;
        pot->observers_count = 0;
        pot->running = 1;
    }
    
    return pot;
}

void close_shared_pot(Pot* pot) {
    if (pot != NULL && pot != MAP_FAILED) {
        munmap(pot, sizeof(Pot));
    }
}

void unlink_shared_pot(void) {
    shm_unlink(SHM_NAME);
}

sem_t* create_semaphore(const char* name, int value) {
    sem_t* sem = sem_open(name, O_CREAT, 0666, value);
    if (sem == SEM_FAILED) {
        perror("sem_open (create)");
    }
    return sem;
}

sem_t* open_semaphore(const char* name) {
    sem_t* sem = sem_open(name, 0);
    if (sem == SEM_FAILED) {
        perror("sem_open (open)");
    }
    return sem;
}

void close_semaphore(sem_t* sem) {
    if (sem != NULL && sem != SEM_FAILED) {
        sem_close(sem);
    }
}

void unlink_semaphore(const char* name) {
    sem_unlink(name);
}

int create_fifo(void) {
    unlink_fifo();
    if (mkfifo(FIFO_NAME, 0666) == -1 && errno != EEXIST) {
        perror("mkfifo");
        return -1;
    }
    return 0;
}

int open_fifo(int flags) {
    int fd = open(FIFO_NAME, flags);
    if (fd == -1) {
        perror("open fifo");
    }
    return fd;
}

void close_fifo(int fd) {
    if (fd >= 0) {
        close(fd);
    }
}

void unlink_fifo(void) {
    unlink(FIFO_NAME);
}

ObserverInfo* get_observer_info(int create) {
    int fd;
    ObserverInfo* info;
    
    if (create) {
        fd = shm_open(OBSERVER_SHM_NAME, O_CREAT | O_RDWR, 0666);
        if (fd == -1) {
            perror("shm_open observer (create)");
            return NULL;
        }
        if (ftruncate(fd, sizeof(ObserverInfo)) == -1) {
            perror("ftruncate observer");
            close(fd);
            return NULL;
        }
    } else {
        fd = shm_open(OBSERVER_SHM_NAME, O_RDWR, 0666);
        if (fd == -1) {
            perror("shm_open observer (open)");
            return NULL;
        }
    }
    
    info = (ObserverInfo*)mmap(NULL, sizeof(ObserverInfo), PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0);
    close(fd);
    
    if (info == MAP_FAILED) {
        perror("mmap observer");
        return NULL;
    }
    
    if (create) {
        info->observer_count = 0;
        memset(info->observer_pids, 0, sizeof(info->observer_pids));
    }
    
    return info;
}

void close_observer_info(ObserverInfo* info) {
    if (info != NULL && info != MAP_FAILED) {
        munmap(info, sizeof(ObserverInfo));
    }
}

void unlink_observer_info(void) {
    shm_unlink(OBSERVER_SHM_NAME);
}

void send_to_observers(ObserverMessage* msg) {
    int fd = open_fifo(O_WRONLY | O_NONBLOCK);
    if (fd >= 0) {
        write(fd, msg, sizeof(ObserverMessage));
        close_fifo(fd);
    }
}

void signal_handler(int sig) {
    (void)sig;
    if (cleanup_done) return;
    cleanup_done = 1;
    
    Pot* pot = get_shared_pot(0);
    if (pot != NULL) {
        pot->running = 0;
        close_shared_pot(pot);
    }
}

void setup_signal_handler(void) {
    signal(SIGINT, signal_handler);
    signal(SIGTERM, signal_handler);
}

void cleanup_resources(void) {
    unlink_shared_pot();
    unlink_semaphore(SEM_EMPTY_NAME);
    unlink_semaphore(SEM_FULL_NAME);
    unlink_semaphore(SEM_MUTEX_NAME);
    unlink_semaphore(OBSERVER_SEM_NAME);
    unlink_fifo();
    unlink_observer_info();
}

