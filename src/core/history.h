#ifndef EVILDOJO_TMOG_CORE_HISTORY_H
#define EVILDOJO_TMOG_CORE_HISTORY_H

#include <cstddef>
#include <vector>

namespace tmog {

// Fixed-capacity ring of samples backing every scrolling graph. Header-only
// on purpose: trivially inlined, no dependencies.
class History {
public:
    explicit History(size_t capacity)
        : buf_(capacity ? capacity : 1), head_(0), count_(0) {}

    void push(double v) {
        buf_[head_] = v;
        head_ = (head_ + 1) % buf_.size();
        if (count_ < buf_.size())
            ++count_;
    }

    void clear() {
        head_ = 0;
        count_ = 0;
    }

    size_t size() const { return count_; }
    size_t capacity() const { return buf_.size(); }
    bool empty() const { return count_ == 0; }

    // age 0 = newest, age size()-1 = oldest; 0.0 out of range.
    double at_age(size_t age) const {
        if (age >= count_)
            return 0.0;
        size_t idx = (head_ + buf_.size() - 1 - age) % buf_.size();
        return buf_[idx];
    }

    double latest() const { return at_age(0); }

    double min() const {
        double m = count_ ? at_age(0) : 0.0;
        for (size_t i = 1; i < count_; ++i)
            if (at_age(i) < m)
                m = at_age(i);
        return m;
    }

    double max() const {
        double m = count_ ? at_age(0) : 0.0;
        for (size_t i = 1; i < count_; ++i)
            if (at_age(i) > m)
                m = at_age(i);
        return m;
    }

    // Oldest to newest, ready to draw left to right.
    std::vector<double> to_vector() const {
        std::vector<double> out(count_);
        for (size_t i = 0; i < count_; ++i)
            out[i] = at_age(count_ - 1 - i);
        return out;
    }

private:
    std::vector<double> buf_;
    size_t head_, count_;
};

// Turns a cumulative counter into a per-second rate. The caller supplies
// the clock, which is what makes this testable and lets the frontend drive
// everything from one timer.
class RateTracker {
public:
    RateTracker() : has_prev_(false), prev_counter_(0), prev_time_(0) {}

    // Returns 0 on the first call, on counter resets/wraps, and on
    // non-advancing time; re-baselines in all those cases.
    double update(unsigned long long counter, double now_s) {
        double rate = 0.0;
        if (has_prev_ && now_s > prev_time_ && counter >= prev_counter_)
            rate = static_cast<double>(counter - prev_counter_)
                   / (now_s - prev_time_);
        has_prev_ = true;
        prev_counter_ = counter;
        prev_time_ = now_s;
        return rate;
    }

private:
    bool has_prev_;
    unsigned long long prev_counter_;
    double prev_time_;
};

} // namespace tmog

#endif
