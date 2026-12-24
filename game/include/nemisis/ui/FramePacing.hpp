#pragma once
#include <algorithm>
#include <array>
#include <chrono>
#include <cmath>
#include <cstddef>
#include <optional>

namespace nemisis::ui {

// Wall time between successive endFrame returns. This includes CPU stalls
// and pacing. It is independent of clamped simulation dt and GPU timestamps.
struct FramePacing {
    using Clock=std::chrono::steady_clock;
    static constexpr double budget=1000.0/165.0;
    static constexpr std::size_t capacity=240;
    std::array<double,capacity> history{};
    std::size_t cursor{},count{},late{},shown{};
    double fps{},mean{},p99{},peak{},elapsed{};
    std::optional<Clock::time_point> previous;

    void record(Clock::time_point now) {
        if (previous && now>*previous) {
            const double ms=std::chrono::duration<double,std::milli>(now-*previous).count();
            history[cursor]=ms;
            cursor=(cursor+1)%capacity;
            count=std::min(capacity,count+1);
            elapsed+=ms;
            if (count==1 || elapsed>=250.0) summarize();
        }
        previous=now;
    }
    void summarize() {
        auto samples=history;
        double total=0;
        late=0;
        peak=0;
        for (std::size_t i=0;i<count;++i) {
            total+=samples[i];
            peak=std::max(peak,samples[i]);
            if (samples[i]>budget) ++late;
        }
        if (!count) return;
        shown=count;
        mean=total/static_cast<double>(count);
        fps=1000.0/mean;
        const auto rank=(count*99-1)/100;
        std::nth_element(samples.begin(),samples.begin()+rank,samples.begin()+count);
        p99=samples[rank];
        elapsed=0;
    }
    [[nodiscard]] double recent(std::size_t back) const {
        return back<count?history[(cursor+capacity-1-back)%capacity]:0;
    }
};
} // namespace nemisis::ui
