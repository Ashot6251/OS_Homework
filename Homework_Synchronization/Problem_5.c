#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#include <semaphore.h>
#include <string.h>
#include <unistd.h>

#define K 3
#define N 10

int active = 0;
int max_active = 0;

sem_t printers;
pthread_mutex_t counter_mutex;

void* print_job(void* arg) {
	int id = *(int*)arg;
	int ret;

	if (sem_wait(&printers) != 0) {
		perror("Failed to wait on printers");
		exit(1);
	}

	ret = pthread_mutex_lock(&counter_mutex);
	if (ret != 0) {
		fprintf(stderr, "Failed to lock a mutex: %s\n", strerror(ret));
		exit(1);
	}

	active++;
	if (active > max_active)
		max_active = active;
	printf("Thread %d is printing... (printers in use: %d)\n", id, active);

	ret = pthread_mutex_unlock(&counter_mutex);
	if (ret != 0) {
		fprintf(stderr, "Failed to unlock a mutex: %s\n", strerror(ret));
		exit(1);
	}

	usleep(200000);

	ret = pthread_mutex_lock(&counter_mutex);
	if (ret != 0) {
		fprintf(stderr, "Failed to lock a mutex: %s\n", strerror(ret));
		exit(1);
	}

	active--;
	printf("Thread %d finished printing (printers in use: %d)\n", id, active);

	ret = pthread_mutex_unlock(&counter_mutex);
	if (ret != 0) {
		fprintf(stderr, "Failed to unlock a mutex: %s\n", strerror(ret));
		exit(1);
	}

	if (sem_post(&printers) != 0) {
		perror("Failed to post printers");
		exit(1);
	}

	return NULL;
}

int main(void) {
	pthread_t threads[N];
	int ids[N];
	int ret;

	if (sem_init(&printers, 0, K) != 0) {
		perror("Failed to initiate printers");
		exit(1);
	}

	ret = pthread_mutex_init(&counter_mutex, NULL);
	if (ret != 0) {
		fprintf(stderr, "Failed to initiate a mutex: %s\n", strerror(ret));
		exit(1);
	}

	for (int i = 0; i < N; i++) {
		ids[i] = i;
		ret = pthread_create(&threads[i], NULL, print_job, &ids[i]);
		if (ret != 0) {
			fprintf(stderr, "Failed to create a thread: %s\n", strerror(ret));
			exit(1);
		}
	}

	for (int i = 0; i < N; i++) {
		ret = pthread_join(threads[i], NULL);
		if (ret != 0) {
			fprintf(stderr, "Failed to join a thread: %s\n", strerror(ret));
			exit(1);
		}
	}

	printf("Number of printers: %d\n", K);
	printf("Maximum number of threads printing at the same time: %d\n", max_active);

	if (sem_destroy(&printers) != 0) {
		perror("Failed to destroy printers");
		exit(1);
	}

	ret = pthread_mutex_destroy(&counter_mutex);
	if (ret != 0) {
		fprintf(stderr, "Failed to destroy a mutex: %s\n", strerror(ret));
		exit(1);
	}

	return 0;
}