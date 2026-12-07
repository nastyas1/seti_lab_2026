#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#include <getopt.h>
#include <sys/time.h>

#include "sum_lib.h"
#include "utils.h" 

void *ThreadSum(void *args) {
  struct SumArgs *sum_args = (struct SumArgs *)args;
  return (void *)(size_t)Sum(sum_args);
}

int main(int argc, char **argv) {
  int threads_num = -1;
  int array_size = -1;
  int seed = -1;

  // Парсинг аргументов командной строки
  static struct option options[] = {{"threads_num", required_argument, 0, 0},
                                    {"array_size", required_argument, 0, 0},
                                    {"seed", required_argument, 0, 0},
                                    {0, 0, 0, 0}};

  int option_index = 0;
  int c;
  while ((c = getopt_long(argc, argv, "", options, &option_index)) != -1) {
    if (c == 0) {
      switch (option_index) {
        case 0: threads_num = atoi(optarg); break;
        case 1: array_size = atoi(optarg); break;
        case 2: seed = atoi(optarg); break;
      }
    }
  }

  if (threads_num <= 0 || array_size <= 0 || seed <= 0) {
    printf("Usage: %s --threads_num \"num\" --seed \"num\" --array_size \"num\"\n", argv[0]);
    return 1;
  }

  // Генерация массива (вне замера времени)
  int *array = malloc(sizeof(int) * array_size);
  GenerateArray(array, array_size, seed);

  pthread_t threads[threads_num];
  struct SumArgs args[threads_num];

  // Нарезка массива на куски для потоков
  int chunk_size = array_size / threads_num;
  int remainder = array_size % threads_num;

  int start = 0;
  for (int i = 0; i < threads_num; i++) {
    args[i].array = array;
    args[i].begin = start;
    // Распределяем остаток на последний поток, чтобы ничего не потерять
    args[i].end = start + chunk_size + (i == threads_num - 1 ? remainder : 0);
    start = args[i].end;
  }

  struct timeval start_time, finish_time;
  gettimeofday(&start_time, NULL); // Старт замера времени

  for (int i = 0; i < threads_num; i++) {
    if (pthread_create(&threads[i], NULL, ThreadSum, (void *)&args[i])) {
      printf("Error: pthread_create failed!\n");
      return 1;
    }
  }

  int total_sum = 0;
  for (int i = 0; i < threads_num; i++) {
    void *retval;
    pthread_join(threads[i], &retval);
    total_sum += (int)(intptr_t)retval;
  }

  gettimeofday(&finish_time, NULL); // Конец замера времени

  double elapsed_time = (finish_time.tv_sec - start_time.tv_sec) * 1000.0;
  elapsed_time += (finish_time.tv_usec - start_time.tv_usec) / 1000.0;

  free(array);
  printf("Total: %d\n", total_sum);
  printf("Elapsed time: %fms\n", elapsed_time);
  return 0;
}