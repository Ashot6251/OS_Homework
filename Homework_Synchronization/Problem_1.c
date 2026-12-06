#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#include <string.h>

#define N 4
#define M 1000000

long long counter = 0;
enum { NOSYNC, MUTEX, SPIN } mode;

pthread_mutex_t mutex;
pthread_spinlock_t spin;

void* increment_mutex(void* arg) {
	for (long i = 0; i < M; i++) {
		int ret = pthread_mutex_lock(&mutex);
		if (ret != 0) {
			fprintf(stderr, "Failed to lock a mutex: %s\n", strerror(ret));
			exit(1);
		}
		counter++;
		ret = pthread_mutex_unlock(&mutex);
		if (ret != 0) {
			fprintf(stderr, "Failed to unlock a mutex: %s\n", strerror(ret));
			exit(1);
		}
	}

	return NULL;
}


void* increment_spin(void* arg) {
	for (long i = 0; i < M; i++) {
		int ret = pthread_spin_lock(&spin);
		if (ret != 0) {
			fprintf(stderr, "Failed to lock a spin: %s\n", strerror(ret));
			exit(1);
		}
		counter++;
		ret = pthread_spin_unlock(&spin);
		if (ret != 0) {
			fprintf(stderr, "Failed to unlock a spin: %s\n", strerror(ret));
			exit(1);
		}
	}

	return NULL;
}

void* increment_nosync(void* arg) {
	for (long i = 0; i < M; i++) {
		counter++;
	}

	return NULL;
}

void increment_and_print(void* (*thread_func)(void*)) {
	pthread_t threads[N];
	int ret;

	for (int i = 0; i < N; i++) {
		ret = pthread_create(&threads[i], NULL, thread_func, NULL);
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

	printf("Expected value of counter: %d * %d = %lld\n", N, M, (long long)N * M);
	printf("Actual value of counter: %lld\n", counter);
}

int main(int argc, char *argv[]) {
	if (argc < 2) {
		fprintf(stderr, "Missing nosync/mutex/spin as a second argument\n");
		return 1;
	}

	void* (*func)(void*) = 0;
	int ret;

	if (strcmp(argv[1], "nosync") == 0) {
		mode = NOSYNC;
		func = increment_nosync;
	}
	else if (strcmp(argv[1], "mutex") == 0) {
		mode = MUTEX;
		ret = pthread_mutex_init(&mutex, NULL);
		if (ret != 0) {
			fprintf(stderr, "Failed to initiate a mutex: %s\n", strerror(ret));
			exit(1);
		}

		func = increment_mutex;
	}
	else if (strcmp(argv[1], "spin") == 0) {
		mode = SPIN;
		ret = pthread_spin_init(&spin, PTHREAD_PROCESS_PRIVATE);
		if (ret != 0) {
			fprintf(stderr, "Failed to initiate a spin: %s\n", strerror(ret));
			exit(1);
		}

		func = increment_spin;
	}
	else {
		fprintf(stderr, "Unknown mode\n");
		return 1;
	}

	increment_and_print(func);

	if (mode == MUTEX) {
		ret = pthread_mutex_destroy(&mutex);
		if (ret != 0) {
			fprintf(stderr, "Failed to destroy a mutex: %s\n", strerror(ret));
			exit(1);
		}
	}
	else if (mode == SPIN) {
		ret = pthread_spin_destroy(&spin);
		if (ret != 0) {
			fprintf(stderr, "Failed to destroy a spin: %s\n", strerror(ret));
			exit(1);
		}
	}

	return 0;
}