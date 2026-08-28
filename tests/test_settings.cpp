#include "harness.h"

#include "fixture_fs.h"

#include "core/settings.h"

namespace {

void test_parse() {
    tmog::Settings s = tmog::parse_settings(
        "# a comment\n"
        "\n"
        "theme=amber-phosphor\n"
        "  refresh_ms = 500  \n"
        "cmd=a=b=c\n"          // value keeps its '='s
        "not a pair\n"         // ignored, does not poison the rest
        "empty=\n"
        "=nokey\n"             // ignored
        "after=survives\n");
    CHECK(s.values.size() == 5);
    CHECK(s.get("theme", "?") == "amber-phosphor");
    CHECK(s.get("refresh_ms", "?") == "500"); // trimmed both sides
    CHECK(s.get("cmd", "?") == "a=b=c");
    CHECK(s.has("empty") && s.get("empty", "?") == "");
    CHECK(s.get("after", "?") == "survives");
    CHECK(!s.has("not a pair"));
}

void test_get_int() {
    tmog::Settings s = tmog::parse_settings(
        "good=1500\nneg=-5\nbad=12x\nblank=\n");
    CHECK(s.get_int("good", 0) == 1500);
    CHECK(s.get_int("neg", 0) == -5);
    CHECK(s.get_int("bad", 7) == 7);    // trailing garbage -> default
    CHECK(s.get_int("blank", 7) == 7);
    CHECK(s.get_int("absent", 7) == 7);
    s.set_int("v", -42);
    CHECK(s.get("v", "?") == "-42");
}

void test_round_trip() {
    tmog::Settings s;
    s.set("theme", "mono");
    s.set_int("refresh_ms", 500);
    s.set("cmd", "a=b c");
    s.set("empty", "");
    tmog::Settings back = tmog::parse_settings(tmog::serialize_settings(s));
    CHECK(back.values == s.values); // exact round-trip
    // deterministic output: serializing twice is identical
    CHECK(tmog::serialize_settings(s) == tmog::serialize_settings(back));
}

void test_file_round_trip() {
    FixtureFS fx;
    // parent dir does not exist yet: save must create it (one level)
    std::string path = fx.root() + "/evildojo-tmog/settings.conf";
    tmog::Settings s;
    s.set("theme", "blue-phosphor");
    s.set_int("proc_sort", 3);
    CHECK(tmog::save_settings(s, path));
    tmog::Settings back;
    CHECK(tmog::load_settings(back, path));
    CHECK(back.values == s.values);
    // overwrite keeps working
    s.set_int("proc_sort", 1);
    CHECK(tmog::save_settings(s, path));
    CHECK(tmog::load_settings(back, path));
    CHECK(back.get_int("proc_sort", 0) == 1);

    tmog::Settings missing;
    CHECK(!tmog::load_settings(missing, fx.root() + "/nope.conf"));
}

} // namespace

void run_tests_settings() {
    test_parse();
    test_get_int();
    test_round_trip();
    test_file_round_trip();
}
