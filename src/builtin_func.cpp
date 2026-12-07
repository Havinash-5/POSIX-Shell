#include <unistd.h>
#include <limits.h>
#include <string.h>
#include <errno.h>

#include "../include/builtin_func.h"

using namespace std;

extern string home_dir;
static string prev_dir = "";

void builtin_cd(vector<string>& arguments)
{
    if(arguments.size()>2)
    {
        write(STDERR_FILENO, "Invalid arguments\n", 18);
        return;
    }

    char cwd[PATH_MAX];
    if(!getcwd(cwd, sizeof(cwd)))
    {
        perror("cd: getcwd");
        return;
    }
    string curr_dir = cwd;

    string next;
    bool verify = false;
    if(arguments.size() == 1)
    {
        next = home_dir;
    }
    else if(arguments[1] == "-")
    {
        if(prev_dir.empty())
        {
            write(STDERR_FILENO, "cd: prev_dir not set\n", 21);
            return;
        }
        verify = true;
        next = prev_dir;
    }
    else if(arguments[1] == "~")
    {
        next = home_dir;
    }
    else 
    {
        next = arguments[1];
        if(next.compare(0, 2, "~/") == 0)
        {
            next = home_dir + next.substr(1);
        }
    }


    if(chdir(next.c_str()) != 0)
    {
        perror("cd");
    }
    else
    {
        prev_dir = curr_dir;
        if(verify)
        {
            char temp[PATH_MAX];
            if (getcwd(temp, sizeof(temp)) != nullptr) 
            {
                write(STDOUT_FILENO, temp, strlen(temp));
                write(STDOUT_FILENO, "\n", 1);
            }
        }
    }
}


void builtin_pwd()
{
    char cwd[PATH_MAX];
    if(getcwd(cwd,sizeof(cwd)) != nullptr)
    {
        write(STDOUT_FILENO, cwd, strlen(cwd));
        write(STDOUT_FILENO, "\n", 1);
    }
    else
    {
        perror("pwd");
    }
}


void builtin_echo(vector<string>& arguments)
{
    for(size_t i = 1;i < arguments.size(); i++)
    {
        if(i>1)
        {
            write(STDOUT_FILENO, " ", 1);
        }
        write(STDOUT_FILENO, arguments[i].c_str(), arguments[i].size());
    }
    write(STDOUT_FILENO, "\n", 1);
}