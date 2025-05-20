#ifndef MEMORY_H
#define MEMORY_H

#define MEMORY_SIZE 60
#define MAX_PROCESSES 10
#define MAX_VAR 10
#define MAX_VARIABLES 3

typedef struct {
    char name[50];
    char value[100];
} Variable;

typedef struct {
    int lowerBound;
    int instructionUpperBound;
    int segmentUpperBound;
} ProcessMemoryBounds;

extern Variable variables[MAX_PROCESSES][MAX_VAR];
extern int varCounts[MAX_PROCESSES];

extern char* memory[MEMORY_SIZE];
extern int memoryIndex;

ProcessMemoryBounds allocateProcessMemory(const char* filename, int pid);
char* getVariableValue(int pid_for_variable_access, const char* varName);
void setVariable(int pid_for_variable_access, const char* varName, const char* value);

void initializeMemorySystem();
void printInstructionMemory();
void printProcessVariables();
void printFullMemoryState();

#endif // MEMORY_H