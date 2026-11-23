/********************************************************
 * An example source module to accompany...
 *
 * "Using POSIX Threads: Programming with Pthreads"
 *     by Brad nichols, Dick Buttlar, Jackie Farrell
 *     O'Reilly & Associates, Inc.
 *  Modified by A.Kostin
 ********************************************************
 * mutex.c
 *
 * Simple multi-threaded example with a mutex lock.
 */
#include <errno.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>

typedef struct {
    int value;                 // данные
    pthread_mutex_t mutex;     // мьютекс (спрятан от потоков)
} CounterMonitor;

void monitor_init(CounterMonitor *mon) {
    mon->value = 0;
    pthread_mutex_init(&mon->mutex, NULL);
}

void monitor_increment(CounterMonitor *mon) {
    pthread_mutex_lock(&mon->mutex);  
    
    // Критическая секция
    mon->value++; 
    
    pthread_mutex_unlock(&mon->mutex);
}

int monitor_get_value(CounterMonitor *mon) {
    pthread_mutex_lock(&mon->mutex);
    int val = mon->value;
    pthread_mutex_unlock(&mon->mutex);
    return val;
}

void* do_one_thing(void* arg) {
    CounterMonitor *mon = (CounterMonitor*)arg;
    for (int i = 0; i < 50; i++) {


      monitor_increment(mon); 
        

      for (unsigned long k = 0; k < 500000; k++); 
    }
    return NULL;
}

int main() {
    pthread_t thread1, thread2;
    CounterMonitor common_mon;

    monitor_init(&common_mon); 

    // Передаем указатель на монитор в потоки
    pthread_create(&thread1, NULL, do_one_thing, &common_mon);
    pthread_create(&thread2, NULL, do_one_thing, &common_mon);

    pthread_join(thread1, NULL);
    pthread_join(thread2, NULL);

    printf("All done, counter = %d\n", monitor_get_value(&common_mon));

    return 0;
}