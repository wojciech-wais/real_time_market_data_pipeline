#pragma once

#include <array>
#include <cstddef>
#include <stdexcept>

namespace mdp {

/// Fixed-capacity circular buffer (ring buffer).
template<typename T, size_t N>
class CircularBuffer {
public:
    void push(const T& v) {
        buf_[head_ % N] = v;
        ++head_;
        if (head_ - tail_ > N) {
            tail_ = head_ - N;
        }
    }

    bool full() const { return size() == N; }

    size_t size() const { return head_ - tail_; }

    bool empty() const { return head_ == tail_; }

    /// Access element by index [0..size()-1], 0 = oldest.
    const T& operator[](size_t idx) const {
        return buf_[(tail_ + idx) % N];
    }

    /// Access most recent element.
    const T& back() const {
        return buf_[(head_ - 1) % N];
    }

    /// Access oldest element.
    const T& front() const {
        return buf_[tail_ % N];
    }

    void clear() {
        head_ = 0;
        tail_ = 0;
    }

private:
    std::array<T, N> buf_{};
    size_t head_ = 0;
    size_t tail_ = 0;
};

} // namespace mdp
