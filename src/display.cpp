#include <string>
#include <unistd.h>       
#include <sys/types.h>    
#include <pwd.h>
#include <cstdlib>
#include <limits.h>       

#include "../include/display.h"

using namespace std;


extern string home_dir;            

static string get_username()
{
    const char* u = getenv("USER");
    if(u)
    {
        return string(u);
    }
    else
    {
        struct passwd* pw = getpwuid(getuid());
        return pw ? string(pw->pw_name) : to_string(getuid());
    }
}

static string get_hostname()
{
    char hostname[HOST_NAME_MAX + 1] = {}; 
    if(gethostname(hostname,sizeof(hostname)-1)==0) 
    {
        return string(hostname);
    }
    return "host";
}

static string cwd_path()
{
    char buf[PATH_MAX];
    if(getcwd(buf,sizeof(buf))) 
    {
        return string(buf);
    }
    return string("");
}

static string final_cwd(const string& p)
{
    if (!home_dir.empty() && (p == home_dir ||
        (p.compare(0, home_dir.size(), home_dir) == 0 &&
         (home_dir == "/" || p[home_dir.size()] == '/'))))
    {
        if (p==home_dir) 
        {
            return "~";
        }
        return "~" + (home_dir == "/" ? p : p.substr(home_dir.size()));
    }
    return p;
}

string display_basic()
{
    string user = get_username();
    string host = get_hostname();
    string cwd = final_cwd(cwd_path());
    return user + "@" + host + ":" + cwd + "> ";
}