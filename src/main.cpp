#include <string>
#include <limits.h>
#include <unistd.h>
#include <vector>
#include <cstdio>

#include "../include/display.h"
#include "../include/additional_func.h"
#include "../include/builtin_func.h"
#include "../include/ls_func.h"
#include "../include/system_commands.h"
#include "../include/signals.h"
#include "../include/pinfo.h"
#include "../include/search.h"
#include "../include/history.h"
#include "../include/command_list.h"
#include "../include/redirection.h"

using namespace std;

string home_dir;
static bool exit_requested = false;

bool shell_exiting()
{
    return exit_requested;
}

void execute_command(vector<string>& arguments)
{
    if(arguments.empty())
    {
        return;
    }
    const string name = arguments[0];
    bool builtin = name == "cd" || name == "echo" || name == "pwd" || name == "ls" ||
                   name == "pinfo" || name == "search" || name == "history" || name == "exit";
    if(!builtin)
    {
        system_command(arguments);
        return;
    }
    if(arguments.back() == "&")
    {
        arguments.pop_back();
    }
    redirection redirect;
    if(!redirect.parse(arguments))
    {
        return;
    }
    int save_in = dup(STDIN_FILENO);
    int save_out = dup(STDOUT_FILENO);
    if(save_in < 0 || save_out < 0)
    {
        perror("saving standard descriptors");
        if(save_in >= 0)
        {
            close(save_in);
        }
        if(save_out >= 0)
        {
            close(save_out);
        }
        return;
    }
    if(redirect.apply())
    {
        if(name == "exit")
        {
            exit_requested = true;
        }
        else if(name == "cd")
        {
            builtin_cd(arguments);
        }
        else if(name == "pwd")
        {
            builtin_pwd();
        }
        else if(name == "echo")
        {
            builtin_echo(arguments);
        }
        else if(name == "ls")
        {
            builtin_ls(arguments);
        }
        else if(name == "pinfo")
        {
            builtin_pinfo(arguments);
        }
        else if(name == "search")
        {
            builtin_search(arguments);
        }
        else if(name == "history")
        {
            builtin_history(arguments);
        }
    }
    if(dup2(save_in, STDIN_FILENO) < 0 || dup2(save_out, STDOUT_FILENO) < 0)
    {
        perror("restoring standard descriptors");
        exit_requested = true;
    }
    close(save_in);
    close(save_out);
}

int main()
{
    char cwd[PATH_MAX];
    if(!getcwd(cwd, sizeof(cwd)))
    {
        perror("shell startup directory");
        return 1;
    }
    home_dir = cwd;
    signal_check();
    initialize_history();
    while(!exit_requested)
    {
        reap_background();
        input_interrupted = 0;
        if(isatty(STDIN_FILENO))
        {
            string display = display_basic();
            write(STDOUT_FILENO, display.c_str(), display.size());
        }
        string input = read_line();
        if(input.empty())
        {
            if(isatty(STDIN_FILENO))
            {
                write(STDOUT_FILENO, "\n", 1);
            }
            break;
        }
        if(input.back() == '\n')
        {
            input.pop_back();
        }
        if(input.find_first_not_of(" \t\r") == string::npos)
        {
            continue;
        }
        add_history(input);
        execute_command_list(input);
    }
    shutdown_jobs();
    return 0;
}
