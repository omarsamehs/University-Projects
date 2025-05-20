#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "memory.h"

char* memory[MEMORY_SIZE];
int memoryIndex = 0;
Variable variables[MAX_PROCESSES][MAX_VAR];
int varCounts[MAX_PROCESSES] = {0};

void initializeMemorySystem() {
    for (int i = 0; i < MEMORY_SIZE; i++) {
        if (memory[i] != NULL) {
            free(memory[i]);
            memory[i] = NULL;
        }
    }
    memoryIndex = 0;
    for (int i = 0; i < MAX_PROCESSES; i++) {
        varCounts[i] = 0;
        for (int j = 0; j < MAX_VAR; j++) {
            variables[i][j].name[0] = '\0';
            variables[i][j].value[0] = '\0';
        }
    }
}

ProcessMemoryBounds allocateProcessMemory(const char* filename, int pid) {
    ProcessMemoryBounds bounds = {-1, -1, -1};
    FILE* file = fopen(filename, "r");
    if (!file) {
        fprintf(stderr, "Error: Cannot open file: %s (for PID %d)\n", filename, pid);
        return bounds;
    }

    char line_buffer[1024];
    int instruction_lines = 0;
    while (fgets(line_buffer, sizeof(line_buffer), file)) { instruction_lines++; }
    rewind(file);

    int totalSlotsNeeded = instruction_lines + MAX_VARIABLES + 1;

    if (memoryIndex + totalSlotsNeeded > MEMORY_SIZE) {
        fprintf(stderr, "Error: Memory Overflow allocating %d slots for PID %d. Available %d. (current index %d / total size %d)\n",
               totalSlotsNeeded, pid, MEMORY_SIZE - memoryIndex, memoryIndex, MEMORY_SIZE);
        fclose(file);
        return bounds;
    }

    bounds.lowerBound = memoryIndex;

    for (int i = 0; i < instruction_lines; i++) {
        if (!fgets(line_buffer, sizeof(line_buffer), file)) {
             fprintf(stderr, "Error: Unexpected EOF reading line %d from %s for PID %d.\n", i + 1, filename, pid);
             fclose(file); memoryIndex = bounds.lowerBound; bounds.lowerBound = -1; return bounds;
        }
        line_buffer[strcspn(line_buffer, "\n")] = '\0';
        if (memoryIndex >= MEMORY_SIZE) { fprintf(stderr, "Critical Error: Memory overflow during instruction load for PID %d. Exiting.\n", pid); fclose(file); exit(EXIT_FAILURE); }
        memory[memoryIndex] = strdup(line_buffer);
        if (memory[memoryIndex] == NULL) { fprintf(stderr, "Critical Error: strdup failed for instruction line (PID %d). Exiting.\n", pid); fclose(file); exit(EXIT_FAILURE); }
        memoryIndex++;
    }
    fclose(file);
    bounds.instructionUpperBound = memoryIndex - 1;

    for (int i = 0; i < MAX_VARIABLES; i++) {
        if (memoryIndex >= MEMORY_SIZE) { fprintf(stderr, "Critical Error: Memory overflow storing variable placeholders for PID %d. Exiting.\n", pid); exit(EXIT_FAILURE); }
        memory[memoryIndex] = strdup("Placeholder_VarSlot");
        if (memory[memoryIndex] == NULL) { fprintf(stderr, "Critical Error: strdup failed for variable placeholder (PID %d). Exiting.\n", pid); exit(EXIT_FAILURE); }
        memoryIndex++;
    }

    if (memoryIndex >= MEMORY_SIZE) { fprintf(stderr, "Critical Error: Memory overflow storing segment end marker for PID %d. Exiting.\n", pid); exit(EXIT_FAILURE); }
    char marker_buffer[50]; sprintf(marker_buffer, "SegmentEnd_PID%d_Idx%d", pid, memoryIndex);
    memory[memoryIndex] = strdup(marker_buffer);
    if (memory[memoryIndex] == NULL) { fprintf(stderr, "Critical Error: strdup failed for segment end marker (PID %d). Exiting.\n", pid); exit(EXIT_FAILURE); }
    memoryIndex++;
    bounds.segmentUpperBound = memoryIndex - 1;

    return bounds;
}

char* getVariableValue(int pid_for_variable_access, const char* varName) {
    if (pid_for_variable_access < 0 || pid_for_variable_access >= MAX_PROCESSES) { return NULL; }
    if (varName == NULL) { return NULL; }
    for (int i = 0; i < varCounts[pid_for_variable_access]; i++) {
        if (variables[pid_for_variable_access][i].name[0] != '\0' &&
            strcmp(variables[pid_for_variable_access][i].name, varName) == 0) {
            return variables[pid_for_variable_access][i].value;
        }
    }
    return NULL;
}

void setVariable(int pid_for_variable_access, const char* varName, const char* value) {
    if (pid_for_variable_access < 0 || pid_for_variable_access >= MAX_PROCESSES) { return; }
    if (varName == NULL || value == NULL) { return; }
    if (strlen(varName) >= sizeof(variables[0][0].name)) {
        fprintf(stderr, "Error: Variable name '%s' too long (PID %d).\n", varName, pid_for_variable_access); return;
    }
    if (strlen(value) >= sizeof(variables[0][0].value)) {
        fprintf(stderr, "Error: Value for var '%s' too long (PID %d).\n", varName, pid_for_variable_access); return;
    }

    for (int i = 0; i < varCounts[pid_for_variable_access]; i++) {
        if (strcmp(variables[pid_for_variable_access][i].name, varName) == 0) {
            strcpy(variables[pid_for_variable_access][i].value, value);
            return;
        }
    }

    if (varCounts[pid_for_variable_access] < MAX_VAR) {
        strcpy(variables[pid_for_variable_access][varCounts[pid_for_variable_access]].name, varName);
        strcpy(variables[pid_for_variable_access][varCounts[pid_for_variable_access]].value, value);
        varCounts[pid_for_variable_access]++;
    } else {
        fprintf(stderr, "Error: Max variables (%d) reached for PID %d. Cannot add '%s'.\n", MAX_VAR, pid_for_variable_access, varName);
    }
}

void printInstructionMemory() {
    printf("\n--- Instruction Memory (Size: %d, Used: %d) ---\n", MEMORY_SIZE, memoryIndex);
    if (memoryIndex == 0) { printf("(Empty)\n"); }
    else {
        for (int i = 0; i < memoryIndex; i++) {
            if (memory[i] != NULL) { printf("MEM[%03d]: %s\n", i, memory[i]); }
            else { printf("MEM[%03d]: (NULL)\n", i); }
        }
    }
    printf("--- End Instruction Memory ---\n");
}

void printProcessVariables() {
    printf("\n--- Process Variables ---\n");
    bool anyVars = false;
    for (int pid = 0; pid < MAX_PROCESSES; pid++) {
        if (varCounts[pid] > 0) {
            printf("  PID %d Vars (%d):\n", pid, varCounts[pid]);
            for (int i = 0; i < varCounts[pid]; i++) {
                printf("    '%s' = \"%s\"\n", variables[pid][i].name, variables[pid][i].value);
            }
            anyVars = true;
        }
    }
    if (!anyVars) { printf("(None)\n"); }
    printf("--- End Process Variables ---\n");
}

void printFullMemoryState() {
    printf("\n=== Memory State Dump ===\n");
    printInstructionMemory();
    printProcessVariables();
    printf("=== End Memory Dump ===\n");
}