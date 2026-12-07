#include <unistd.h>
#include <vector>

#include "../include/command_list.h"
#include "../include/additional_func.h"
#include "../include/pipeline.h"

using namespace std;

void execute_command(vector<string>& arguments);
bool shell_exiting();

static void run_commands(vector<vector<string>>& pipeline, bool background)
{
    if(pipeline.size() == 1)
    {
        if(background)
        {
            pipeline[0].push_back("&");
        }
        execute_command(pipeline[0]);
    }
    else if(!pipeline.empty())
    {
        execute_pipeline(pipeline, background);
    }
}

void execute_command_list(const string& input)
{
    // Complete tokenization before dispatching any command.
    vector<string> tokens = tokenize(input);
    vector<vector<string>> pipeline;
    vector<string> current;
    for(const auto& arg : tokens)
    {
        if(arg == "|" || arg == ";" || arg == "&")
        {
            if(current.empty())
            {
                if(arg == ";" && pipeline.empty())
                {
                    continue;
                }
                string message = "syntax error: missing command before " + arg + "\n";
                write(STDERR_FILENO, message.c_str(), message.size());
                return;
            }
            pipeline.push_back(current);
            current.clear();
            if(arg != "|")
            {
                run_commands(pipeline, arg == "&");
                pipeline.clear();
                if(shell_exiting())
                {
                    return;
                }
            }
        }
        else
        {
            current.push_back(arg);
        }
    }
    if(current.empty() && !pipeline.empty())
    {
        string message = "syntax error: missing command after |\n";
        write(STDERR_FILENO, message.c_str(), message.size());
        return;
    }
    if(!current.empty())
    {
        pipeline.push_back(current);
        run_commands(pipeline, false);
    }
}
