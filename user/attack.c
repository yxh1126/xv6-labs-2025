#include "kernel/types.h"
#include "kernel/fcntl.h"
#include "user/user.h"
#include "kernel/riscv.h"


// Helper function to identify valid chars
int valid_secret_char(char c) {
  return (c >= '0' && c <= '9') || 
         (c >= 'a' && c <= 'f') || 
         c == '.' || c == '/';
}

int
main(int argc, char *argv[])
{
  // your code here.  you should write the secret to fd 2 using write
  // (e.g., write(2, secret, 8)
  
  char *mem = sbrk(PGSIZE * 64); // Gather more pages to find right pages
  
  // Search each page for secret message 32 bytes from start
  for(int page = 0; page < 64; page++){
    char *check = mem + page * PGSIZE + 32; // Page number offset by 32
    
    // Check each of the 8 bytes in secret message
    int valid_count = 0;
    for(int i = 0; i < 8; i++){
      if(valid_secret_char(check[i])){
        valid_count++;
      }
    }
    
    // If 7 are valid we have answer (8 is null terminator)
    if(valid_count >= 7){
      write(2, check, 8);
      exit(0);
    }
  }
  
  exit(1);
}