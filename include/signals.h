#ifndef SIGNALS_H
#define SIGNALS_H

#include <signal.h>
#include <sys/types.h>
#include <vector>

extern volatile sig_atomic_t input_interrupted;

void signal_check();
void prepare_child(pid_t group, bool background);
void register_background(const std::vector<pid_t>& children, pid_t group);
void wait_foreground(const std::vector<pid_t>& children, pid_t group);
bool reap_background();
void shutdown_jobs();

#endif
