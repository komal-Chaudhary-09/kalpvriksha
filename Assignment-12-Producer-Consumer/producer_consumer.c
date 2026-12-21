
#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>

struct Buffer {
    int *arr;
    int capacity;
    int front;
    int rear;
    int count;

    pthread_mutex_t mutex;
    pthread_cond_t not_full;
    pthread_cond_t not_empty;
};

struct ProducerData {
    int *values;
    int start;
    int end;
};

struct Buffer buffer;

int totalConsumed = 0;
long long totalSum = 0;

pthread_mutex_t resultMutex = PTHREAD_MUTEX_INITIALIZER;

void initializeBuffer(int capacity) {
    buffer.arr = (int *)malloc(capacity * sizeof(int));

    buffer.capacity = capacity;
    buffer.front = 0;
    buffer.rear = -1;
    buffer.count = 0;

    pthread_mutex_init(&buffer.mutex, NULL);
    pthread_cond_init(&buffer.not_full, NULL);
    pthread_cond_init(&buffer.not_empty, NULL);
}

void insert(int value) {
    pthread_mutex_lock(&buffer.mutex);

    while (buffer.count == buffer.capacity) {
        pthread_cond_wait(&buffer.not_full, &buffer.mutex);
    }

    buffer.rear = (buffer.rear + 1) % buffer.capacity;

    buffer.arr[buffer.rear] = value;

    buffer.count++;

    pthread_cond_signal(&buffer.not_empty);

    pthread_mutex_unlock(&buffer.mutex);
}

int removeElement() {
    pthread_mutex_lock(&buffer.mutex);

    while (buffer.count == 0) {
        pthread_cond_wait(&buffer.not_empty, &buffer.mutex);
    }

    int value = buffer.arr[buffer.front];

    buffer.front = (buffer.front + 1) % buffer.capacity;

    buffer.count--;

    pthread_cond_signal(&buffer.not_full);

    pthread_mutex_unlock(&buffer.mutex);

    return value;
}

void *produce(void *arg) {
    struct ProducerData *data = (struct ProducerData *)arg;

    for (int i = data->start; i < data->end; i++) {
        insert(data->values[i]);
    }

    return NULL;
}

void *consume(void *arg) {
    int itemsToConsume = *(int *)arg;

    for (int i = 0; i < itemsToConsume; i++) {
        int value = removeElement();

        pthread_mutex_lock(&resultMutex);

        totalConsumed++;
        totalSum += value;

        pthread_mutex_unlock(&resultMutex);
    }

    return NULL;
}

void destroyBuffer() {
    pthread_mutex_destroy(&buffer.mutex);
    pthread_cond_destroy(&buffer.not_full);
    pthread_cond_destroy(&buffer.not_empty);

    free(buffer.arr);
}

int main() {
    int N, P, C, S;

    scanf("%d %d %d %d", &N, &P, &C, &S);

    int *values = (int *)malloc(N * sizeof(int));

    for (int i = 0; i < N; i++) {
        scanf("%d", &values[i]);
    }

    initializeBuffer(S);

    pthread_t producers[P];
    pthread_t consumers[C];

    struct ProducerData producerData[P];
    int consumerData[C];

    int baseProducer = N / P;
    int extraProducer = N % P;

    int start = 0;

    for (int i = 0; i < P; i++) {
        int assigned = baseProducer;

        if (i < extraProducer) {
            assigned++;
        }

        producerData[i].values = values;
        producerData[i].start = start;
        producerData[i].end = start + assigned;

        start += assigned;
    }

    int baseConsumer = N / C;
    int extraConsumer = N % C;

    for (int i = 0; i < C; i++) {
        consumerData[i] = baseConsumer;

        if (i < extraConsumer) {
            consumerData[i]++;
        }
    }

    for (int i = 0; i < C; i++) {
        pthread_create(&consumers[i], NULL, consume, &consumerData[i]);
    }

    for (int i = 0; i < P; i++) {
        pthread_create(&producers[i], NULL, produce, &producerData[i]);
    }

    for (int i = 0; i < P; i++) {
        pthread_join(producers[i], NULL);
    }

    for (int i = 0; i < C; i++) {
        pthread_join(consumers[i], NULL);
    }

    printf("Total elements consumed: %d\n", totalConsumed);
    printf("Sum of elements: %lld\n", totalSum);

    destroyBuffer();

    free(values);

    pthread_mutex_destroy(&resultMutex);

    return 0;
}
