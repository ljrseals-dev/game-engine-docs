#pragma once

// ============================================================================
// Simple work-stealing thread-pool job system
// Supports parallel_for and main-thread affinity queues
// ============================================================================

#include <atomic>
#include <condition_variable>
#include <functional>
#include <mutex>
#include <queue>
#include <thread>
#include <vector>
#include <cstdint>

namespace engine::core {

class JobSystem {
public:
    using Job = std::function<void()>;

    explicit JobSystem(std::size_t worker_count = 0) {
        if (worker_count == 0) {
            worker_count = std::max<std::size_t>(1, std::thread::hardware_concurrency() - 1);
        }
        workers_.reserve(worker_count);
        for (std::size_t i = 0; i < worker_count; ++i) {
            workers_.emplace_back([this] { worker_loop(); });
        }
    }

    ~JobSystem() {
        {
            std::lock_guard lock(mutex_);
            stop_ = true;
        }
        cv_.notify_all();
        for (auto& t : workers_) {
            if (t.joinable()) t.join();
        }
    }

    JobSystem(const JobSystem&) = delete;
    JobSystem& operator=(const JobSystem&) = delete;

    // Submit a single job
    void submit(Job job) {
        {
            std::lock_guard lock(mutex_);
            queue_.push(std::move(job));
        }
        cv_.notify_one();
    }

    // Parallel for over [begin, end)
    template <typename Fn>
    void parallel_for(std::int64_t begin, std::int64_t end, Fn&& fn, std::int64_t grain = 1) {
        if (end <= begin) return;

        const std::int64_t count = end - begin;
        if (count <= grain || workers_.empty()) {
            for (std::int64_t i = begin; i < end; ++i) fn(i);
            return;
        }

        std::atomic<std::int64_t> next{begin};
        std::atomic<std::int64_t> remaining{count};

        auto worker = [&]() {
            while (true) {
                std::int64_t i = next.fetch_add(1, std::memory_order_relaxed);
                if (i >= end) break;
                fn(i);
                remaining.fetch_sub(1, std::memory_order_relaxed);
            }
        };

        // Run on workers + current thread
        const std::size_t extra = workers_.size();
        for (std::size_t i = 0; i < extra; ++i) {
            submit(worker);
        }
        worker(); // current thread also participates

        // Spin-wait (acceptable for short parallel_for; can be replaced by condition later)
        while (remaining.load(std::memory_order_acquire) > 0) {
            std::this_thread::yield();
        }
    }

    // Main-thread only queue (processed by wait / drain_main)
    void submit_main(Job job) {
        std::lock_guard lock(main_mutex_);
        main_queue_.push(std::move(job));
    }

    void drain_main() {
        std::queue<Job> local;
        {
            std::lock_guard lock(main_mutex_);
            std::swap(local, main_queue_);
        }
        while (!local.empty()) {
            local.front()();
            local.pop();
        }
    }

    [[nodiscard]] std::size_t worker_count() const noexcept { return workers_.size(); }

private:
    void worker_loop() {
        while (true) {
            Job job;
            {
                std::unique_lock lock(mutex_);
                cv_.wait(lock, [this] { return stop_ || !queue_.empty(); });
                if (stop_ && queue_.empty()) return;
                job = std::move(queue_.front());
                queue_.pop();
            }
            job();
        }
    }

    std::vector<std::thread> workers_;
    std::queue<Job>          queue_;
    std::mutex               mutex_;
    std::condition_variable  cv_;
    bool                     stop_ = false;

    std::queue<Job>          main_queue_;
    std::mutex               main_mutex_;
};

} // namespace engine::core
