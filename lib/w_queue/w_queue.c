#include <pthread.h>
#include <stdlib.h>
#include <sys/time.h>
#include <errno.h>
#include "w_queue.h"

typedef struct Node {
    void* data;
    struct Node* next;
} Node;

struct Queue{
    Node* front;
    Node* rear;
    int size;
    int capacity;
    pthread_mutex_t mutex;
    pthread_cond_t cond_nonempty;
    pthread_cond_t cond_nonfull;
};

Queue* createQueue(int capacity) {
    Queue* q = (Queue*)malloc(sizeof(Queue));
    if(q == NULL) {
        return NULL;
    }
    q->front = q->rear = NULL;
    q->size = 0;
    q->capacity = capacity;
    pthread_mutex_init(&q->mutex, NULL);
    pthread_cond_init(&q->cond_nonempty, NULL);
    pthread_cond_init(&q->cond_nonfull, NULL);
    return q;
}

int enqueue(Queue* q, void* data, int timeout_ms) {
    // 参数判空
    if (q == NULL) {
        return -1;
    }
    Node* temp = (Node*)malloc(sizeof(Node));
    if(temp == NULL) {
        return -1;
    }
    temp->data = data;
    temp->next = NULL;

    pthread_mutex_lock(&q->mutex);
    while(q->size == q->capacity) {
        if(timeout_ms == 0) {
            pthread_mutex_unlock(&q->mutex);
            return -1;
        } else if(timeout_ms > 0) {
            struct timespec ts;
            clock_gettime(CLOCK_MONOTONIC, &ts);
            ts.tv_sec += timeout_ms / 1000;
            ts.tv_nsec += (timeout_ms % 1000) * 1000000;
            if(pthread_cond_timedwait(&q->cond_nonfull, &q->mutex, &ts) == ETIMEDOUT) {
                pthread_mutex_unlock(&q->mutex);
                return -1;
            }
        } else {
            pthread_cond_wait(&q->cond_nonfull, &q->mutex);
        }
    }
    if(q->rear == NULL) {
        q->front = q->rear = temp;
    } else {
        q->rear->next = temp;
        q->rear = temp;
    }
    q->size++;
    pthread_cond_signal(&q->cond_nonempty);
    pthread_mutex_unlock(&q->mutex);
    return 0;
}

int dequeue(Queue* q, void** data, int timeout_ms) {
    // 参数判空
    if (q == NULL || data == NULL) {
        return -1;
    }
    pthread_mutex_lock(&q->mutex);
    while(q->front == NULL) {
        if(timeout_ms == 0) {
            pthread_mutex_unlock(&q->mutex);
            return -1;
        } else if(timeout_ms > 0) {
            struct timespec ts;
            clock_gettime(CLOCK_MONOTONIC, &ts);
            ts.tv_sec += timeout_ms / 1000;
            ts.tv_nsec += (timeout_ms % 1000) * 1000000;
            if(pthread_cond_timedwait(&q->cond_nonempty, &q->mutex, &ts) == ETIMEDOUT) {
                pthread_mutex_unlock(&q->mutex);
                return -1;
            }
        } else {
            pthread_cond_wait(&q->cond_nonempty, &q->mutex);
        }
    }
    Node* temp = q->front;
    *data = temp->data;
    q->front = q->front->next;
    if(q->front == NULL) {
        q->rear = NULL;
    }
    q->size--;
    pthread_cond_signal(&q->cond_nonfull);
    free(temp);
    pthread_mutex_unlock(&q->mutex);
    return 0;
}

int ringEnqueue(Queue* q, void* data) {
    // 参数判空
    if (q == NULL) {
        return -1;
    }
    Node* temp = (Node*)malloc(sizeof(Node));
    if(temp == NULL) {
        return -1;
    }
    temp->data = data;
    temp->next = NULL;

    pthread_mutex_lock(&q->mutex);
    if (q->size == q->capacity) {
        Node* temp = q->front;
        q->front = q->front->next;
        if (q->front == NULL) {
            q->rear = NULL;
        }
        q->size--;
        free(temp);
    }
    if (q->rear == NULL) {
        q->front = q->rear = temp;
    } else {
        q->rear->next = temp;
        q->rear = temp;
    }
    q->size++;
    pthread_cond_signal(&q->cond_nonempty);
    pthread_mutex_unlock(&q->mutex);
    return 0;
}

void destroyQueue(Queue* q) {
    // 参数判空
    if (q == NULL) {
        return;
    }
    pthread_mutex_lock(&q->mutex);
    Node* temp = q->front;
    while(temp) {
        Node* next = temp->next;
        free(temp);
        temp = next;
    }
    pthread_mutex_unlock(&q->mutex);
    pthread_mutex_destroy(&q->mutex);
    pthread_cond_destroy(&q->cond_nonempty);
    pthread_cond_destroy(&q->cond_nonfull);
    free(q);
}
