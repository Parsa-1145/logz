#include <atomic>
#include <cstddef>

template<typename T, std::size_t Capacity = 1024>
class ConcurrentQueue{
private:
    T buffer[Capacity];
    std::atomic<unsigned int> head;
    std::atomic<unsigned int> tail;
public:
    bool push(const T& item){
        auto currentHead = head.load(std::memory_order_relaxed);
        auto nextHead =  (currentHead + 1) % Capacity;

        if(nextHead == tail.load(std::memory_order_acquire)){
            return false;
        }

        buffer[currentHead] = item;

        head.store(nextHead, std::memory_order_release);
        return true;
    }
    
    bool push(T&& item) {
        auto currentHead = head.load();
        auto nextHead = (currentHead + 1) % Capacity;

        if (nextHead == tail.load()) {
            return false;
        }

        buffer[currentHead] = std::move(item);
        head.store(nextHead);
        return true;
    }

    bool tryPop(T& item){
        auto currentTail = tail.load();
        auto nextTail = (currentTail + 1) % Capacity;

        if(currentTail == head.load(std::memory_order_acquire)){
            return false;
        }

        item = buffer[currentTail];

        tail.store(nextTail, std::memory_order_release);

        return true;
    }

    bool pop(T& item){
        auto currentTail = tail.load(std::memory_order_relaxed);
        auto current_head = head.load(std::memory_order_acquire);

        if (currentTail == head.load(std::memory_order_acquire)) {
            head.wait(current_head);

            currentTail = tail.load(std::memory_order_acquire);
        }

        item = std::move(buffer[currentTail]);
        auto nextTail = (currentTail + 1) % Capacity;
        tail.store(nextTail, std::memory_order_release);
        
        return true;
    }
};