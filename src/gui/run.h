#ifndef EVILDOJO_TMOG_GUI_RUN_H
#define EVILDOJO_TMOG_GUI_RUN_H

// Qt-free entry point so main.cpp compiles without Qt headers.
namespace tmog_gui {

// smoke=true: run offscreen-friendly, auto-quit after a few samples and
// print "gui-smoke PASSED" (used for automated checks).
int run(int& argc, char** argv, bool smoke);

} // namespace tmog_gui

#endif
