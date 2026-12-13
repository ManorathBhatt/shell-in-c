# shell-in-c

A shell REPL written in C: a hand-written tokenizer, six builtins, `$PATH` resolution,
`fork`/`execvp` process execution, and file redirection through `dup2`.

Built while working through the [CodeCrafters "Build Your Own Shell" challenge](https://app.codecrafters.io/courses/shell/overview)
— the task sequence and the test suite come from the challenge, the implementation is mine.
`src/main.c` is the whole program, about 750 lines.

## What works

| Area | Implementation |
|---|---|
| **REPL** | `readline` prompt with history; `Ctrl-D` exits |
| **Tokenizer** | Hand-written state machine (`NORMAL` / `SINGLE_QUOTE` / `DOUBLE_QUOTE`). Backslash is an escape outside quotes and inside double quotes, and literal inside single quotes — the distinction most naive splits get wrong |
| **Builtins** | `echo`, `exit`, `type`, `pwd`, `cd`, `complete` |
| **`$PATH` lookup** | Splits `$PATH` on `:` and takes the first hit that passes `access(path, X_OK)`, so non-executable files on the path are skipped rather than reported as commands |
| **External commands** | `fork()` → `execvp()` in the child, `wait()` in the parent; a failed `execvp` prints an error and `_exit`s the child instead of falling through into the REPL loop |
| **Redirection** | `>`, `1>`, `>>`, `1>>`, `2>`, `2>>` — real descriptor duplication with `dup2`, not output buffering in the process |
| **Tab completion** | `rl_attempted_completion_function` with two generators: builtins and `$PATH` executables at the start of a line, filenames after it. Directory matches suppress the trailing space so completion descends into them |

## Known limitations

Stated plainly, because they are real:

- **No pipes.** There is no `|` handling; a pipeline is parsed as an ordinary argument. This is
  not a POSIX-complete shell, and the README does not claim it is.
- **One redirection per command.** The redirect scan `break`s on the first operator it finds, so
  `cmd > out.txt 2> err.txt` applies the stdout redirect and drops the stderr one. Supporting both
  needs the scan to continue rather than stop.
- **`complete -C` registers but never fires.** `complete -C <script> <command>` stores the pair and
  `complete -p <command>` prints it back, but the completion path never invokes the registered
  script, so programmable completion is inert. Tab completion of builtins and filenames is real.
- **Fixed-size buffers with unchecked bounds.** `parse_command` writes into
  `static char storage[100][1024]` and a caller-provided `char *args[100]` with no length check, so
  a command with more than 100 arguments writes past the array. `complete -C` copies argv into
  fixed 1024-byte fields with `strcpy`. A production shell would bound-check and return an error
  instead.
- **`cd ~` only when `~` is the entire argument.** `cd ~/src` is passed to `chdir` literally and
  fails.
- **No `$VAR` expansion, globbing, job control, or history navigation beyond readline's own.**

## Build and run

```bash
sudo apt install libreadline-dev cmake      # Debian/Ubuntu
cmake -B build -S .
cmake --build ./build
./build/shell
```

Or without CMake:

```bash
gcc -std=c2x -o shell src/main.c -lreadline
```

`./your_program.sh` is the challenge harness script; it expects `$VCPKG_ROOT` to be set and is
only needed for submitting to CodeCrafters, not for running locally.

```
src/main.c        the shell — tokenizer, builtins, executor, completion
CMakeLists.txt    links readline, C23
your_program.sh   compile + run wrapper used by the challenge
.codecrafters/    challenge compile/run hooks
```

## Trying it

```
$ ./build/shell
$ echo "hello   world"
hello   world
$ type echo
echo is a shell builtin
$ type ls
ls is /usr/bin/ls
$ ls > files.txt
$ echo done 2> /dev/null
done
```
