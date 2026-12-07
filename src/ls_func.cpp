#include <unistd.h>
#include <dirent.h>
#include <sys/stat.h>
#include <sys/sysmacros.h>
#include <pwd.h>
#include <grp.h>
#include <ctime>
#include <cstring>
#include <algorithm>
#include <sstream>
#include <iomanip>
#include <limits.h>
#include <cstdio>

#include "../include/ls_func.h"

using namespace std;

extern string home_dir;

static void write_str(const string& s, int fd = STDOUT_FILENO)
{
    write(fd, s.c_str(), s.size());
}

static string check_file_permissions(mode_t a)
{
    string ans = "----------";
    if(S_ISDIR(a)) ans[0] = 'd';
    else if(S_ISLNK(a)) ans[0] = 'l';
    else if(S_ISCHR(a)) ans[0] = 'c';
    else if(S_ISBLK(a)) ans[0] = 'b';
    else if(S_ISFIFO(a)) ans[0] = 'p';
    else if(S_ISSOCK(a)) ans[0] = 's';
    const mode_t modes[] = {S_IRUSR, S_IWUSR, S_IXUSR, S_IRGRP, S_IWGRP,
                            S_IXGRP, S_IROTH, S_IWOTH, S_IXOTH};
    const char* symbols = "rwxrwxrwx";
    for(size_t i=0; i<9; i++)
    {
        if(a & modes[i]) ans[i+1] = symbols[i];
    }
    if(a & S_ISUID) ans[3] = (a & S_IXUSR) ? 's' : 'S';
    if(a & S_ISGID) ans[6] = (a & S_IXGRP) ? 's' : 'S';
    if(a & S_ISVTX) ans[9] = (a & S_IXOTH) ? 't' : 'T';
    return ans;
}

struct file_details
{
    string path, name, owner, group, size;
    struct stat st;
};

static bool get_details(const string& path, const string& name, bool follow, file_details& detail)
{
    detail.path = path;
    detail.name = name;
    int result = follow ? stat(path.c_str(), &detail.st) : lstat(path.c_str(), &detail.st);
    if(result != 0 && follow)
    {
        // A dangling symlink is still an entry and must remain visible.
        result = lstat(path.c_str(), &detail.st);
    }
    if(result != 0)
    {
        perror(("ls: " + path).c_str());
        return false;
    }
    struct passwd* pw = getpwuid(detail.st.st_uid);
    detail.owner = pw ? pw->pw_name : to_string(detail.st.st_uid);
    struct group* gr = getgrgid(detail.st.st_gid);
    detail.group = gr ? gr->gr_name : to_string(detail.st.st_gid);
    if(S_ISCHR(detail.st.st_mode) || S_ISBLK(detail.st.st_mode))
    {
        detail.size = to_string(major(detail.st.st_rdev)) + ", " + to_string(minor(detail.st.st_rdev));
    }
    else
    {
        detail.size = to_string(detail.st.st_size);
    }
    return true;
}

static void print_entries(const vector<file_details>& details, bool long_format)
{
    size_t links = 1, owners = 1, groups = 1, sizes = 1;
    for(const auto& detail : details)
    {
        links = max(links, to_string(detail.st.st_nlink).size());
        owners = max(owners, detail.owner.size());
        groups = max(groups, detail.group.size());
        sizes = max(sizes, detail.size.size());
    }
    for(const auto& detail : details)
    {
        if(!long_format)
        {
            write_str(detail.name + "\n");
            continue;
        }
        char print_time[80] = {};
        time_t now = time(nullptr);
        const char* format = (difftime(now, detail.st.st_mtime) > 15778476 ||
                              difftime(detail.st.st_mtime, now) > 0) ? "%b %e  %Y" : "%b %e %H:%M";
        struct tm* date = localtime(&detail.st.st_mtime);
        if(date)
        {
            strftime(print_time, sizeof(print_time), format, date);
        }
        ostringstream output;
        output << check_file_permissions(detail.st.st_mode) << " "
               << right << setw(links) << detail.st.st_nlink << " "
               << left << setw(owners) << detail.owner << " "
               << setw(groups) << detail.group << " "
               << right << setw(sizes) << detail.size << " "
               << print_time << " " << detail.name;
        if(S_ISLNK(detail.st.st_mode))
        {
            char target[PATH_MAX+1];
            ssize_t len = readlink(detail.path.c_str(), target, sizeof(target)-1);
            if(len >= 0)
            {
                target[len] = '\0';
                output << " -> " << target;
            }
            else
            {
                perror(("ls: " + detail.path).c_str());
            }
        }
        output << "\n";
        write_str(output.str());
    }
}

static void print_directory(const string& path, bool all, bool long_format)
{
    DIR* dir = opendir(path.c_str());
    if(!dir)
    {
        perror(("ls: " + path).c_str());
        return;
    }
    vector<string> names;
    dirent* entry;
    while((entry = readdir(dir)) != nullptr)
    {
        string name = entry->d_name;
        if(all || name[0] != '.')
        {
            names.push_back(name);
        }
    }
    closedir(dir);
    sort(names.begin(), names.end());
    vector<file_details> details;
    blkcnt_t blocks = 0;
    for(const auto& name : names)
    {
        file_details detail;
        if(get_details(path + "/" + name, name, false, detail))
        {
            blocks += detail.st.st_blocks;
            details.push_back(detail);
        }
    }
    if(long_format)
    {
        write_str("total " + to_string((blocks+1)/2) + "\n");
    }
    print_entries(details, long_format);
}

void builtin_ls(vector<string>& arguments)
{
    bool all = false, long_format = false, options = true;
    vector<string> destinations;
    for(size_t i=1; i<arguments.size(); i++)
    {
        const string& arg = arguments[i];
        if(options && arg == "--")
        {
            options = false;
        }
        else if(options && arg.size() > 1 && arg[0] == '-')
        {
            for(size_t j=1; j<arg.size(); j++)
            {
                if(arg[j] == 'a') all = true;
                else if(arg[j] == 'l') long_format = true;
                else
                {
                    write_str("ls: invalid option -- " + string(1, arg[j]) + "\n", STDERR_FILENO);
                    return;
                }
            }
        }
        else
        {
            string path = arg;
            if(path == "~") path = home_dir;
            else if(path.compare(0, 2, "~/") == 0) path = home_dir + path.substr(1);
            destinations.push_back(path);
        }
    }
    if(destinations.empty()) destinations.push_back(".");
    sort(destinations.begin(), destinations.end());
    vector<file_details> files;
    vector<string> directories;
    for(const auto& path : destinations)
    {
        file_details detail;
        if(!get_details(path, path, !long_format, detail)) continue;
        if(S_ISDIR(detail.st.st_mode)) directories.push_back(path);
        else files.push_back(detail);
    }
    print_entries(files, long_format);
    for(size_t i=0; i<directories.size(); i++)
    {
        if(!files.empty() || i > 0) write_str("\n");
        if(destinations.size() > 1) write_str(directories[i] + ":\n");
        print_directory(directories[i], all, long_format);
    }
}
