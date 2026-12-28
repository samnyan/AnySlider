#pragma once
#include "shared_memory.h"
#include <atomic>
#include <cstring>

namespace anyslider::mmio
{
    static_assert(std::atomic<int64_t>::is_always_lock_free);
    static_assert(std::atomic<uint64_t>::is_always_lock_free);
    static_assert(std::atomic<uint32_t>::is_always_lock_free);
    static_assert(std::atomic<uint8_t>::is_always_lock_free);

    constexpr int64_t OutputSlotIndex(int64_t sequence)
    {
        return sequence % kOutputCapacity;
    }
    inline void PublishLedOutput(SharedBuffer& buf, const LedOutput& frame)
    {
        const int64_t previous = buf.output_sequence.load(std::memory_order_relaxed);
        const int64_t next = previous + 1;
        const size_t slot = OutputSlotIndex(next);
        buf.output[slot] = frame;
        buf.output_sequence.store(next, std::memory_order_release);
    }
    inline bool ReadLedOutput(const SharedBuffer& buf, LedOutput& frame)
    {
        int64_t before = buf.output_sequence.load(std::memory_order_acquire);
        for (;;) {
            // Sequence zero means there is no valid snapshot.
            if (before <= 0)
                return false;

            const size_t slot = OutputSlotIndex(before);
            frame = buf.output[slot]; // Theoretically, a data race could occur. However, in practice, it is not an issue.

            std::atomic_thread_fence(std::memory_order_seq_cst);
            const int64_t after = buf.output_sequence.load(std::memory_order_relaxed);

            if (before + kOutputCapacity - 1 > after) [[likely]]
            {
                return true;
            }

            before = after;
        }
    }
}
