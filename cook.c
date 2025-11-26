#include "shared.h"

int main(int argc, char* argv[]) {
    if (argc < 3) {
        fprintf(stderr, "Использование: %s <M> <N>\n", argv[0]);
        fprintf(stderr, "  M - вместимость горшка\n");
        fprintf(stderr, "  N - количество дикарей\n");
        return 1;
    }
    
    int M = atoi(argv[1]);
    int N = atoi(argv[2]);
    
    if (M <= 0 || N <= 0) {
        fprintf(stderr, "M и N должны быть положительными числами\n");
        return 1;
    }
    
    printf("[ПОВАР %d] Запущен. Горшок вмещает %d кусков. Дикарей: %d\n", 
           getpid(), M, N);
    
    setup_signal_handler();
    
    Pot* pot = get_shared_pot(1);
    if (pot == NULL) {
        fprintf(stderr, "[ПОВАР] Ошибка создания разделяемой памяти\n");
        return 1;
    }
    
    pot->savages_count = N;
    pot->pieces = 0;
    
    sem_t* sem_empty = create_semaphore(SEM_EMPTY_NAME, 0);
    sem_t* sem_full = create_semaphore(SEM_FULL_NAME, 0);
    sem_t* sem_mutex = create_semaphore(SEM_MUTEX_NAME, 1);
    
    if (sem_empty == SEM_FAILED || sem_full == SEM_FAILED || sem_mutex == SEM_FAILED) {
        fprintf(stderr, "[ПОВАР] Ошибка создания семафоров\n");
        cleanup_resources();
        return 1;
    }
    
    create_fifo();
    
    ObserverInfo* obs_info = get_observer_info(1);
    
    printf("[ПОВАР %d] Инициализация завершена. Ожидание пробуждения...\n", getpid());
    
    int fill_count = 0;
    
    while (pot->running) {
        if (sem_wait(sem_empty) == -1) {
            if (errno == EINTR) break;
            perror("sem_wait empty");
            break;
        }
        
        if (!pot->running) break;
        
        sem_wait(sem_mutex);
        pot->pieces = M;
        pot->cook_filled++;
        fill_count++;
        sem_post(sem_mutex);
        
        printf("[ПОВАР %d] Наполнил горшок до %d кусков (раз: %d)\n", 
               getpid(), M, fill_count);
        
        ObserverMessage msg;
        msg.pid = getpid();
        strcpy(msg.role, "cook");
        msg.savage_id = -1;
        snprintf(msg.action, sizeof(msg.action), "Наполнил горшок до %d кусков", M);
        msg.pot_pieces = M;
        msg.timestamp = time(NULL);
        send_to_observers(&msg);
        
        for (int i = 0; i < M; i++) {
            sem_post(sem_full);
        }
        
        usleep(100000);
    }
    
    printf("[ПОВАР %d] Завершает работу. Наполнил горшок %d раз(а)\n", 
           getpid(), fill_count);
    
    close_semaphore(sem_empty);
    close_semaphore(sem_full);
    close_semaphore(sem_mutex);
    close_shared_pot(pot);
    close_observer_info(obs_info);
    
    cleanup_resources();
    
    return 0;
}

