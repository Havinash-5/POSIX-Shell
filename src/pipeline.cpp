#include <unistd.h>
#include <sys/wait.h>
#include <vector>
#include <string>
#include <cstdio>
#include <cerrno>

#include "../include/pipeline.h"
#include "../include/redirection.h"
#include "../include/signals.h"

using namespace std;

void execute_pipeline(vector<vector<string>>& arguments, bool background)
{
    if(arguments.empty())
    {
        return;
    }
    vector<pid_t> children;
    int previous_read = -1;
    pid_t group = 0;
    for(size_t i=0; i<arguments.size(); i++)
    {
        int pipe_fd[2] = {-1, -1};
        if(i+1 < arguments.size() && pipe(pipe_fd) < 0)
        {
            perror("pipe");
            break;
        }
        pid_t pid = fork();
        if(pid < 0)
        {
            perror("fork");
            if(pipe_fd[0] >= 0)
            {
                close(pipe_fd[0]);
                close(pipe_fd[1]);
            }
            break;
        }
        if(pid == 0)
        {
            prepare_child(group, background);
            if((previous_read >= 0 && dup2(previous_read, STDIN_FILENO) < 0) ||
               (pipe_fd[1] >= 0 && dup2(pipe_fd[1], STDOUT_FILENO) < 0))
            {
                perror("pipeline dup2");
                _exit(1);
            }
            if(previous_read >= 0)
            {
                close(previous_read);
            }
            if(pipe_fd[0] >= 0)
            {
                close(pipe_fd[0]);
                close(pipe_fd[1]);
            }
            // Redirection is applied after pipe endpoints, on every stage.
            redirection redirect;
            if(!redirect.parse(arguments[i]) || !redirect.apply() || arguments[i].empty())
            {
                _exit(1);
            }
            vector<char*> arg_char;
            for(auto& arg : arguments[i])
            {
                arg_char.push_back(&arg[0]);
            }
            arg_char.push_back(nullptr);
            // Keep the requested execvp execution pattern for pipeline stages.
            execvp(arg_char[0], arg_char.data());
            perror(arg_char[0]);
            _exit(127);
        }
        if(group == 0)
        {
            group = pid;
        }
        if(setpgid(pid, group) < 0 && errno != EACCES && errno != ESRCH)
        {
            perror("pipeline setpgid");
        }
        children.push_back(pid);
        if(previous_read >= 0)
        {
            close(previous_read);
        }
        if(pipe_fd[1] >= 0)
        {
            close(pipe_fd[1]);
        }
        previous_read = pipe_fd[0];
    }
    if(previous_read >= 0)
    {
        close(previous_read);
    }
    if(children.size() != arguments.size() && group > 0)
    {
        kill(-group, SIGTERM);
    }
    if(!children.empty())
    {
        if(background)
        {
            register_background(children, group);
        }
        else
        {
            wait_foreground(children, group);
        }
    }
}
