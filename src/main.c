#include <sys/stat.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <fcntl.h>
#include <readline/readline.h>
#include <readline/history.h>
#include <dirent.h>

#define MAX_COMPLETIONS 100

typedef struct
{
  char command[256];
  char script[1024];
} Completion;

Completion completions[MAX_COMPLETIONS];
int completion_count = 0;

char *builtins[] =
    {
        "echo",
        "exit",
        "type",
        "pwd",
        "cd",
        "complete",
        NULL};

// ==================================================
// REFACTOR #1
// Function to check if a command is a shell builtin
// ==================================================
int is_builtin(char *cmd)
{
  return !strcmp(cmd, "exit") ||
         !strcmp(cmd, "echo") ||
         !strcmp(cmd, "type") ||
         !strcmp(cmd, "pwd") ||
         !strcmp(cmd, "cd") ||
         !strcmp(cmd, "complete");
}

// ==================================================
// REFACTOR #2
// Function to search for an executable in PATH
// Returns full path if found, otherwise NULL
// ==================================================
char *find_in_path(char *command)
{
  static char fullpath[4096];

  char *path_env = getenv("PATH");

  if (path_env == NULL)
    return NULL;

  char path_copy[4096];
  strcpy(path_copy, path_env);

  char *dir = strtok(path_copy, ":");

  while (dir != NULL)
  {
    snprintf(
        fullpath,
        sizeof(fullpath),
        "%s/%s",
        dir,
        command);

    // Check if file exists and is executable
    if (access(fullpath, X_OK) == 0)
    {
      return fullpath;
    }

    dir = strtok(NULL, ":");
  }

  return NULL;
}

// ==================================================
// REFACTOR #3
// Function to split command into arguments
//
// Example:
// Input:
//   "ls -l /tmp"
//
// Output:
//   args[0] = "ls"
//   args[1] = "-l"
//   args[2] = "/tmp"
//   args[3] = NULL
//
// Returns number of arguments
// ==================================================
int parse_command(char *command, char *args[])
{
  static char storage[100][1024];

  int count = 0;
  int pos = 0;

  enum
  {
    NORMAL,
    SINGLE_QUOTE,
    DOUBLE_QUOTE
  } state = NORMAL;

  for (int i = 0;; i++)
  {
    char c = command[i];

    if (state == NORMAL)
    {
      if (c == '\\')
      {
        // Take next character literally
        i++;

        if (command[i] != '\0')
        {
          storage[count][pos++] = command[i];
        }
      }
      else if (c == '\'')
      {
        state = SINGLE_QUOTE;
      }
      else if (c == '"')
      {
        state = DOUBLE_QUOTE;
      }
      else if (c == ' ' || c == '\0')
      {
        if (pos > 0)
        {
          storage[count][pos] = '\0';
          args[count] = storage[count];
          count++;
          pos = 0;
        }

        if (c == '\0')
          break;
      }
      else
      {
        storage[count][pos++] = c;
      }
    }

    else if (state == SINGLE_QUOTE)
    {
      if (c == '\'')
      {
        state = NORMAL;
      }
      else
      {
        // Inside single quotes, backslash is literal
        storage[count][pos++] = c;
      }
    }

    else if (state == DOUBLE_QUOTE)
    {
      if (c == '\\')
      {
        i++;

        if (command[i] != '\0')
        {
          storage[count][pos++] = command[i];
        }
      }
      else if (c == '"')
      {
        state = NORMAL;
      }
      else
      {
        storage[count][pos++] = c;
      }
    }
  }

  args[count] = NULL;
  return count;
}
// ==================================================
// REFACTOR #5
// Executes a non-builtin command and waits for
// the child process to complete.
// ==================================================
void run_external(char *args[], char *stdout_file, char *stderr_file, int append_stdout, int append_stderr)
{
  pid_t pid = fork();

  if (pid == 0)
  {
    if (stdout_file != NULL)
    {
      int flags = O_WRONLY | O_CREAT;

      if (append_stdout)
      {
        flags |= O_APPEND;
      }
      else
      {
        flags |= O_TRUNC;
      }

      int fd = open(stdout_file, flags, 0644);

      if (fd == -1)
      {
        perror("open");
        exit(1);
      }

      dup2(fd, STDOUT_FILENO);
      close(fd);
    }

    if (stderr_file != NULL)
    {
      int flags = O_WRONLY | O_CREAT;

      if (append_stderr)
      {
        flags |= O_APPEND;
      }
      else
      {
        flags |= O_TRUNC;
      }

      int fd = open(stderr_file, flags, 0644);

      if (fd == -1)
      {
        perror("open");
        exit(1);
      }

      dup2(fd, STDERR_FILENO);
      close(fd);
    }

    execvp(args[0], args);

    printf("%s: command not found\n", args[0]);
    exit(1);
  }

  wait(NULL);
}

char **get_all_matches(const char *prefix,
                       int command_completion,
                       int *match_count)
{
  static char *matches[100];

  *match_count = 0;

  // ============================
  // Command completion
  // ============================
  if (command_completion)
  {
    // -------- Builtins --------
    for (int i = 0; builtins[i] != NULL; i++)
    {
      if (strncmp(builtins[i],
                  prefix,
                  strlen(prefix)) == 0)
      {
        matches[*match_count] = strdup(builtins[i]);
        (*match_count)++;
      }
    }

    // -------- PATH executables --------
    char *path_env = getenv("PATH");

    if (path_env != NULL)
    {
      char path_copy[4096];
      strcpy(path_copy, path_env);

      char *dir = strtok(path_copy, ":");

      while (dir != NULL)
      {
        DIR *directory = opendir(dir);

        if (directory != NULL)
        {
          struct dirent *entry;
          char fullpath[4096];

          while ((entry = readdir(directory)) != NULL)
          {
            if (strncmp(entry->d_name,
                        prefix,
                        strlen(prefix)) != 0)
            {
              continue;
            }

            snprintf(fullpath,
                     sizeof(fullpath),
                     "%s/%s",
                     dir,
                     entry->d_name);

            if (access(fullpath, X_OK) == 0)
            {
              matches[*match_count] =
                  strdup(entry->d_name);

              (*match_count)++;
            }
          }

          closedir(directory);
        }

        dir = strtok(NULL, ":");
      }
    }
  }

  // ============================
  // Filename completion
  // ============================
  else
  {
    DIR *directory = opendir(".");

    if (directory != NULL)
    {
      struct dirent *entry;

      while ((entry = readdir(directory)) != NULL)
      {
        // ===== DEBUG 1 =====

        // Skip . and ..
        if (strcmp(entry->d_name, ".") == 0 ||
            strcmp(entry->d_name, "..") == 0)
        {
          continue;
        }

        if (strncmp(entry->d_name,
                    prefix,
                    strlen(prefix)) != 0)
        {
          continue;
        }

        // ===== DEBUG 2 =====

        char fullpath[4096];

        snprintf(fullpath,
                 sizeof(fullpath),
                 "./%s",
                 entry->d_name);

        struct stat st;

        if (stat(fullpath, &st) != 0)
        {
          continue;
        }

        if (S_ISDIR(st.st_mode))
        {
          char temp[4096];

          snprintf(temp,
                   sizeof(temp),
                   "%s/",
                   entry->d_name);

          matches[*match_count] = strdup(temp);
        }
        else
        {
          matches[*match_count] = strdup(entry->d_name);
        }

        // ===== DEBUG 3 =====

        (*match_count)++;
      }

      closedir(directory);
    }

    // ===== DEBUG 4 =====
  }
  matches[*match_count] = NULL;
  return matches;
}

char *builtin_generator(const char *text, int state)
{
  static char **matches;
  static int match_count;
  static int match_index;

  if (state == 0)
  {
    match_index = 0;
    matches = get_all_matches(text, 1, &match_count);
  }

  if (match_index < match_count)
  {
    return strdup(matches[match_index++]);
  }

  return NULL;
}

char *filename_generator(const char *text, int state)
{
  static char **matches;
  static int match_count;
  static int match_index;

  if (state == 0)
  {
    match_index = 0;
    matches = get_all_matches(text, 0, &match_count);
  }

  if (match_index < match_count)
  {
    char *result = matches[match_index++];

    // Directory -> don't append a space
    if (result[strlen(result) - 1] == '/')
    {
      rl_completion_append_character = '\0';
    }
    // File -> append a space
    else
    {
      rl_completion_append_character = ' ';
    }

    return strdup(result);
  }

  return NULL;
}

char **my_completion(const char *text, int start, int end)
{
  (void)end;

  if (start == 0)
  {
    rl_completion_append_character = ' ';
    return rl_completion_matches(text, builtin_generator);
  }

  return rl_completion_matches(text, filename_generator);
}

int main(int argc, char *argv[])
{
  // Disable output buffering
  setbuf(stdout, NULL);

  rl_attempted_completion_function = my_completion;

  while (1)
  {

    char *command = readline("$ ");
    if (command == NULL)
    {
      break;
    }

    if (*command)
    {
      add_history(command);
    }

    // ==========================================
    // REFACTOR #4
    // Parse command into args[]
    // ==========================================
    char *args[100];

    int arg_count = parse_command(command, args);

    char *stdout_file = NULL;
    char *stderr_file = NULL;

    int append_stdout = 0;
    int append_stderr = 0;

    for (int i = 0; args[i] != NULL; i++)
    {
      if (!strcmp(args[i], ">") ||
          !strcmp(args[i], "1>"))
      {
        stdout_file = args[i + 1];
        append_stdout = 0;
        // Remove > and filename from args
        args[i] = NULL;

        break;
      }

      if (!strcmp(args[i], ">>") ||
          !strcmp(args[i], "1>>"))
      {
        stdout_file = args[i + 1];
        append_stdout = 1;
        args[i] = NULL;
        break;
      }

      if (!strcmp(args[i], "2>"))
      {
        stderr_file = args[i + 1];
        args[i] = NULL;
        break;
      }

      if (!strcmp(args[i], "2>>"))
      {
        stderr_file = args[i + 1];
        append_stderr = 1;
        args[i] = NULL;
        break;
      }
    }

    if (arg_count == 0)
    {
      continue;
    }

    char *builtin = args[0];
    char *arg = args[1];

    // ==========================================
    // exit
    // ==========================================
    if (strcmp(builtin, "exit") == 0)
    {
      break;
    }

    // ==========================================
    // echo
    // ==========================================
    else if (strcmp(builtin, "echo") == 0)
    {
      FILE *out = stdout;

      if (stdout_file != NULL)
      {
        if (append_stdout)
        {
          out = fopen(stdout_file, "a");
        }
        else
        {
          out = fopen(stdout_file, "w");
        }
      }
      if (stderr_file != NULL)
      {
        if (append_stderr)
        {
          FILE *err = fopen(stderr_file, "a");
          if (err != NULL)
          {
            fclose(err);
          }
        }
        else
        {
          FILE *err = fopen(stderr_file, "w");
          if (err != NULL)
          {
            fclose(err);
          }
        }
      }

      for (int i = 1; args[i] != NULL; i++)
      {
        fprintf(out, "%s", args[i]);

        if (args[i + 1] != NULL)
        {
          fprintf(out, " ");
        }
      }

      fprintf(out, "\n");

      if (out != stdout)
      {
        fclose(out);
      }
    }

    // ==========================================
    // type
    // ==========================================
    else if (strcmp(builtin, "type") == 0)
    {
      if (arg == NULL)
      {
        continue;
      }

      // Check builtins first
      if (is_builtin(arg))
      {
        printf("%s is a shell builtin\n", arg);
      }
      else
      {
        // Search PATH
        char *result = find_in_path(arg);

        if (result != NULL)
        {
          printf("%s is %s\n", arg, result);
        }
        else
        {
          printf("%s: not found\n", arg);
        }
      }
    }
    // ==========================================
    // pwd
    // ==========================================
    else if (strcmp(builtin, "pwd") == 0)
    {
      char cwd[4096];

      if (getcwd(cwd, sizeof(cwd)) != NULL)
      {
        printf("%s\n", cwd);
      }
      else
      {
        perror("getcwd");
      }
    }
    // ==========================================
    // cd
    // ==========================================
    else if (strcmp(builtin, "cd") == 0)
    {
      if (arg == NULL)
      {
        continue;
      }
      else if (strcmp(arg, "~") == 0)
      {
        arg = getenv("HOME");
      }

      if (chdir(arg) != 0)
      {
        fprintf(stderr, "cd: %s: No such file or directory\n", arg);
      }
    }
    // ==========================================
    // complete
    // ==========================================
    else if (strcmp(builtin, "complete") == 0)
    {

      if (args[0] != NULL && strcmp(args[1], "-C") == 0 && args[2] != NULL && args[3] != NULL)
      {
        strcpy(completions[completion_count].script, args[2]);
        strcpy(completions[completion_count].command, args[3]);

        completion_count++;
      }

      if (args[1] != NULL && strcmp(args[1], "-p") == 0 && args[2] != NULL)
      {
        int found = 0;

        for (int i = 0; i < completion_count; i++)
        {
          if (strcmp(completions[i].command, args[2]) == 0)
          {
            printf("complete -C '%s' %s\n", completions[i].script, completions[i].command);
            found = 1;
            break;
          }
        }

        if (!found)
        {
          printf("complete: %s: no completion specification\n",
                 args[2]);
        }
      }
    }

    // ==========================================
    // Any other command
    // (External execution will go here later)
    // ==========================================
    else
    {
      run_external(args, stdout_file, stderr_file, append_stdout, append_stderr);
    }

    free(command);
  }

  return 0;
}
