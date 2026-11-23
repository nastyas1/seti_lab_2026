#include <stdio.h>
#include <pthread.h>
#include <unistd.h>

pthread_mutex_t mutex1 = PTHREAD_MUTEX_INITIALIZER;
pthread_mutex_t mutex2 = PTHREAD_MUTEX_INITIALIZER;

void* thread1_func(void* arg) {
    printf("Поток 1: Захватил mutex1\n");
    pthread_mutex_lock(&mutex1);
    
    sleep(1); // Ждем, чтобы второй поток успел захватить mutex2
    
    printf("Поток 1: Пытаюсь захватить mutex2...\n");
    pthread_mutex_lock(&mutex2); 
    
    // Эти строки уже никогда не выполнятся
    pthread_mutex_unlock(&mutex2);
    pthread_mutex_unlock(&mutex1);
    return NULL;
}

void* thread2_func(void* arg) {
    printf("Поток 2: Захватил mutex2\n");
    pthread_mutex_lock(&mutex2);
    
    sleep(1); 
    
    printf("Поток 2: Пытаюсь захватить mutex1...\n");
    pthread_mutex_lock(&mutex1);
    
    pthread_mutex_unlock(&mutex1);
    pthread_mutex_unlock(&mutex2);
    return NULL;
}

int main() {
    pthread_t thread1, thread2;
    
    pthread_create(&thread1, NULL, thread1_func, NULL);
    pthread_create(&thread2, NULL, thread2_func, NULL);
    
    pthread_join(thread1, NULL);
    pthread_join(thread2, NULL);
    
    printf("Эта строка никогда не выведется, так как случился deadlock!\n");
    return 0;
}