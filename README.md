# POSIX Shell — Assignment 2

Roll number: 2025201024

## Build and run

Requires Linux, a C++17 compiler, make, and the usual POSIX system headers.
No additional libraries are needed. Process information is read from `/proc`.

Run these commands from `2025201024_Assignment2/`:

```sh
make
./myshell
```

Run `make clean` to remove the executable and compilation artifacts.
The directory from which `myshell` starts is the shell's home (`~`).

## Features

- Dynamic `username@hostname:directory>` prompt with startup-directory abbreviation.
- `cd`, `pwd`, `echo`, `ls`, `pinfo`, `search`, `history`, and `exit` built-ins.
- `cd` supports no argument, `.`, `..`, `-`, `~`, and `~/path`.
- `ls` supports `-a`, `-l`, combined flags, multiple operands in any order,
  long-format metadata, symlinks, block totals, and special permissions.
- Foreground and background external commands, including several jobs on one
  input line. Background launches print their process-group leader PID.
- Semicolon command lists, arbitrary-length pipelines, and `<`, `>`, `>>`
  redirection, including redirection at intermediate pipeline stages.
- Output files are created with mode 0644, subject to the inherited umask.
- CTRL-C interrupts the foreground job; CTRL-Z stops its process group and
  returns to the prompt; CTRL-D exits the shell. Terminal ownership is restored
  after foreground commands. Stopped/background jobs receive SIGHUP on shell exit.
- TAB completes built-in/PATH command names and file/directory names. Multiple
  matches extend the common prefix; another TAB displays the candidates.
- Up/Down recall editable history; Backspace/Delete, Left/Right, and Home/End
  are supported by the input editor.
- History persists in `.myshell_history` in the startup directory. It retains
  20 commands, suppresses consecutive duplicates, and saves before execution.
  `history` displays the latest 10; `history N` displays up to the latest N
  entries (0–20). The file path remains fixed when the working directory changes.
- Invalid PIDs, missing files, invalid options, malformed redirection, and
  execution errors produce diagnostics without terminating the shell.

## Pipeline execution choice

Pipeline stages use `execvp`. Standard commands such as
`ls`, `echo`, and `pwd` use their external executables when piped. Custom
built-ins (`pinfo`, `search`, `history`) cannot be used as pipeline stages unless
separate executables with those names are available. `cd` inside a pipeline is
also unavailable on a typical Linux installation. This differs from the PDF's
requirement to implement built-ins inside pipelines; ordinary standalone
built-ins and their input/output redirection are implemented internally.

As permitted by the PDF, quotes are treated literally; shell quoting, variable
expansion, escape flags, and general shell scripting are not implemented.
The assignment does not request `fg`/`bg` commands; a stopped job can be
continued through an external `kill -CONT <pid>` command.

## Files

```text
2025201024_Assignment2/
├── include/      # All header files (.h)
├── src/          # All C++ implementation files (.cpp)
├── build/        # Generated object and dependency files (ignored by Git)
├── makefile
├── README.md
└── myshell       # Generated executable (ignored by Git)
```

All implementation filenames below are relative to `src/`; their matching
headers are in `include/`. Source files reference helper headers explicitly,
using paths such as `#include "../include/history.h"` relative to `src/`.
The makefile also supplies `-Iinclude` as a header search path.
The `build/` directory is created by `make` and removed by `make clean`.

| File | Responsibility |
|---|---|
| `main.cpp` | Startup, prompt loop, built-in dispatch, standard-descriptor restoration |
| `additional_func.cpp/.h` | Full-line input entry point and `strtok` tokenization |
| `command_list.cpp/.h` | Semicolon/background command lists and pipeline dispatch |
| `builtin_func.cpp/.h` | `cd`, `pwd`, and `echo` |
| `display.cpp/.h` | Username, hostname, and abbreviated current-directory prompt |
| `ls_func.cpp/.h` | Directory/file listings and long-format metadata |
| `pinfo.cpp/.h` | PID validation and Linux `/proc` process information |
| `search.cpp/.h` | Iterative recursive search without following directory symlinks |
| `system_commands.cpp/.h` | External command execution with `fork` and `execvp` |
| `pipeline.cpp/.h` | Concurrent pipe stages, descriptors, and process groups |
| `redirection.cpp/.h` | Shared redirection parsing, file opening, and descriptor cleanup |
| `signals.cpp/.h` | Signals, foreground terminal ownership, job waits and background reaping |
| `history.cpp/.h` | Persistent bounded history and the `history` command |
| `autocomplete.cpp/.h` | Command/file candidates and longest-common-prefix completion |
| `input_editor.cpp/.h` | `termios` input editing, arrow keys, TAB, EOF and terminal restoration |
| `makefile` | C++17 compilation, dependency generation, run and clean targets |

## Validation

A clean build passed with `-Wall -Wextra -Werror -pedantic-errors -std=c++17`.
Checks covered command lists, built-ins, redirection and error handling,
three-stage pipelines, symlink-safe search, long input, descriptor restoration,
PID validation, process names with spaces/parentheses, and persistent history.
Long `ls` output was compared with the system command for directories, hidden
entries, absolute paths, symlinks, special permissions, old timestamps, and devices.
Pseudo-terminal tests covered the prompt, TAB completion, editable history,
CTRL-C, CTRL-Z on a pipeline, multiple background jobs, nested shells, interactive
`cat`, CTRL-D, and terminal restoration.

## Known issues

- A background child can remain a zombie until the active foreground command
  finishes. A later pipeline stage that stops independently may not be handled
  until earlier stages finish, because foreground children are waited on in order.
- TAB completion within an existing word can duplicate the text after the cursor.
- Simultaneous shell sessions can overwrite each other's saved history.
- The shell currently exits with status zero even when the last command fails.

These limitations make this an educational Linux shell rather than a fully
POSIX-compliant shell. The validation above covers the tested workflows and
does not imply that all edge cases are supported.
