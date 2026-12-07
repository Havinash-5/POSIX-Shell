#include <unistd.h>
#include <limits.h>
#include <fcntl.h>
#include <cstdio>
#include <cerrno>
#include <fstream>
#include <algorithm>

#include "../include/history.h"

using namespace std;

static vector<string> commands;
static string history_path;

void initialize_history()
{
    char cwd[PATH_MAX];
    commands.clear();
    if(!getcwd(cwd, sizeof(cwd)))
    {
        perror("history: getcwd");
        return;
    }
    // Keep the path fixed even when cd changes the current directory.
    history_path = string(cwd) + "/.myshell_history";
    ifstream file(history_path);
    string line;
    while(getline(file, line))
    {
        if(line.find_first_not_of(" \t\r") != string::npos)
        {
            commands.push_back(line);
            if(commands.size() > 20)
            {
                commands.erase(commands.begin());
            }
        }
    }
}

void add_history(const string& command)
{
    if(command.find_first_not_of(" \t\r\n") == string::npos)
    {
        return;
    }
    // Consecutive duplicates are omitted, as in the assignment example.
    if(!commands.empty() && commands.back() == command)
    {
        return;
    }
    commands.push_back(command);
    if(commands.size() > 20)
    {
        commands.erase(commands.begin());
    }
    if(history_path.empty())
    {
        return;
    }

    string contents;
    for(const auto& entry : commands)
    {
        contents += entry + "\n";
    }
    string temporary = history_path + "." + to_string(getpid()) + ".tmp";
    int fd = open(temporary.c_str(), O_WRONLY | O_CREAT | O_TRUNC, 0600);
    if(fd < 0)
    {
        perror("history: open");
        return;
    }
    size_t offset = 0;
    bool success = true;
    while(offset < contents.size())
    {
        ssize_t n = write(fd, contents.data() + offset, contents.size() - offset);
        if(n < 0 && errno == EINTR)
        {
            continue;
        }
        if(n <= 0)
        {
            perror("history: write");
            success = false;
            break;
        }
        offset += static_cast<size_t>(n);
    }
    if(close(fd) < 0)
    {
        perror("history: close");
        success = false;
    }
    if(success && rename(temporary.c_str(), history_path.c_str()) != 0)
    {
        perror("history: rename");
        success = false;
    }
    if(!success)
    {
        unlink(temporary.c_str());
    }
}

const vector<string>& get_history()
{
    return commands;
}

void builtin_history(vector<string>& arguments)
{
    size_t count = 10;
    bool valid = arguments.size() <= 2;
    if(arguments.size() == 2)
    {
        count = 0;
        if(arguments[1].empty())
        {
            valid = false;
        }
        for(char ch : arguments[1])
        {
            if(ch < '0' || ch > '9' || count > 20)
            {
                valid = false;
                break;
            }
            count = count * 10 + static_cast<size_t>(ch - '0');
        }
        valid = valid && count <= 20;
    }
    if(!valid)
    {
        string msg = "history: Invalid arguments (use history [0-20])\n";
        write(STDERR_FILENO, msg.c_str(), msg.size());
        return;
    }
    count = min(count, commands.size());
    for(size_t i=commands.size()-count; i<commands.size(); i++)
    {
        string line = commands[i] + "\n";
        write(STDOUT_FILENO, line.c_str(), line.size());
    }
}
