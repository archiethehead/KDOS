#ifndef PROGRAM_H
#define PROGRAM_H

#include "int.h"

typedef struct {

    uint8_t version_major;
    uint8_t version_minor;
    uint8_t version_patch;
    uint32_t mainAddress;

} programHeader;

#endif // ifdef PROGRAM_H
