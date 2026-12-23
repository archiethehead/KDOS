#ifndef KDOS_H
#define KDOS_H

#include "program.h"
#include "math.h"

#define main _entry_

int main(int args, char* argv[]);

programHeader program = {

    1,
    0,
    0,
    0x00000000

};

uint32_t init() {  

    program.mainAddress = SOA(0x2000, (uint16_t)&main, uint32_t);
    return SOA(0x2000, (uint16_t)&main, uint32_t);

}

#endif // ifdef KDOS_H
