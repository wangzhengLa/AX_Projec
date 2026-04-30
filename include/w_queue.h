#ifndef __W_QUEUE_H__
#define __W_QUEUE_H__

#ifdef __cplusplus
extern "C"{
#endif /* __cplusplus */


typedef struct Queue Queue;

/**
 * 创建一个队列
 * 
 * @param capacity 队列的容量
 * @return 返回指向新创建队列的指针
 */
Queue* createQueue(int capacity);

/**
 * 将数据入队
 * 
 * @param q 队列指针
 * @param data 要入队的数据指针
 * @param timeout_ms 入队超时时间（毫秒）: 0表示不等待，-1表示一直等待
 * @return 返回0表示成功入队，返回-1表示入队超时
 */
int enqueue(Queue* q, void* data, int timeout_ms);

/**
 * 将数据出队
 * 
 * @param q 队列指针
 * @param data 用于存储出队数据的指针的指针
 * @param timeout_ms 出队超时时间（毫秒）: 0表示不等待，-1表示一直等待
 * @return 返回0表示成功出队，返回-1表示出队超时
 */
int dequeue(Queue* q, void** data, int timeout_ms);

/**
 * 将数据环形入队
 * 
 * @param q 队列指针
 * @param data 要入队的数据指针
 * @return 返回0表示成功入队，返回-1表示队列已满
 */
int ringEnqueue(Queue* q, void* data);

/**
 * 销毁队列
 * 
 * @param q 队列指针
 */
void destroyQueue(Queue* q);

#ifdef __cplusplus
}
#endif

#endif // __W_QUEUE_H__