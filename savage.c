#include "shared.h"

int main(int argc, char* argv[]) {
    if (argc < 2) {
        fprintf(stderr, "Использование: %s <id>\n", argv[0]);
        fprintf(stderr, "  id - идентификатор дикаря\n");
        return 1;
    }
    
    int savage_id = atoi(argv[1]);
    
    if (savage_id < 0) {
        fprintf(stderr, "ID дикаря должен быть неотрицательным\n");
        return 1;
    }
    
    printf("[ДИКАРЬ %d (PID: %d)] Запущен\n", savage_id, getpid());
    
    setup_signal_handler();
    
    Pot* pot = get_shared_pot(0);
    if (pot == NULL) {
        fprintf(stderr, "[ДИКАРЬ %d] Ошибка открытия разделяемой памяти\n", savage_id);
        return 1;
    }
    
    sem_t* sem_empty = open_semaphore(SEM_EMPTY_NAME);
    sem_t* sem_full = open_semaphore(SEM_FULL_NAME);
    sem_t* sem_mutex = open_semaphore(SEM_MUTEX_NAME);
    
    if (sem_empty == SEM_FAILED || sem_full == SEM_FAILED || sem_mutex == SEM_FAILED) {
        fprintf(stderr, "[ДИКАРЬ %d] Ошибка открытия семафоров\n", savage_id);
        close_shared_pot(pot);
        return 1;
    }
    
    int eat_count = 0;
    srand(getpid() + time(NULL));
    
    while (pot->running) {
        sem_wait(sem_mutex);
        
        if (pot->pieces == 0) {
            sem_post(sem_mutex);
            printf("[ДИКАРЬ %d (PID: %d)] Горшок пуст! Будит повара...\n", 
                   savage_id, getpid());
            sem_post(sem_empty);
            
            if (sem_wait(sem_full) == -1) {
                if (errno == EINTR) break;
                perror("sem_wait full");
                break;
            }
            
            if (!pot->running) break;
            
            sem_wait(sem_mutex);
        } else {
            sem_post(sem_mutex);
            
            if (sem_wait(sem_full) == -1) {
                if (errno == EINTR) break;
                perror("sem_wait full");
                break;
            }
            
            if (!pot->running) break;
            
            sem_wait(sem_mutex);
        }
        
        pot->pieces--;
        pot->total_eaten++;
        eat_count++;
        
        int pieces_left = pot->pieces;
        int total_eaten = pot->total_eaten;
        int should_wake_cook = (pieces_left == 0);
        
        sem_post(sem_mutex);
        
        printf("[ДИКАРЬ %d (PID: %d)] Съел кусок. В горшке осталось: %d. Всего съедено: %d\n", 
               savage_id, getpid(), pieces_left, total_eaten);
        
        ObserverMessage msg;
        msg.pid = getpid();
        strcpy(msg.role, "savage");
        msg.savage_id = savage_id;
        snprintf(msg.action, sizeof(msg.action), "Съел кусок");
        msg.pot_pieces = pieces_left;
        msg.timestamp = time(NULL);
        send_to_observers(&msg);
        
        if (should_wake_cook) {
            printf("[ДИКАРЬ %d (PID: %d)] Горшок пуст! Будит повара...\n", 
                   savage_id, getpid());
            sem_post(sem_empty);
        }
        
        usleep(200000 + (rand() % 300000));
    }
    
    printf("[ДИКАРЬ %d (PID: %d)] Завершает работу. Съел %d кусков\n", 
           savage_id, getpid(), eat_count);
    
    close_semaphore(sem_empty);
    close_semaphore(sem_full);
    close_semaphore(sem_mutex);
    close_shared_pot(pot);
    
    return 0;
}

