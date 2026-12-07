#ifndef REDIRECTION_H
#define REDIRECTION_H

#include <string>
#include <vector>

// Owns descriptors until apply() duplicates and closes them.
class redirection
{
    int input_fd = -1;
    int output_fd = -1;
public:
    redirection() = default;
    redirection(const redirection&) = delete;
    redirection& operator=(const redirection&) = delete;
    ~redirection();
    bool parse(std::vector<std::string>& arguments);
    bool apply();
};

#endif
