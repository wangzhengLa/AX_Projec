#ifndef _W_SS_QUEUE_H_
#define _W_SS_QUEUE_H_

#include <iostream>
#include <memory>
#include <cstdint>
#include <queue>
#include <mutex>
#include <condition_variable>
#include <unordered_map>
#include <functional>
const size_t MAX_QUEUE_DEPTH = 3;
// 实现 PIMPL 模式
template<typename T>
class ProducerConsumer {
public:
    using ConsumerId = size_t;

    ProducerConsumer() : next_consumer_id_(0), stop(false) {}

    // 生产者函数
    void produce(T item) {
        std::unique_lock<std::mutex> lock(mutex_);
        for (auto &it : consumer_queues_) {
            while (it.second->size() >= MAX_QUEUE_DEPTH) {
                it.second->pop(); 
            }
            it.second->push(item);
        }

        // 通知所有消费者有新数据可用
        not_empty_.notify_all();
    }

    // 添加订阅
    ConsumerId subscribe() {
        std::unique_lock<std::mutex> lock(mutex_);
        ConsumerId id = next_consumer_id_++;
        consumer_queues_[id] = std::make_shared<std::queue<T>>();
        return id;
    }

    // 取消订阅
    void unsubscribe(ConsumerId id) {
        std::unique_lock<std::mutex> lock(mutex_);
        // 删除键为 key 的元素
        auto it = consumer_queues_.find(id);
        if (it != consumer_queues_.end()) {
            while (!stop && !consumer_queues_[id]->empty()) {
                consumer_queues_[id]->pop();
            }
            consumer_queues_.erase(it);
        }
    }

    // 订阅者是否为空
    bool subscribe_is_empty() {
        std::unique_lock<std::mutex> lock(mutex_);
        return consumer_queues_.empty();
    }

    // 消费+释放
    T consume(ConsumerId consumer_id, std::function<void(T&)> callback = nullptr) {
        std::unique_lock<std::mutex> lock(mutex_);
        auto it = consumer_queues_.find(consumer_id);
        if (it == consumer_queues_.end()) {
            throw std::runtime_error("Invalid consumer ID");
        }

        // 等待直到队列非空或停止标志被设置
        not_empty_.wait(lock, [this, &consumer_id]() { 
            return !consumer_queues_[consumer_id]->empty() || stop;
        });

        if (stop && consumer_queues_[consumer_id]->empty()) return nullptr;

        // 取出数据
        T item = consumer_queues_[consumer_id]->front();
        consumer_queues_[consumer_id]->pop();

        // 调用回调函数处理 item
        if (callback != nullptr) {
            callback(item);
        }

        // 当最后一个引用被释放时，Item 的析构函数会被调用，自动释放内存
        return item;
    }

    // 停止生产和消费
    void shutdown() {
        {
            std::lock_guard<std::mutex> lock(mutex_);
            stop = true;
        }
        not_empty_.notify_all();
    }

private:

    ConsumerId next_consumer_id_;
    bool stop;
    std::mutex mutex_;
    std::condition_variable not_empty_;
    std::unordered_map<ConsumerId, std::shared_ptr<std::queue<T>>> consumer_queues_;
};


#endif // _W_SS_QUEUE_H_