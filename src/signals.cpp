#include <signal.h>
#include <fcntl.h>
#include <unistd.h>
#include <sys/wait.h>
#include <termios.h>
#include <cerrno>
#include <cstdio>
#include <string>
#include <vector>

#include "../include/signals.h"

using namespace std;

static volatile sig_atomic_t fg_pid = -1;
volatile sig_atomic_t input_interrupted = 0;
static int terminal_fd = -1;
static pid_t shell_group = -1;

struct background_job
{
    pid_t pid;
    pid_t group;
};
static vector<background_job> background_jobs;

static void sigchld_handler(int)
{
    // Wake read/wait only. Reaping and printing happen outside the handler.
}

static void sigint_handler(int sig)
{
    int saved_errno = errno;
    if(fg_pid > 0)
    {
        kill(-static_cast<pid_t>(fg_pid), sig);
    }
    else if(sig == SIGINT)
    {
        input_interrupted = 1;
        write(STDOUT_FILENO, "\n", 1);
    }
    errno = saved_errno;
}

void signal_check()
{
    if(isatty(STDIN_FILENO) && tcgetpgrp(STDIN_FILENO) >= 0)
    {
        // A nested shell waits until its parent gives it the terminal.
        signal(SIGTTIN, SIG_DFL);
        while(tcgetpgrp(STDIN_FILENO) != getpgrp())
        {
            if(kill(-getpgrp(), SIGTTIN) < 0)
            {
                break;
            }
        }
        signal(SIGTTOU, SIG_IGN);
        signal(SIGTTIN, SIG_IGN);
        if(setpgid(0, 0) < 0 && errno != EACCES && errno != EPERM)
        {
            perror("shell setpgid");
        }
        shell_group = getpgrp();
        terminal_fd = dup(STDIN_FILENO);
        if(terminal_fd >= 0)
        {
            fcntl(terminal_fd, F_SETFD, FD_CLOEXEC);
            if(tcsetpgrp(terminal_fd, shell_group) < 0)
            {
                perror("shell tcsetpgrp");
                close(terminal_fd);
                terminal_fd = -1;
            }
        }
    }
    struct sigaction action = {};
    sigemptyset(&action.sa_mask);
    action.sa_handler = sigchld_handler;
    sigaction(SIGCHLD, &action, nullptr);
    action.sa_handler = sigint_handler;
    sigaction(SIGINT, &action, nullptr);
    sigaction(SIGTSTP, &action, nullptr);
    signal(SIGQUIT, SIG_IGN);
}

void prepare_child(pid_t group, bool background)
{
    if(setpgid(0, group) < 0)
    {
        perror("child setpgid");
        _exit(1);
    }
    if(!background && terminal_fd >= 0)
    {
        // SIGTTOU is still ignored while handing over terminal ownership.
        if(tcsetpgrp(terminal_fd, getpgrp()) < 0)
        {
            perror("child tcsetpgrp");
            _exit(1);
        }
    }
    for(int sig : {SIGCHLD, SIGINT, SIGTSTP, SIGTTIN, SIGTTOU, SIGQUIT, SIGPIPE})
    {
        signal(sig, SIG_DFL);
    }
    sigset_t empty;
    sigemptyset(&empty);
    sigprocmask(SIG_SETMASK, &empty, nullptr);
    if(terminal_fd >= 0)
    {
        close(terminal_fd);
    }
}

void register_background(const vector<pid_t>& children, pid_t group)
{
    for(pid_t pid : children)
    {
        background_jobs.push_back({pid, group});
    }
    string message = "[" + to_string(group) + "]\n";
    write(STDOUT_FILENO, message.c_str(), message.size());
}

bool reap_background()
{
    bool reported = false;
    for(auto i=background_jobs.begin(); i!=background_jobs.end(); )
    {
        int status = 0;
        pid_t result = waitpid(i->pid, &status, WNOHANG | WUNTRACED | WCONTINUED);
        if(result > 0 && (WIFEXITED(status) || WIFSIGNALED(status)))
        {
            string message = "\n[" + to_string(i->pid) + "] " +
                (WIFEXITED(status) ? "exited with status " + to_string(WEXITSTATUS(status)) :
                 "killed by signal " + to_string(WTERMSIG(status))) + "\n";
            write(STDOUT_FILENO, message.c_str(), message.size());
            reported = true;
            i = background_jobs.erase(i);
        }
        else if(result < 0 && errno == ECHILD)
        {
            i = background_jobs.erase(i);
        }
        else
        {
            i++;
        }
    }
    return reported;
}

void wait_foreground(const vector<pid_t>& children, pid_t group)
{
    fg_pid = group;
    termios saved;
    bool restore_terminal = terminal_fd >= 0 && tcgetattr(terminal_fd, &saved) == 0;
    if(terminal_fd >= 0 && tcsetpgrp(terminal_fd, group) < 0 && errno != ESRCH)
    {
        perror("foreground tcsetpgrp");
    }
    bool stopped = false;
    for(pid_t pid : children)
    {
        int status = 0;
        pid_t result;
        do
        {
            result = waitpid(pid, &status, WUNTRACED);
        } while(result < 0 && errno == EINTR);
        if(result > 0 && WIFSTOPPED(status))
        {
            if(!stopped)
            {
                kill(-group, SIGSTOP);
                stopped = true;
            }
            background_jobs.push_back({pid, group});
        }
        else if(result < 0 && errno != ECHILD)
        {
            perror("waitpid");
        }
    }
    if(terminal_fd >= 0)
    {
        tcsetpgrp(terminal_fd, shell_group);
        if(restore_terminal)
        {
            tcsetattr(terminal_fd, TCSANOW, &saved);
        }
    }
    fg_pid = -1;
    if(stopped)
    {
        string message = "\nProcess [" + to_string(group) + "] stopped and moved to background.\n";
        write(STDOUT_FILENO, message.c_str(), message.size());
    }
    reap_background();
}

void shutdown_jobs()
{
    for(const auto& job : background_jobs)
    {
        kill(-job.group, SIGHUP);
        kill(-job.group, SIGCONT);
    }
    reap_background();
    if(terminal_fd >= 0)
    {
        close(terminal_fd);
        terminal_fd = -1;
    }
}
