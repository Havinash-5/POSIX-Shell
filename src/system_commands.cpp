#include <unistd.h>
#include <cstdio>
#include <string>
#include <vector>
#include <cerrno>

#include "../include/system_commands.h"
#include "../include/signals.h"
#include "../include/redirection.h"

using namespace std;

void system_command(vector<string>& arguments)
{
    if(arguments.empty())
    {
        return;
    }
    bool background = arguments.back() == "&";
    if(background)
    {
        arguments.pop_back();
    }
    if(arguments.empty())
    {
        return;
    }
    pid_t pid = fork();
    if(pid < 0)
    {
        perror("fork");
        return;
    }
    if(pid == 0)
    {
        prepare_child(0, background);
        redirection redirect;
        if(!redirect.parse(arguments) || !redirect.apply() || arguments.empty())
        {
            _exit(1);
        }
        vector<char*> arg_char;
        for(auto& arg : arguments)
        {
            arg_char.push_back(&arg[0]);
        }
        arg_char.push_back(nullptr);
        execvp(arg_char[0], arg_char.data());
        perror(arg_char[0]);
        _exit(127);
    }
    if(setpgid(pid, pid) < 0 && errno != EACCES && errno != ESRCH)
    {
        perror("parent setpgid");
    }
    if(background)
    {
        register_background({pid}, pid);
    }
    else
    {
        wait_foreground({pid}, pid);
    }
}
