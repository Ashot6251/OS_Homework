#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#include <semaphore.h>
#include <string.h>

#define BUFFER_SIZE 8
#define P 2
#define C 2
#define K 10
#define TOTAL (P * K)

int buffer[BUFFER_SIZE];
int in_pos = 0;
int out_pos = 0;
long long consumed_sum = 0;

sem_t empty_slots;
sem_t full_slots;
pthread_mutex_t buffer_mutex;

void* producers(void* arg) {
	int id = *(int*)arg;
	int ret;

	for (int j = 0; j < K; j++) {
		int item = id * K + j;

		if (sem_wait(&empty_slots) != 0) {
			perror("Failed to wait on empty_slots");
			exit(1);
		}

		ret = pthread_mutex_lock(&buffer_mutex);
		if (ret != 0) {
			fprintf(stderr, "Failed to lock a mutex: %s\n", strerror(ret));
			exit(1);
		}

		buffer[in_pos] = item;
		printf("Producer %d wrote %d\n", id, item);
		in_pos = (in_pos + 1) % BUFFER_SIZE;

		ret = pthread_mutex_unlock(&buffer_mutex);
		if (ret != 0) {
			fprintf(stderr, "Failed to unlock a mutex: %s\n", strerror(ret));
			exit(1);
		}

		if (sem_post(&full_slots) != 0) {
			perror("Failed to post full_slots");
			exit(1);
		}
	}

	return NULL;
}

void* consumers(void* arg) {
	int id = *(int*)arg;
	int ret;

	for (int j = 0; j < TOTAL / C; j++) {
		if (sem_wait(&full_slots) != 0) {
			perror("Failed to wait on full_slots");
			exit(1);
		}

		ret = pthread_mutex_lock(&buffer_mutex);
		if (ret != 0) {
			fprintf(stderr, "Failed to lock a mutex: %s\n", strerror(ret));
			exit(1);
		}

		int item = buffer[out_pos];
		printf("Consumer %d read %d\n", id, item);
		consumed_sum += item;
		out_pos = (out_pos + 1) % BUFFER_SIZE;

		ret = pthread_mutex_unlock(&buffer_mutex);
		if (ret != 0) {
			fprintf(stderr, "Failed to unlock a mutex: %s\n", strerror(ret));
			exit(1);
		}

		if (sem_post(&empty_slots) != 0) {
			perror("Failed to post empty_slots");
			exit(1);
		}
	}

	return NULL;
}

int main() {
	pthread_t producer_threads[P], consumer_threads[C];
	int producer_ids[P], consumer_ids[C];
	int ret;

	if (sem_init(&empty_slots, 0, BUFFER_SIZE) != 0) {
		perror("Failed to initiate empty_slots");
		exit(1);
	}

	if (sem_init(&full_slots, 0, 0) != 0) {
		perror("Failed to initiate full_slots");
		exit(1);
	}

	ret = pthread_mutex_init(&buffer_mutex, NULL);
	if (ret != 0) {
		fprintf(stderr, "Failed to initiate a mutex: %s\n", strerror(ret));
		exit(1);
	}

	for (int i = 0; i < P; i++) {
		producer_ids[i] = i;
		ret = pthread_create(&producer_threads[i], NULL, producers, &producer_ids[i]);
		if (ret != 0) {
			fprintf(stderr, "Failed to create a thread: %s\n", strerror(ret));
			exit(1);
		}
	}

	for (int i = 0; i < C; i++) {
		consumer_ids[i] = i;
		ret = pthread_create(&consumer_threads[i], NULL, consumers, &consumer_ids[i]);
		if (ret != 0) {
			fprintf(stderr, "Failed to create a thread: %s\n", strerror(ret));
			exit(1);
		}
	}

	for (int i = 0; i < P; i++) {
		ret = pthread_join(producer_threads[i], NULL);
		if (ret != 0) {
			fprintf(stderr, "Failed to join a thread: %s\n", strerror(ret));
			exit(1);
		}
	}

	for (int i = 0; i < C; i++) {
		ret = pthread_join(consumer_threads[i], NULL);
		if (ret != 0) {
			fprintf(stderr, "Failed to join a thread: %s\n", strerror(ret));
			exit(1);
		}
	}

	printf("Items produced: %d, Items consumed: %d\n", TOTAL, (TOTAL / C) * C);
	printf("Expected sum of items: %lld\n", (long long)TOTAL * (TOTAL - 1) / 2);
	printf("Actual sum of items: %lld\n", consumed_sum);

	if (sem_destroy(&empty_slots) != 0) {
		perror("Failed to destroy empty_slots");
		exit(1);
	}

	if (sem_destroy(&full_slots) != 0) {
		perror("Failed to destroy full_slots");
		exit(1);
	}

	ret = pthread_mutex_destroy(&buffer_mutex);
	if (ret != 0) {
		fprintf(stderr, "Failed to destroy a mutex: %s\n", strerror(ret));
		exit(1);
	}

	return 0;
}