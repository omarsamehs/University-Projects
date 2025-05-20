#ifndef PROJECT_H
#define PROJECT_H

#include <pthread.h>
#include <stdbool.h>
#include "memory.h"

// Mutex Structure (Add this before the PCB struct)
typedef struct {
    volatile int locked;
} MyMutex;

// Process States
typedef enum { NEW, READY, RUNNING, BLOCKED, TERMINATED } ProcessState;

// Process Control Block
typedef struct {
    int pid;
    char filename[100];
    char blockedOn[50];
    pthread_t thread;
    ProcessState state;
    int priority;
    int programCounter;
    int lowerBound;
    int instructionUpperBound;
    bool finished;
    int currentQueueLevel;
    int quantumUsed;
} PCB;

// External variables
extern PCB processes[];
extern int processCount;
extern char* current_scheduler_type;

// External functions
void schedule(char *method);
void reset_system_for_new_schedule();
void addProcess(const char* path, int static_priority);
void initializeMemorySystem();
void printFullMemoryState();
// External variables
extern PCB processes[];
extern int processCount;
extern char* current_scheduler_type;

// Add these lines
extern MyMutex inputMutex;
extern MyMutex outputMutex;
extern MyMutex fileMutex;
extern int TIME_QUANTUM_RR;

// External functions
void schedule(char *method);
void reset_system_for_new_schedule();
void addProcess(const char* path, int static_priority);
void initializeMemorySystem();
void printFullMemoryState();

#endif  // PROJECT_H

