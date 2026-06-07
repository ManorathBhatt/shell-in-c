#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int main(int argc, char *argv[]) {
  // Flush after every printf
  setbuf(stdout, NULL);
while (1)
{
  /* code */


  printf("$ ");

  char command[1024];
  fgets(command, sizeof(command), stdin);

  command[strcspn(command, "\r\n")] = '\0';
  if (strcmp(command,"exit")==0)
  {
      break;
  }

  if (strncmp(command, "echo ", 5) == 0) {
    printf("%s\n", command + 5);
    printf("$ ");
    break;
  }

  
  printf("%s: command not found \n", command);

  
}
  return 0;
}
