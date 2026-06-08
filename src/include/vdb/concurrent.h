#ifndef VDB_CONCURRENT_H
#define VDB_CONCURRENT_H

#include <shared_mutex>
#include <atomic>

namespace vdb {

class RWLock {
public:
    void lock_read() { mutex_.lock_shared(); }
    void unlock_read() { mutex_.unlock_shared(); }
    void lock_write() { mutex_.lock(); }
    void unlock_write() { mutex_.unlock(); }

private:
    std::shared_mutex mutex_;
};

class ReadLock {
public:
    explicit ReadLock(RWLock& lock) : lock_(lock) { lock_.lock_read(); }
    ~ReadLock() { lock_.unlock_read(); }
private:
    RWLock& lock_;
};

class WriteLock {
public:
    explicit WriteLock(RWLock& lock) : lock_(lock) { lock_.lock_write(); }
    ~WriteLock() { lock_.unlock_write(); }
private:
    RWLock& lock_;
};

class AtomicCounter {
public:
    explicit AtomicCounter(size_t initial = 0) : count_(initial) {}
    size_t increment() { return count_.fetch_add(1, std::memory_order_relaxed) + 1; }
    size_t decrement() { return count_.fetch_sub(1, std::memory_order_relaxed) - 1; }
    size_t load() const { return count_.load(std::memory_order_acquire); }
    void store(size_t val) { count_.store(val, std::memory_order_release); }
private:
    std::atomic<size_t> count_;
};

// Cache-line padded counter to avoid false sharing
struct alignas(64) PaddedCounter {
    std::atomic<size_t> value{0};
};

} // namespace vdb

#endif // VDB_CONCURRENT_H
