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
    if (strcmp(command, "exit") == 0)
    {
      break;
    }
    else if (strncmp(command, "echo ", 5) == 0)
    {
      printf("%s\n", command + 5);
    }
    else if (strcmp(command, "type") == 0)
    {
      if (strcmp(command, "exit") == 0 ||
          strcmp(command, "echo") == 0 ||
          strcmp(command, "type") == 0)
      {

        // It IS a builtin
        printf("%s is a shell builtin\n", command);
      }
      else
      {
        // It is NOT a builtin (not found)
        printf("%s: not found\n", command);
      }
    }

    else
    {
      printf("%s: command not found \n", command);
    }

    // Check if the command matches any of the builtins

    return 0;
  }
}