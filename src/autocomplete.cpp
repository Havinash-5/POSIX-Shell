#include <unistd.h>
#include <dirent.h>
#include <sys/stat.h>
#include <cstdlib>
#include <algorithm>
#include <set>

#include "../include/autocomplete.h"

using namespace std;

static bool separator(char ch)
{
    return ch == ' ' || ch == '\t' || ch == ';' || ch == '|' ||
           ch == '&' || ch == '<' || ch == '>';
}

static void directory_matches(const string& directory, const string& prefix,
                              const string& typed_directory, bool executable,
                              set<string>& matches)
{
    DIR* dir = opendir(directory.c_str());
    if(!dir)
    {
        return;
    }
    dirent* entry;
    while((entry = readdir(dir)) != nullptr)
    {
        string name = entry->d_name;
        if(name == "." || name == ".." || name.compare(0, prefix.size(), prefix) != 0)
        {
            continue;
        }
        if(prefix.empty() && name[0] == '.')
        {
            continue;
        }
        string path = directory + "/" + name;
        struct stat st;
        bool directory_entry = stat(path.c_str(), &st) == 0 && S_ISDIR(st.st_mode);
        if(executable && (directory_entry || access(path.c_str(), X_OK) != 0))
        {
            continue;
        }
        matches.insert(typed_directory + name + (directory_entry ? "/" : ""));
    }
    closedir(dir);
}

vector<string> autocomplete_matches(const string& input, size_t cursor)
{
    cursor = min(cursor, input.size());
    size_t start = cursor;
    while(start > 0 && !separator(input[start-1]))
    {
        start--;
    }
    string token = input.substr(start, cursor-start);
    size_t previous = start;
    while(previous > 0 && (input[previous-1] == ' ' || input[previous-1] == '\t'))
    {
        previous--;
    }
    bool command_position = previous == 0 || input[previous-1] == ';' ||
                            input[previous-1] == '|' || input[previous-1] == '&';
    set<string> matches;
    size_t slash = token.find_last_of('/');
    string directory = slash == string::npos ? "." : token.substr(0, slash+1);
    string typed_directory = slash == string::npos ? "" : directory;
    string prefix = slash == string::npos ? token : token.substr(slash+1);
    directory_matches(directory, prefix, typed_directory, false, matches);

    if(command_position && slash == string::npos)
    {
        vector<string> builtins = {"cd", "echo", "pwd", "ls", "pinfo", "search", "history", "exit"};
        for(const auto& name : builtins)
        {
            if(name.compare(0, prefix.size(), prefix) == 0)
            {
                matches.insert(name);
            }
        }
        const char* path = getenv("PATH");
        string paths = path ? path : "";
        if(path)
        {
            size_t begin = 0;
            while(true)
            {
                size_t end = paths.find(':', begin);
                string part = paths.substr(begin, end == string::npos ? end : end-begin);
                directory_matches(part.empty() ? "." : part, prefix, "", true, matches);
                if(end == string::npos)
                {
                    break;
                }
                begin = end+1;
            }
        }
    }
    return vector<string>(matches.begin(), matches.end());
}

void autocomplete_input(string& input, size_t& cursor)
{
    vector<string> matches = autocomplete_matches(input, cursor);
    if(matches.empty())
    {
        write(STDOUT_FILENO, "\a", 1);
        return;
    }
    size_t start = cursor;
    while(start > 0 && !separator(input[start-1]))
    {
        start--;
    }
    string common = matches[0];
    for(size_t i=1; i<matches.size(); i++)
    {
        size_t j = 0;
        while(j < common.size() && j < matches[i].size() && common[j] == matches[i][j])
        {
            j++;
        }
        common.resize(j);
    }
    if(common.size() > cursor-start)
    {
        input.replace(start, cursor-start, common);
        cursor = start+common.size();
    }
    else if(matches.size() > 1)
    {
        string output = "\n";
        for(const auto& match : matches)
        {
            output += match + "  ";
        }
        output += "\n";
        write(STDOUT_FILENO, output.c_str(), output.size());
    }
}
