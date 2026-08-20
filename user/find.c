#include "kernel/types.h"
#include "kernel/stat.h"
#include "kernel/fs.h"
#include "kernel/fcntl.h"
#include "kernel/param.h"
#include "user/user.h"

static int
base_name_matches(char *path, char *name)
{
  char *base = path + strlen(path);

  while(base > path && base[-1] != '/')
    base--;
  return strcmp(base, name) == 0;
}

static void
run_command(char *path, char **command, int command_argc)
{
  char *args[MAXARG];
  int i;
  int pid;

  if(command_argc + 1 >= MAXARG){
    fprintf(2, "find: too many exec arguments\n");
    return;
  }

  for(i = 0; i < command_argc; i++)
    args[i] = command[i];
  args[command_argc] = path;
  args[command_argc + 1] = 0;

  pid = fork();
  if(pid < 0){
    fprintf(2, "find: fork failed\n");
    return;
  }
  if(pid == 0){
    exec(args[0], args);
    fprintf(2, "find: exec %s failed\n", args[0]);
    exit(1);
  }
  wait(0);
}

static void
find(char *path, char *name, char **command, int command_argc)
{
  char buf[MAXPATH];
  char entry[DIRSIZ + 1];
  char *p;
  int fd;
  struct dirent de;
  struct stat st;

  if((fd = open(path, O_RDONLY)) < 0){
    fprintf(2, "find: cannot open %s\n", path);
    return;
  }
  if(fstat(fd, &st) < 0){
    fprintf(2, "find: cannot stat %s\n", path);
    close(fd);
    return;
  }

  if(st.type != T_DIR){
    if(base_name_matches(path, name)){
      if(command)
        run_command(path, command, command_argc);
      else
        printf("%s\n", path);
    }
    close(fd);
    return;
  }

  if(strlen(path) + 1 + DIRSIZ + 1 > sizeof(buf)){
    fprintf(2, "find: path too long\n");
    close(fd);
    return;
  }

  strcpy(buf, path);
  p = buf + strlen(buf);
  if(p == buf || p[-1] != '/')
    *p++ = '/';

  while(read(fd, &de, sizeof(de)) == sizeof(de)){
    if(de.inum == 0)
      continue;

    memmove(entry, de.name, DIRSIZ);
    entry[DIRSIZ] = 0;
    if(strcmp(entry, ".") == 0 || strcmp(entry, "..") == 0)
      continue;

    strcpy(p, entry);
    find(buf, name, command, command_argc);
  }

  close(fd);
}

int
main(int argc, char *argv[])
{
  char **command = 0;
  int command_argc = 0;

  if(argc < 3){
    fprintf(2, "Usage: find path name [-exec command args...]\n");
    exit(1);
  }

  if(argc > 3){
    if(strcmp(argv[3], "-exec") != 0 || argc == 4){
      fprintf(2, "Usage: find path name [-exec command args...]\n");
      exit(1);
    }
    command = &argv[4];
    command_argc = argc - 4;
  }

  find(argv[1], argv[2], command, command_argc);
  exit(0);
}
