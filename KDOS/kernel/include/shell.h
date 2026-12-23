#ifndef SHELL_H
#define SHELL_H

#define COMMAND_COUNT (sizeof(shellCommands) / sizeof(command))

void executeCommand(char* userInput);

void help();
void version(); 
void exit();
void reset();
void sysinfo();
void dir();
void cd();
void time();
void type();

typedef struct {

    char* name;
    void (*functionPointer)(void);
    char* description;

} command;

extern int argc;
extern char* argv[];
extern const command shellCommands[];

#endif // ifdef SHELL_H
