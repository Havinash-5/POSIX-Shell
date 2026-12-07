#include <unistd.h>
#include <sys/types.h>
#include <limits.h>
#include <fstream>
#include <sstream>
#include <vector>
#include <cstdlib>
#include <cerrno>
#include <cstdio>

#include "../include/pinfo.h"

using namespace std;

extern string home_dir;

static void write_string(const string& s, int fd = STDOUT_FILENO)
{
    write(fd, s.c_str(), s.size());
}

void builtin_pinfo(vector<string>& arguments)
{
    pid_t pid = getpid();
    if(arguments.size() > 2)
    {
        write_string("pinfo: Invalid arguments\n", STDERR_FILENO);
        return;
    }
    if(arguments.size() == 2)
    {
        const string& value = arguments[1];
        if(value.empty() || value.find_first_not_of("0123456789") != string::npos)
        {
            write_string("pinfo: expected a positive numeric PID\n", STDERR_FILENO);
            return;
        }
        errno = 0;
        char* end = nullptr;
        long number = strtol(value.c_str(), &end, 10);
        if(errno == ERANGE || *end != '\0' || number <= 0 || number > INT_MAX)
        {
            write_string("pinfo: PID out of range\n", STDERR_FILENO);
            return;
        }
        pid = static_cast<pid_t>(number);
    }
    string prefix = "/proc/" + to_string(pid);
    ifstream file(prefix + "/stat");
    string content;
    getline(file, content);
    size_t end_name = content.find_last_of(')');
    if(end_name == string::npos)
    {
        write_string("pinfo: process " + to_string(pid) + " not found or inaccessible\n", STDERR_FILENO);
        return;
    }
    // comm is parenthesized and can itself contain spaces or parentheses.
    istringstream fields(content.substr(end_name+1));
    vector<string> tokens;
    string token;
    while(fields >> token)
    {
        tokens.push_back(token);
    }
    if(tokens.size() < 21)
    {
        write_string("pinfo: failed to parse stat file\n", STDERR_FILENO);
        return;
    }
    string status = tokens[0];
    if(tokens[2] == tokens[5] && tokens[5] != "0" && tokens[5] != "-1")
    {
        status += "+";
    }
    write_string("Process Status -- " + status + "\n");
    write_string("memory -- " + tokens[20] + " {Virtual Memory}\n");

    char buf[PATH_MAX+1];
    ssize_t len = readlink((prefix + "/exe").c_str(), buf, sizeof(buf)-1);
    if(len < 0)
    {
        // A zombie or a process that exited during the query can lack /exe.
        write_string("Executable Path -- unavailable\n");
        return;
    }
    buf[len] = '\0';
    string path(buf);
    if(path == home_dir)
    {
        path = "~";
    }
    else if(!home_dir.empty() && path.compare(0, home_dir.size(), home_dir) == 0 &&
            (home_dir == "/" || path[home_dir.size()] == '/'))
    {
        path = "~" + (home_dir == "/" ? path : path.substr(home_dir.size()));
    }
    write_string("Executable Path -- " + path + "\n");
}
