#include "kernel/types.h"
#include "kernel/stat.h"
#include "user/user.h"
#include "kernel/fs.h"
#include "kernel/fcntl.h"

void recursion(char* path, char* finding) {
  char buf[512], *p;
  int fd;
  struct stat st;  
  struct dirent de;

  //open the directory
  fd = open(path, 0); 
  if(fd < 0){
    printf("cannot open directory\n");
    return;
  }

  //find subdirectories
  while(read(fd, &de, sizeof(de)) == sizeof(de)){
    if(strlen(path) + 1 + DIRSIZ + 1 > sizeof buf){
      printf("find: path too long\n");
      continue;
    }else{
      // build new path
      strcpy(buf, path);
      p = buf+strlen(buf);
      *p++ = '/';
      if(de.inum == 0)
        continue;
      memmove(p, de.name, DIRSIZ);
      p[DIRSIZ] = 0;
      if(strcmp(de.name, ".") == 0 || strcmp(de.name, "..") == 0){ //skip if . or ..
        continue;
      }
      if(stat(buf, &st) < 0){
        printf("find: cannot stat %s\n", buf);
        continue;
      }
      //check if it is a file or directory
      switch(st.type){
        case T_DEVICE:
        case T_FILE: // found a file
          if(strcmp(de.name, finding) == 0){ //if name of file equals the name of the user input
            printf("%s \n", buf);
          }
          break;
        case T_DIR: //found directory
          recursion(buf, finding);
      }
    }
  }
  close(fd);
}

int
main(int argc, char *argv[])
{

  if(argc != 3){
    printf("Too few/many arguments \n");
  }else{
    recursion(argv[1], argv[2]);
  }
  exit(0);
      
}