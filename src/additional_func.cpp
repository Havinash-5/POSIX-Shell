#include <cstring>
#include <vector>

#include "../include/additional_func.h"
#include "../include/input_editor.h"

using namespace std;

string read_line()
{
    return read_input_line();
}

vector<string> tokenize(const string& input)
{
    string spaced;
    for(size_t i=0; i<input.size(); i++)
    {
        char ch = input[i];
        if(ch == ';' || ch == '&' || ch == '|' || ch == '<' || ch == '>')
        {
            spaced += ' ';
            spaced += ch;
            if(ch == '>' && i+1 < input.size() && input[i+1] == '>')
            {
                spaced += input[++i];
            }
            spaced += ' ';
        }
        else
        {
            spaced += ch;
        }
    }
    vector<char> buffer(spaced.begin(), spaced.end());
    buffer.push_back('\0');
    vector<string> tokens;
    char* token = strtok(buffer.data(), " \t\r\n");
    while(token)
    {
        tokens.push_back(token);
        token = strtok(nullptr, " \t\r\n");
    }
    return tokens;
}
