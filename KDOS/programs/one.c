#include "kdos.h"

int main(int args, char* argv[]) {

    __asm {

        mov ah, 0x0E
        mov al, 'a'
        int 0x10
        
    }

    return 1;

}
 