#include <unistd.h>
#include <termios.h>
#include <poll.h>
#include <cerrno>
#include <cstdio>

#include "../include/input_editor.h"
#include "../include/autocomplete.h"
#include "../include/history.h"
#include "../include/display.h"
#include "../include/signals.h"

using namespace std;

// Restore canonical input before executing a command or launching another shell.
class terminal_mode
{
    termios saved;
    bool active = false;
public:
    bool enable()
    {
        if(tcgetattr(STDIN_FILENO, &saved) != 0)
        {
            return false;
        }
        termios raw = saved;
        raw.c_lflag &= ~(ICANON | ECHO);
        raw.c_cc[VMIN] = 1;
        raw.c_cc[VTIME] = 0;
        active = tcsetattr(STDIN_FILENO, TCSANOW, &raw) == 0;
        return active;
    }
    ~terminal_mode()
    {
        if(active)
        {
            tcsetattr(STDIN_FILENO, TCSANOW, &saved);
        }
    }
};

static bool read_character(char& ch)
{
    ssize_t n;
    do
    {
        if(input_interrupted)
        {
            return false;
        }
        n = read(STDIN_FILENO, &ch, 1);
        if(n < 0 && errno == EINTR)
        {
            if(input_interrupted)
            {
                return false;
            }
            if(reap_background() && isatty(STDIN_FILENO))
            {
                // Let the editor redraw the current buffer after notifications.
                ch = 0;
                return true;
            }
        }
    } while(n < 0 && errno == EINTR);
    return n == 1;
}

static bool escape_character(char& ch)
{
    pollfd fd = {STDIN_FILENO, POLLIN, 0};
    return poll(&fd, 1, 100) > 0 && read_character(ch);
}

static void redraw(const string& input, size_t cursor)
{
    string output = "\r\033[2K" + display_basic() + input;
    if(cursor < input.size())
    {
        output += "\033[" + to_string(input.size()-cursor) + "D";
    }
    write(STDOUT_FILENO, output.c_str(), output.size());
}

string read_input_line()
{
    terminal_mode terminal;
    bool interactive = isatty(STDIN_FILENO);
    if(interactive && !terminal.enable())
    {
        perror("terminal input");
        return "";
    }
    string input, draft;
    size_t cursor = 0;
    const auto& history = get_history();
    size_t position = history.size();
    char ch;
    while(read_character(ch))
    {
        if(ch == '\n' || (interactive && ch == '\r'))
        {
            if(interactive)
            {
                write(STDOUT_FILENO, "\n", 1);
            }
            return input + "\n";
        }
        if(!interactive)
        {
            input += ch;
            continue;
        }
        if(ch == 4) // CTRL-D logs out; the terminal is restored by the destructor.
        {
            return "";
        }
        if(ch == '\t')
        {
            autocomplete_input(input, cursor);
        }
        else if(ch == 127 || ch == 8)
        {
            if(cursor > 0)
            {
                input.erase(--cursor, 1);
            }
        }
        else if(ch == 27)
        {
            char next, key;
            if(!escape_character(next) || next != '[' || !escape_character(key))
            {
                continue;
            }
            if(key == 'A' && position > 0)
            {
                if(position == history.size())
                {
                    draft = input;
                }
                input = history[--position];
                cursor = input.size();
            }
            else if(key == 'B' && position < history.size())
            {
                position++;
                input = position == history.size() ? draft : history[position];
                cursor = input.size();
            }
            else if(key == 'C' && cursor < input.size())
            {
                cursor++;
            }
            else if(key == 'D' && cursor > 0)
            {
                cursor--;
            }
            else if(key == 'H')
            {
                cursor = 0;
            }
            else if(key == 'F')
            {
                cursor = input.size();
            }
            else if(key == '3' && escape_character(next) && next == '~' && cursor < input.size())
            {
                input.erase(cursor, 1);
            }
        }
        else if(static_cast<unsigned char>(ch) >= 32)
        {
            input.insert(cursor++, 1, ch);
        }
        redraw(input, cursor);
    }
    if(input_interrupted)
    {
        return "\n";
    }
    return input.empty() ? "" : input + "\n";
}
