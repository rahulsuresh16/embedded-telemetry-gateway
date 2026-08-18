#ifndef RING_BUFFER_H
#define RING_BUFFER_H

#include <array>
#include <cstddef>
#include <mutex>
#include <condition_variable>

// ==================================================
// Thread-Safe Ring Buffer
// ==================================================

template <typename T, std::size_t SIZE>
class RingBuffer
{
private:

    std::array<T, SIZE> buffer{};

    std::size_t head = 0;
    std::size_t tail = 0;
    std::size_t count = 0;

    std::mutex mutex;

    std::condition_variable notEmpty;
    std::condition_variable notFull;

public:

    // ==================================================
    // Add item to buffer
    // ==================================================

    void push(const T& item)
    {
        std::unique_lock<std::mutex> lock(mutex);

        // Wait until buffer has space
        notFull.wait(
            lock,
            [this]()
            {
                return count < SIZE;
            }
        );

        buffer[head] = item;

        head =
            (head + 1) % SIZE;

        count++;

        // Tell consumer that data is available
        notEmpty.notify_one();
    }

    // ==================================================
    // Remove item from buffer
    // ==================================================

    T pop()
    {
        std::unique_lock<std::mutex> lock(mutex);

        // Wait until data is available
        notEmpty.wait(
            lock,
            [this]()
            {
                return count > 0;
            }
        );

        T item = buffer[tail];

        tail =
            (tail + 1) % SIZE;

        count--;

        // Tell producer that space is available
        notFull.notify_one();

        return item;
    }

    // ==================================================
    // Get current number of items
    // ==================================================

    std::size_t size()
    {
        std::lock_guard<std::mutex> lock(mutex);

        return count;
    }

    // ==================================================
    // Check whether buffer is empty
    // ==================================================

    bool empty()
    {
        std::lock_guard<std::mutex> lock(mutex);

        return count == 0;
    }

    // ==================================================
    // Check whether buffer is full
    // ==================================================

    bool full()
    {
        std::lock_guard<std::mutex> lock(mutex);

        return count == SIZE;
    }
};

#endif