#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#include <string.h>
#include <unistd.h>
#include <sys/time.h>

#define DEP 5
#define WIT 5

long long balance = 0;
long iterations;

enum { SHORT, LONG } length;
enum { MUTEX, SPIN } mode;

pthread_mutex_t mutex;
pthread_spinlock_t spin;

void* increment_mutex(void* arg) {
	for (long i = 0; i < iterations; i++) {
		int ret = pthread_mutex_lock(&mutex);
		if (ret != 0) {
			fprintf(stderr, "Failed to lock a mutex: %s\n", strerror(ret));
			exit(1);
		}
		balance++;
		if (length == LONG)
			usleep(100);
		ret = pthread_mutex_unlock(&mutex);
		if (ret != 0) {
			fprintf(stderr, "Failed to unlock a mutex: %s\n", strerror(ret));
			exit(1);
		}
	}

	return NULL;
}

void* decrement_mutex(void* arg) {
	for (long i = 0; i < iterations; i++) {
		int ret = pthread_mutex_lock(&mutex);
		if (ret != 0) {
			fprintf(stderr, "Failed to lock a mutex: %s\n", strerror(ret));
			exit(1);
		}
		balance--;
		if (length == LONG)
			usleep(100);
		ret = pthread_mutex_unlock(&mutex);
		if (ret != 0) {
			fprintf(stderr, "Failed to unlock a mutex: %s\n", strerror(ret));
			exit(1);
		}
	}

	return NULL;
}

void* increment_spin(void* arg) {
	for (long i = 0; i < iterations; i++) {
		int ret = pthread_spin_lock(&spin);
		if (ret != 0) {
			fprintf(stderr, "Failed to lock a spin: %s\n", strerror(ret));
			exit(1);
		}
		balance++;
		if (length == LONG)
			usleep(100);
		ret = pthread_spin_unlock(&spin);
		if (ret != 0) {
			fprintf(stderr, "Failed to unlock a spin: %s\n", strerror(ret));
			exit(1);
		}
	}

	return NULL;
}

void* decrement_spin(void* arg) {
	for (long i = 0; i < iterations; i++) {
		int ret = pthread_spin_lock(&spin);
		if (ret != 0) {
			fprintf(stderr, "Failed to lock a spin: %s\n", strerror(ret));
			exit(1);
		}
		balance--;
		if (length == LONG)
			usleep(100);
		ret = pthread_spin_unlock(&spin);
		if (ret != 0) {
			fprintf(stderr, "Failed to unlock a spin: %s\n", strerror(ret));
			exit(1);
		}
	}

	return NULL;
}


void measure_execution_time(void* (*dep_func)(void*), void* (*wit_func)(void*)) {
	pthread_t dep_threads[DEP], wit_threads[WIT];
	struct timeval start, end;
	int ret;

	gettimeofday(&start, NULL);

	for (int i = 0; i < DEP; i++) {
		ret = pthread_create(&dep_threads[i], NULL, dep_func, NULL);
		if (ret != 0) {
			fprintf(stderr, "Failed to create a thread: %s\n", strerror(ret));
			exit(1);
		}
	}

	for (int i = 0; i < WIT; i++) {
		ret = pthread_create(&wit_threads[i], NULL, wit_func, NULL);
		if (ret != 0) {
			fprintf(stderr, "Failed to create a thread: %s\n", strerror(ret));
			exit(1);
		}
	}


	for (int i = 0; i < DEP; i++) {
		ret = pthread_join(dep_threads[i], NULL);
		if (ret != 0) {
			fprintf(stderr, "Failed to join a thread: %s\n", strerror(ret));
			exit(1);
		}
	}

	for (int i = 0; i < WIT; i++) {
		ret = pthread_join(wit_threads[i], NULL);
		if (ret != 0) {
			fprintf(stderr, "Failed to join a thread: %s\n", strerror(ret));
			exit(1);
		}
	}

	gettimeofday(&end, NULL);

	double execution_time = (end.tv_sec - start.tv_sec) * 1000.0;
	execution_time += (end.tv_usec - start.tv_usec) / 1000.0;

	printf("Balance: %lld\nExecution time: %.2f ms\n", balance, execution_time);
}

int main(int argc, char *argv[]) {
	if (argc < 3) {
		fprintf(stderr, "Missing argument\n");
		return 1;
	}

	void* (*dep_func)(void*) = 0;
	void* (*wit_func)(void*) = 0;
	int ret;

	if (strcmp(argv[2], "short") == 0) {
		length = SHORT;
		iterations = 1000000;
	}
	else if (strcmp(argv[2], "long") == 0) {
		length = LONG;
		iterations = 1000;
	}
	else {
		fprintf(stderr, "Unknown length\n");
		return 1;
	}

	if (strcmp(argv[1], "mutex") == 0) {
		mode = MUTEX;
		ret = pthread_mutex_init(&mutex, NULL);
		if (ret != 0) {
			fprintf(stderr, "Failed to initiate a mutex: %s\n", strerror(ret));
			exit(1);
		}

		dep_func = increment_mutex;
		wit_func = decrement_mutex;
	}
	else if (strcmp(argv[1], "spin") == 0) {
		mode = SPIN;
		ret = pthread_spin_init(&spin, PTHREAD_PROCESS_PRIVATE);
		if (ret != 0) {
			fprintf(stderr, "Failed to initiate a spin: %s\n", strerror(ret));
			exit(1);
		}

		dep_func = increment_spin;
		wit_func = decrement_spin;
	}
	else {
		fprintf(stderr, "Unknown mode\n");
		return 1;
	}

	printf("%s + %s:\n", argv[1], argv[2]);
	measure_execution_time(dep_func, wit_func);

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