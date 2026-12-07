#ifndef BUILTIN_FUNC_H
#define BUILTIN_FUNC_H

#include <vector>
#include <string>

void builtin_cd(std::vector<std::string>& args);
void builtin_pwd();
void builtin_echo(std::vector<std::string>& args);

#endif
