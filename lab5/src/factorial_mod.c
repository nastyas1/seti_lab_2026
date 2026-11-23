#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#include <getopt.h>

// Глобальные переменные
pthread_mutex_t mutex = PTHREAD_MUTEX_INITIALIZER;
long long mod_val;      // Модуль (глобальный, чтобы потоки видели)
long long final_res = 1; // Общий результат

// Структура для передачи границ (от какого до какого числа считать)
struct ThreadArgs {
    int start;
    int end;
};

void* ThreadFunc(void* arg) {
    struct ThreadArgs* args = (struct ThreadArgs*)arg;
    long long local_res = 1;

    // Считаем произведение своего куска по модулю
    for (int i = args->start; i <= args->end; i++) {
        local_res = (local_res * i) % mod_val;
    }

    // Критическая секция: обновляем общий результат
    pthread_mutex_lock(&mutex);
    final_res = (final_res * local_res) % mod_val;
    pthread_mutex_unlock(&mutex);

    return NULL;
}

int main(int argc, char **argv) {
    int k = -1;
    int pnum = -1;
    int opt;

    static struct option long_options[] = {
        {"k", required_argument, 0, 'k'},
        {"pnum", required_argument, 0, 'p'},
        {"mod", required_argument, 0, 'm'},
        {0, 0, 0, 0}
    };

    while ((opt = getopt_long(argc, argv, "k:p:m:", long_options, NULL)) != -1) {
        switch (opt) {
            case 'k': k = atoi(optarg); break;
            case 'p': pnum = atoi(optarg); break;
            case 'm': mod_val = atoll(optarg); break;
            default:
                printf("Usage: %s -k <num> -pnum <num> -mod <num>\n", argv[0]);
                return 1;
        }
    }

    if (k <= 0 || pnum <= 0 || mod_val <= 0) {
        printf("Usage: %s -k <num> -pnum <num> -mod <num>\n", argv[0]);
        return 1;
    }

    pthread_t threads[pnum];
    struct ThreadArgs args[pnum];

    // Нарезка диапазона [1, k] на куски для потоков
    int chunk_size = k / pnum;
    int remainder = k % pnum;
    int current_start = 1;

    for (int i = 0; i < pnum; i++) {
        args[i].start = current_start;
        // Последний поток забирает остаток
        args[i].end = current_start + chunk_size - 1 + (i == pnum - 1 ? remainder : 0);
        
        current_start = args[i].end + 1;

        // Создаем поток
        pthread_create(&threads[i], NULL, ThreadFunc, &args[i]);
    }

    // Ждем завершения всех потоков
    for (int i = 0; i < pnum; i++) {
        pthread_join(threads[i], NULL);
    }

    printf("Factorial %d modulo %lld is: %lld\n", k, mod_val, final_res);

    return 0;
}