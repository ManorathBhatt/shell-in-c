#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

int main(int argc, char *argv[])
{
  // Flush after every printf
  setbuf(stdout, NULL);
  while (1)
  {
    /* code */

    printf("$ ");

    char command[1024];
    fgets(command, sizeof(command), stdin);

    command[strcspn(command, "\r\n")] = '\0';

    char *builtin = strtok(command, " ");
    char *arg = strtok(NULL, "");

    if (builtin == NULL)
    {
      continue;
    }

    if (strcmp(builtin, "exit") == 0)
    {
      break;
    }
    else if (strcmp(builtin, "echo") == 0)
    {
      printf("%s\n", arg ? arg : "");
    }
    else if (strcmp(builtin, "type") == 0)
    {
      if (arg &&
          (!strcmp(arg, "exit") ||
           !strcmp(arg, "echo") ||
           !strcmp(arg, "type")))
      {
        printf("%s is a shell builtin\n", arg);
      }
      else
      {
        char *path_env = getenv("PATH");

        if (path_env != NULL)
        {
          char path_copy[4096];
          strcpy(path_copy, path_env);

          char *dir = strtok(path_copy, ":");
          int found = 0;

          while (dir != NULL)
          {
            char fullpath[4096];

            snprintf(fullpath, sizeof(fullpath), "%s/%s", dir, arg);

            if (access(fullpath, X_OK) == 0)
            {
              printf("%s is %s\n", arg, fullpath);
              found = 1;
              break;
            }

            dir = strtok(NULL, ":");
          }

          if (!found)
          {
            printf("%s: not found\n", arg);
          }
        }

        else
        {
          printf("%s: not found\n", arg);
        }
      }
    }
    else
    {
      printf("%s: command not found\n", builtin);
    }

    // Check if the command matches any of the builtins
  }
  return 0;
}