#include "harness.h"

#include "core/history.h"

namespace {

void test_history_ring() {
    tmog::History h(3);
    CHECK(h.capacity() == 3);
    CHECK(h.empty());
    CHECK(near_eq(h.latest(), 0.0)); // safe on empty
    CHECK(near_eq(h.min(), 0.0));

    h.push(1);
    h.push(2);
    h.push(3);
    CHECK(h.size() == 3);
    h.push(4); // evicts 1
    CHECK(h.size() == 3);
    CHECK(near_eq(h.latest(), 4.0));
    CHECK(near_eq(h.at_age(1), 3.0));
    CHECK(near_eq(h.at_age(2), 2.0)); // oldest survivor
    CHECK(near_eq(h.at_age(3), 0.0)); // out of range
    CHECK(near_eq(h.min(), 2.0));
    CHECK(near_eq(h.max(), 4.0));

    std::vector<double> v = h.to_vector();
    CHECK(v.size() == 3);
    CHECK(near_eq(v[0], 2.0) && near_eq(v[1], 3.0) && near_eq(v[2], 4.0));

    tmog::History guard(0); // capacity 0 must not divide by zero
    guard.push(7);
    CHECK(guard.capacity() == 1);
    CHECK(near_eq(guard.latest(), 7.0));
}

void test_rate_tracker_fake_clock() {
    tmog::RateTracker rt;
    CHECK(near_eq(rt.update(1000, 10.0), 0.0)); // first sample: no baseline
    CHECK(near_eq(rt.update(3000, 12.0), 1000.0)); // 2000 over 2 s
    CHECK(near_eq(rt.update(2000, 13.0), 0.0)); // counter reset: re-baseline
    CHECK(near_eq(rt.update(2500, 14.0), 500.0)); // recovered after reset
    CHECK(near_eq(rt.update(9999, 14.0), 0.0)); // time did not advance
}

} // namespace

void run_tests_history() {
    test_history_ring();
    test_rate_tracker_fake_clock();
}
