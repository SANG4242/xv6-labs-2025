#include "kernel/types.h"
#include "kernel/fcntl.h"
#include "user/user.h"
#include "kernel/riscv.h"

#define DATASIZE (8 * PGSIZE)

int
main(int argc, char *argv[])
{
  char *data = sbrk(DATASIZE);
  char marker[] = "This may help.";
  int marker_len = strlen(marker);

  if(data == SBRK_ERROR)
    exit(1);

  for(int i = 0; i + 16 < DATASIZE; i++){
    if(memcmp(data + i, marker, marker_len) == 0){
      printf("%s\n", data + i + 16);
      exit(0);
    }
  }

  exit(1);
}
