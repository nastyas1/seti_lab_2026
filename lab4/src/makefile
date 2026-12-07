CC = gcc
CFLAGS = -Wall -Wextra

LAB3_PATH = ../../lab3/src


all: task1 task2 task3 task5

task1: parallel_min_max
parallel_min_max: $(LAB3_PATH)/parallel_min_max.c $(LAB3_PATH)/find_min_max.c $(LAB3_PATH)/utils.c
	$(CC) $(CFLAGS) -I$(LAB3_PATH) $(LAB3_PATH)/parallel_min_max.c $(LAB3_PATH)/find_min_max.c $(LAB3_PATH)/utils.c -o parallel_min_max

task2: ex2
ex2: ex2.c
	$(CC) ex2.c -o ex2

task3: process_memory
process_memory: process_memory.c
	$(CC) -Wno-format -Wno-implicit-int process_memory.c -o process_memory

task5: parallel_sum
parallel_sum: parallel_sum.c sum_lib.c $(LAB3_PATH)/utils.c
	$(CC) $(CFLAGS) -I$(LAB3_PATH) -pthread parallel_sum.c sum_lib.c $(LAB3_PATH)/utils.c -o parallel_sum

utils.o : utils.h
	$(CC) -o utils.o -c utils.c -I$(LAB3_PATH) $(CFLAGS)

clean:
	rm -f parallel_min_max ex2 process_memory parallel_sum