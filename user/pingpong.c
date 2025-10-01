#include "kernel/types.h"
#include "kernel/stat.h"
#include "user/user.h"

int
main(int argc, char *argv[])
{
    int p1[2]; //holds ends of pipe --> 1 is read, 2 is write
    int p2[2];
    char m1 = 'b';

    pipe(p1);
    pipe(p2);


    int parent;
    parent = fork();

    if(parent == 0){ //child
        int child_pid = getpid();

        read(p1[0], &m1, 1); //read the byte from pipe 1

        printf("%d: received ping\n", child_pid);

        write(p2[1], &m1, 1); //write byte to pipe 2

    }else{ //parent
        int parent_pid = getpid();
        write(p1[1], &m1, 1); // write byte to pipe 1
 
        read(p2[0], &m1, 1); //read the byte from pipe 2

        printf("%d: received pong\n", parent_pid);
 
    }

    close(p1[0]);
    close(p1[1]);
    close(p2[1]);
    close(p2[1]);

  exit(0);
}