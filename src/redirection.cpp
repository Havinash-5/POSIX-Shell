#include <unistd.h>
#include <fcntl.h>
#include <cstdio>

#include "../include/redirection.h"

using namespace std;

redirection::~redirection()
{
    if(input_fd >= 0)
    {
        close(input_fd);
    }
    if(output_fd >= 0)
    {
        close(output_fd);
    }
}

bool redirection::parse(vector<string>& arguments)
{
    vector<string> final_arguments;
    for(size_t i=0; i<arguments.size(); i++)
    {
        string op = arguments[i];
        if(op != "<" && op != ">" && op != ">>")
        {
            final_arguments.push_back(op);
            continue;
        }
        if(i+1 == arguments.size() || arguments[i+1] == "<" ||
           arguments[i+1] == ">" || arguments[i+1] == ">>")
        {
            string msg = "redirection: missing filename after " + op + "\n";
            write(STDERR_FILENO, msg.c_str(), msg.size());
            return false;
        }
        const string& path = arguments[++i];
        int flags = op == "<" ? O_RDONLY : O_WRONLY | O_CREAT |
                    (op == ">" ? O_TRUNC : O_APPEND);
        int fd = open(path.c_str(), flags, 0644);
        if(fd < 0)
        {
            perror(path.c_str());
            return false;
        }
        int& destination = op == "<" ? input_fd : output_fd;
        if(destination >= 0)
        {
            close(destination);
        }
        destination = fd;
    }
    arguments.swap(final_arguments);
    return true;
}

bool redirection::apply()
{
    if(input_fd >= 0 && dup2(input_fd, STDIN_FILENO) < 0)
    {
        perror("input dup2");
        return false;
    }
    if(output_fd >= 0 && dup2(output_fd, STDOUT_FILENO) < 0)
    {
        perror("output dup2");
        return false;
    }
    if(input_fd >= 0)
    {
        close(input_fd);
        input_fd = -1;
    }
    if(output_fd >= 0)
    {
        close(output_fd);
        output_fd = -1;
    }
    return true;
}
