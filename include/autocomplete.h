#ifndef AUTOCOMPLETE_H
#define AUTOCOMPLETE_H

#include <string>
#include <vector>

std::vector<std::string> autocomplete_matches(const std::string& input, size_t cursor);
void autocomplete_input(std::string& input, size_t& cursor);

#endif
