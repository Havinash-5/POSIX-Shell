#ifndef HISTORY_H
#define HISTORY_H

#include <string>
#include <vector>

void initialize_history();
void add_history(const std::string& command);
const std::vector<std::string>& get_history();
void builtin_history(std::vector<std::string>& arguments);

#endif
