#include <unistd.h>
#include <dirent.h>
#include <sys/stat.h>
#include <cstdio>
#include <vector>
#include <set>
#include <utility>

#include "../include/search.h"

using namespace std;

static void write_str(const string& s, int fd = STDOUT_FILENO)
{
    write(fd, s.c_str(), s.size());
}

static bool search_file(const string& directory, const string& file)
{
    vector<string> pending = {directory};
    set<pair<dev_t, ino_t>> visited;
    while(!pending.empty())
    {
        string path = pending.back();
        pending.pop_back();
        struct stat st;
        if(lstat(path.c_str(), &st) != 0 || !S_ISDIR(st.st_mode) ||
           !visited.insert({st.st_dev, st.st_ino}).second)
        {
            continue;
        }
        DIR* dir = opendir(path.c_str());
        if(!dir)
        {
            perror(("search: " + path).c_str());
            continue;
        }
        dirent* entry;
        while((entry = readdir(dir)) != nullptr)
        {
            string name = entry->d_name;
            if(name == "." || name == "..")
            {
                continue;
            }
            if(name == file)
            {
                closedir(dir);
                return true;
            }
            string full = path + "/" + name;
            if(lstat(full.c_str(), &st) == 0 && S_ISDIR(st.st_mode))
            {
                pending.push_back(full);
            }
        }
        closedir(dir);
    }
    return false;
}

void builtin_search(vector<string>& arguments)
{
    if(arguments.size() != 2)
    {
        write_str("Invalid arguments\nCorrect syntax: search <filename>\n", STDERR_FILENO);
        return;
    }
    write_str(search_file(".", arguments[1]) ? "True\n" : "False\n");
}
