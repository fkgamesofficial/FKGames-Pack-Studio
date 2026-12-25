#pragma once

#include <atomic>

namespace fkgames {

/// Thread-safe cooperative cancellation (analysis / hash).
class CancelToken {
public:
    void requestCancel() noexcept { cancelled_.store(true, std::memory_order_release); }
    void reset() noexcept { cancelled_.store(false, std::memory_order_release); }
    bool isCancelled() const noexcept {
        return cancelled_.load(std::memory_order_acquire);
    }

private:
    std::atomic<bool> cancelled_{false};
};

} // namespace fkgames
