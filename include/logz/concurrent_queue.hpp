#include <array>
#include <atomic>
#include <cstddef>

template <typename T, std::size_t Capacity = 1024> class ConcurrentQueue {
  private:
    std::array<T, Capacity> buffer;
    std::atomic<unsigned int> head;
    std::atomic<unsigned int> tail;

  public:
    bool push(const T& item) {
        auto currentHead = head.load(std::memory_order_relaxed);
        auto nextHead = (currentHead + 1) % Capacity;

        if (nextHead == tail.load(std::memory_order_relaxed)) {
            return false;
        }

        buffer[currentHead] = item;

        head.store(nextHead, std::memory_order_relaxed);
        return true;
    }

    bool push(T&& item) {
        auto currentHead = head.load(std::memory_order_relaxed);
        auto nextHead = (currentHead + 1) % Capacity;

        if (nextHead == tail.load(std::memory_order_relaxed)) {
            return false;
        }

        buffer[currentHead] = std::move(item);
        head.store(nextHead, std::memory_order_relaxed);
        return true;
    }

    bool tryPop(T& item) {
        auto currentTail = tail.load();
        auto nextTail = (currentTail + 1) % Capacity;

        if (currentTail == head.load(std::memory_order_acquire)) {
            return false;
        }

        item = buffer[currentTail];

        tail.store(nextTail, std::memory_order_release);

        return true;
    }
};