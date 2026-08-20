#include "kernel/types.h"
#include "kernel/stat.h"
#include "kernel/fcntl.h"
#include "user/user.h"

static char *separators = " -\r\t\n./,";

static void
print_number(int value)
{
  if(value % 5 == 0 || value % 6 == 0)
    printf("%d\n", value);
}

static int
sixfive(char *path)
{
  int fd;
  int value = 0;
  int collecting = 0;
  int at_boundary = 1;
  char c;

  if((fd = open(path, O_RDONLY)) < 0){
    fprintf(2, "sixfive: cannot open %s\n", path);
    return -1;
  }

  while(read(fd, &c, 1) == 1){
    if(strchr(separators, c)){
      if(collecting)
        print_number(value);
      value = 0;
      collecting = 0;
      at_boundary = 1;
    } else if(c >= '0' && c <= '9'){
      if(at_boundary){
        value = c - '0';
        collecting = 1;
        at_boundary = 0;
      } else if(collecting){
        value = value * 10 + c - '0';
      }
    } else {
      value = 0;
      collecting = 0;
      at_boundary = 0;
    }
  }

  if(collecting)
    print_number(value);

  close(fd);
  return 0;
}

int
main(int argc, char *argv[])
{
  int i;
  int status = 0;

  if(argc < 2){
    fprintf(2, "Usage: sixfive file...\n");
    exit(1);
  }

  for(i = 1; i < argc; i++){
    if(sixfive(argv[i]) < 0)
      status = 1;
  }

  exit(status);
}
