#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#include <semaphore.h>
#include <string.h>

#define N 5

sem_t semA;
sem_t semB;
sem_t semC;

void* thread_A(void* arg) {
	for (int i = 0; i < N; i++) {
		if (sem_wait(&semA) != 0) {
			perror("Failed to wait on semA");
			exit(1);
		}

		printf("A %d\n", i);

		if (sem_post(&semB) != 0) {
			perror("Failed to post semB");
			exit(1);
		}
	}

	return NULL;
}

void* thread_B(void* arg) {
	for (int i = 0; i < N; i++) {
		if (sem_wait(&semB) != 0) {
			perror("Failed to wait on semB");
			exit(1);
		}

		printf("B %d\n", i);

		if (sem_post(&semC) != 0) {
			perror("Failed to post semC");
			exit(1);
		}
	}

	return NULL;
}

void* thread_C(void* arg) {
	for (int i = 0; i < N; i++) {
		if (sem_wait(&semC) != 0) {
			perror("Failed to wait on semC");
			exit(1);
		}

		printf("C %d\n", i);

		if (sem_post(&semA) != 0) {
			perror("Failed to post semA");
			exit(1);
		}
	}

	return NULL;
}

int main(void) {
	pthread_t threads[3];
	int ret;

	if (sem_init(&semA, 0, 1) != 0) {
		perror("Failed to initiate semA");
		exit(1);
	}

	if (sem_init(&semB, 0, 0) != 0) {
		perror("Failed to initiate semB");
		exit(1);
	}

	if (sem_init(&semC, 0, 0) != 0) {
		perror("Failed to initiate semC");
		exit(1);
	}

	ret = pthread_create(&threads[0], NULL, thread_A, NULL);
	if (ret != 0) {
		fprintf(stderr, "Failed to create a thread: %s\n", strerror(ret));
		exit(1);
	}

	ret = pthread_create(&threads[1], NULL, thread_B, NULL);
	if (ret != 0) {
		fprintf(stderr, "Failed to create a thread: %s\n", strerror(ret));
		exit(1);
	}

	ret = pthread_create(&threads[2], NULL, thread_C, NULL);
	if (ret != 0) {
		fprintf(stderr, "Failed to create a thread: %s\n", strerror(ret));
		exit(1);
	}

	for (int i = 0; i < 3; i++) {
		ret = pthread_join(threads[i], NULL);
		if (ret != 0) {
			fprintf(stderr, "Failed to join a thread: %s\n", strerror(ret));
			exit(1);
		}
	}

	if (sem_destroy(&semA) != 0) {
		perror("Failed to destroy semA");
		exit(1);
	}

	if (sem_destroy(&semB) != 0) {
		perror("Failed to destroy semB");
		exit(1);
	}

	if (sem_destroy(&semC) != 0) {
		perror("Failed to destroy semC");
		exit(1);
	}

	return 0;
}