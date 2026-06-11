#include <stdio.h>
#include <stdlib.h>
#include <string.h>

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
    char *arg = strtok(NULL, " ");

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
        printf("%s: not found\n", arg);
      }
    }
    else
    {
      printf("%s: command not found\n", builtin);
    }

    // Check if the command matches any of the builtins

    return 0;
  }
}