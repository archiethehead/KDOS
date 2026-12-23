#include "disk.h"
#include "memory.h"
#include "console-io.h"
#include "bool.h"
#include "shell.h"
#include "program.h"

#define ROOT_DIRECTORY_SECTOR 33
#define MAX_NESTED_DIRECTORY 16

extern uint8_t version_major;
extern uint8_t version_minor;
extern uint8_t version_patch;

uint8_t huge *fileMemory = SOA(0x2000, 0x0000, uint8_t far*);
uint8_t sectorBuffer[512 * SECTOR_BUFFER_SIZE] = { 0 };
directory currentDirectory;
diskAddressPacket kernelSectorBufferInformation;
driveSymbol currentDrive;

driveSymbol driveSymbols[] = {

    {flpOne, "~I"},
    {flpTwo, "~II"},
    {hddOne, "#I"},
    {hddTwo, "#II"}

};

diskAddressPacket kernelSectorBufferInformation = {

    0x10,
    0x00,
    SECTOR_BUFFER_SIZE,
    0x00000000,
    0x00000000

};

uint8_t hardDriveCount;
uint8_t floppyDriveCount;
uint8_t directoryBufferIndex = 0;
uint32_t directoryBuffer[MAX_NESTED_DIRECTORY];

bool isDirectoryChanged = false;
char directoryPath[MAX_NESTED_DIRECTORY][8];

void readSector(uint32_t LBA) {

    uint16_t kernelSectorBufferInformationAddress = (uint16_t)&kernelSectorBufferInformation;
    kernelSectorBufferInformation.logicalBaseAddress = (uint64_t)LBA;
    
    __asm {

        mov ah, 0x42
        mov dl, 0x80
        mov si, kernelSectorBufferInformationAddress
        int 0x13

    }

}

void loadFile(uint32_t LBA) {

    readSector(LBA);
    uint8_t huge *fileMemoryMutable = fileMemory;
    fileChunk* chunk = (fileChunk*)&sectorBuffer;
    uint32_t nextSector = chunk->footer.nextSectorLBA;
    hugememcpy(fileMemoryMutable, sizeof(chunk->data), sizeof(chunk->data), chunk->data);
    fileMemoryMutable += sizeof(chunk->data);

    while (nextSector != 0) {

        readSector(nextSector);
        chunk = (fileChunk*)&sectorBuffer;
        nextSector = chunk->footer.nextSectorLBA;
        hugememcpy(fileMemoryMutable, sizeof(chunk->data), sizeof(chunk->data), chunk->data);
        fileMemoryMutable += sizeof(chunk->data);

    }

}

void loadDirectory(uint32_t LBA) {

    readSector(LBA);
    memcopy(&currentDirectory, sizeof(currentDirectory), sizeof(sectorBuffer), &sectorBuffer);
    directoryBuffer[directoryBufferIndex++] = currentDirectory.metadata.currentDir;
    isDirectoryChanged = true;

}

void loadProgram() {

    uint32_t (far* functionPointer)(void) = (uint32_t (far*)(void))fileMemory;
    uint32_t address = functionPointer();
    // programHeader far* data = (programHeader far*)address;

    // if (version_major < data->version_major || version_minor < data->version_minor) {

    //     printString("This program is for a newer version of KDOS, aborting.");
    //     return;

    // }

    int (far* mainFunction)(int, char*[]) = (int (far*)(int, char*[]))address;
    int a = mainFunction(argc, argv);
    return;

}

static void createFilePath() {

    char* directoryName;
    uint16_t directoryCount = 0;
    directoryMetadata metadataBuffer = currentDirectory.metadata;

    while (directoryCount < MAX_NESTED_DIRECTORY) {

        directoryName = currentDirectory.metadata.directoryName;
        strcpy(directoryPath[directoryCount], (sizeof(directoryPath)  / MAX_NESTED_DIRECTORY), directoryName);
        directoryCount++;

        if (!currentDirectory.metadata.parentDir)
            break;
        
        readSector(currentDirectory.metadata.parentDir);
        currentDirectory.metadata = ((directory*)sectorBuffer)->metadata;

    }

    currentDirectory.metadata = metadataBuffer;
    directoryBufferIndex = directoryCount;
    isDirectoryChanged = false;

}

void outputFilepath() {

    if (isDirectoryChanged)
        createFilePath();

    printString(currentDrive.symbol);
    printChar('.');

    for (int i = 0; i < directoryBufferIndex; i++) {

        printString(directoryPath[(directoryBufferIndex - i) - 1]);
        
        if (directoryBufferIndex - i != 1)
            printChar('.');

    }

}

void initRoot() {

    kernelSectorBufferInformation.bufferAddress = SOA(0x1000, (uint16_t)&sectorBuffer, uint32_t);
    currentDrive = driveSymbols[2];
    initDrives();
    loadDirectory(ROOT_DIRECTORY_SECTOR);

}

uint8_t getHardDriveCount() {

    uint8_t res = 0;
    
    __asm {

        mov dl, 0x80
        mov ah, 0x08
        xor di, di
        mov es, di
        int 0x13
        jc .doesnt_exist
        mov res, dl

        .doesnt_exist:

    }

    return res;

}

uint8_t getFloppyDriveCount() {

    uint8_t res = 0;

    __asm {

        int 0x11
        test ax, 1
        jz .doesnt_exist
        
        mov cl, 6
        shr ax, cl
        and ax, 0x03
        add ax, 1
        mov res, al

        .doesnt_exist:

    }

    return res;

}

void initDrives() {

    floppyDriveCount = getFloppyDriveCount();
    hardDriveCount = getHardDriveCount();

    for (int i = 0; i < floppyDriveCount; i++) {

        driveSymbols[i].numAndFlag |= ACTIVE_DRIVE;

    }

    for (int i = 0; i < hardDriveCount; i++) {

        driveSymbols[i + 2].numAndFlag |= ACTIVE_DRIVE;

    }

}

bool openFile(char* fileName, fileType type) {

    for (uint16_t i =  0; i < currentDirectory.metadata.fileCount; i++) {     

        if (strequal(currentDirectory.entries[i].fileName, fileName) && FILE_TYPE(currentDirectory.entries[i]) == type) {
                
                switch (type) {

                    case (file):
                        loadFile(currentDirectory.entries[i].diskSector);
                        break;
                    
                    case (folder):
                        loadDirectory(currentDirectory.entries[i].diskSector);
                        break;

                    case (program):
                        loadFile(currentDirectory.entries[i].diskSector);
                        loadProgram();
                        break;

                }
            
                return true;

        }

    }

    return false;

}

bool openParentDirectory() {

    bool isRoot = true;

    if (currentDirectory.metadata.parentDir == 0)
        return isRoot;
    
    loadDirectory(currentDirectory.metadata.parentDir);
    directoryBufferIndex--;
    return isRoot = false;

}

