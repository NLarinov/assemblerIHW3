#include "shared.h"

int main(int argc, char* argv[]) {
    int observer_id = 0;
    if (argc >= 2) {
        observer_id = atoi(argv[1]);
    }
    
    printf("[НАБЛЮДАТЕЛЬ %d (PID: %d)] Запущен\n", observer_id, getpid());
    
    setup_signal_handler();
    
    Pot* pot = get_shared_pot(0);
    if (pot == NULL) {
        fprintf(stderr, "[НАБЛЮДАТЕЛЬ %d] Ошибка открытия разделяемой памяти\n", observer_id);
        return 1;
    }
    
    ObserverInfo* obs_info = get_observer_info(0);
    if (obs_info == NULL) {
        fprintf(stderr, "[НАБЛЮДАТЕЛЬ %d] Ошибка открытия информации о наблюдателях\n", observer_id);
        close_shared_pot(pot);
        return 1;
    }
    
    sem_t* obs_sem = open_semaphore(OBSERVER_SEM_NAME);
    if (obs_sem == SEM_FAILED) {
        obs_sem = create_semaphore(OBSERVER_SEM_NAME, 1);
    }
    
    if (obs_sem != SEM_FAILED) {
        sem_wait(obs_sem);
        if (obs_info->observer_count < MAX_OBSERVERS) {
            obs_info->observer_pids[obs_info->observer_count] = getpid();
            obs_info->observer_count++;
            pot->observers_count = obs_info->observer_count;
        }
        sem_post(obs_sem);
    }
    
    printf("[НАБЛЮДАТЕЛЬ %d (PID: %d)] Зарегистрирован. Всего наблюдателей: %d\n", 
           observer_id, getpid(), obs_info->observer_count);
    
    int fifo_fd = open_fifo(O_RDONLY | O_NONBLOCK);
    if (fifo_fd == -1) {
        fprintf(stderr, "[НАБЛЮДАТЕЛЬ %d] Ошибка открытия FIFO. Убедитесь, что повар запущен первым.\n", observer_id);
        close_semaphore(obs_sem);
        close_shared_pot(pot);
        close_observer_info(obs_info);
        return 1;
    }
    
    printf("[НАБЛЮДАТЕЛЬ %d (PID: %d)] Начал наблюдение...\n", observer_id, getpid());
    printf("========================================\n");
    
    ObserverMessage msg;
    int message_count = 0;
    
    while (pot->running) {
        ssize_t bytes = read(fifo_fd, &msg, sizeof(ObserverMessage));
        
        if (bytes == -1) {
            if (errno == EAGAIN || errno == EWOULDBLOCK) {
                usleep(10000);
                continue;
            }
            if (errno == EINTR) break;
            perror("read fifo");
            break;
        }
        
        if (bytes == 0) {
            usleep(10000);
            continue;
        }
        
        if (bytes == sizeof(ObserverMessage)) {
            message_count++;
            char time_str[64];
            struct tm* tm_info = localtime(&msg.timestamp);
            strftime(time_str, sizeof(time_str), "%H:%M:%S", tm_info);
            
            if (strcmp(msg.role, "cook") == 0) {
                printf("[НАБЛЮДАТЕЛЬ %d] [%s] ПОВАР (PID: %d): %s. В горшке: %d кусков\n",
                       observer_id, time_str, msg.pid, msg.action, msg.pot_pieces);
            } else if (strcmp(msg.role, "savage") == 0) {
                printf("[НАБЛЮДАТЕЛЬ %d] [%s] ДИКАРЬ %d (PID: %d): %s. В горшке: %d кусков\n",
                       observer_id, time_str, msg.savage_id, msg.pid, msg.action, msg.pot_pieces);
            }
            
            if (message_count % 10 == 0) {
                printf("--- Статистика [НАБЛЮДАТЕЛЬ %d]: Всего съедено: %d, Повар наполнил: %d раз, В горшке: %d ---\n",
                       observer_id, pot->total_eaten, pot->cook_filled, pot->pieces);
            }
        }
    }
    
    printf("========================================\n");
    printf("[НАБЛЮДАТЕЛЬ %d (PID: %d)] Завершает работу. Получено сообщений: %d\n", 
           observer_id, getpid(), message_count);
    
    if (obs_sem != SEM_FAILED) {
        sem_wait(obs_sem);
        for (int i = 0; i < obs_info->observer_count; i++) {
            if (obs_info->observer_pids[i] == getpid()) {
                for (int j = i; j < obs_info->observer_count - 1; j++) {
                    obs_info->observer_pids[j] = obs_info->observer_pids[j + 1];
                }
                obs_info->observer_count--;
                pot->observers_count = obs_info->observer_count;
                break;
            }
        }
        sem_post(obs_sem);
    }
    
    close_fifo(fifo_fd);
    close_semaphore(obs_sem);
    close_shared_pot(pot);
    close_observer_info(obs_info);
    
    return 0;
}

