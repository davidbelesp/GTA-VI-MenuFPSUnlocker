#pragma once
#include <chrono>
#include <optional>
#include <string_view>

namespace menu {
// Zero preserves the existing unlock-only behavior. Reject malformed and
// out-of-range values rather than silently selecting a different frame rate.
constexpr std::optional<unsigned> parseMenuFps(std::wstring_view value) noexcept {
    if (value.empty()) return std::nullopt;
    unsigned fps = 0;
    for (const wchar_t c : value) {
        if (c < L'0' || c > L'9') return std::nullopt;
        fps = fps * 10 + static_cast<unsigned>(c - L'0');
        if (fps > 1000) return std::nullopt;
    }
    return fps;
}

class MenuPacer {
public:
    using Clock = std::chrono::steady_clock;
    using Time = Clock::time_point;

    explicit MenuPacer(unsigned fps = 0) noexcept
        : period_(fps ? std::chrono::ceil<Clock::duration>(
                            std::chrono::duration<double>(1.0 / fps))
                      : Clock::duration::zero()) {}

    // Only call once per confirmed menu flip. Keep an absolute schedule to
    // avoid accumulating small sleep overruns; rebase after a missed deadline
    // rather than issuing catch-up frames.
    std::optional<Time> flip(Time now) noexcept {
        if (period_ == Clock::duration::zero()) return std::nullopt;
        if (!next_ || now >= *next_) {
            next_ = now + period_;
            return std::nullopt;
        }
        const auto deadline = *next_;
        next_ = deadline + period_;
        return deadline;
    }

    bool reset() noexcept {
        const bool wasActive = next_.has_value();
        next_.reset();
        return wasActive;
    }

private:
    Clock::duration period_{};
    std::optional<Time> next_;
};
} // namespace menu
