#include <atomic>
#include <cstddef>

template <typename T, std::size_t ChunkCapacity = 1024> class ConcurrentQueue {
    struct Node {
        T buffer[ChunkCapacity];
        std::atomic<Node*> next{nullptr};
    };

  private:
    Node* producerChunk;
    Node* consumerChunk;
    std::atomic<size_t> head;
    size_t tail;

  public:
    ~ConcurrentQueue() {
        while (consumerChunk != nullptr) {
            Node* next = consumerChunk->next.load();
            delete consumerChunk;
            consumerChunk = next;
        }
    }

    ConcurrentQueue() {
        Node* initialNode = new Node();

        producerChunk = initialNode;
        consumerChunk = initialNode;

        tail = 0;
        head.store(0);
    }

    bool push(const T& item) {
        bool allocated = false;
        if (head == ChunkCapacity) {
            auto newNode = new Node();
            head.store(0);
            producerChunk->next.store(newNode);
            producerChunk = newNode;
            allocated = true;
        }
        producerChunk->buffer[head] = item;
        head.store(head + 1);
        return allocated;
    }

    bool push(T&& item) {
        bool allocated = false;
        if (head == ChunkCapacity) {
            auto newNode = new Node();
            head.store(0);
            producerChunk->next.store(newNode);
            producerChunk = newNode;
            allocated = true;
        }
        producerChunk->buffer[head] = std::move(item);
        head.store(head + 1);
        return allocated;
    }

    bool tryPop(T& item) {
        auto nextChunck = consumerChunk->next.load();

        if (tail == ChunkCapacity) {
            if (nextChunck == nullptr) {
                return false;
            }

            delete consumerChunk;
            consumerChunk = nextChunck;
            tail = 0;
            nextChunck = consumerChunk->next.load();
        }

        auto currentHead = head.load();

        if ((nextChunck == nullptr) && (tail >= currentHead)) {
            return false;
        }

        item = consumerChunk->buffer[tail];
        tail++;
        return true;
    }
};