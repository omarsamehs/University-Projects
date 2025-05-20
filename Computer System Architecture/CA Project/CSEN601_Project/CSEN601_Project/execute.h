// execute.h

#ifndef EXECUTE_H
#define EXECUTE_H

#include <stdint.h>

// Structs provided by decode team
typedef struct {
    int opcode;
    int Rd, Rs1, Rs2;
    int immediate;
    int type; // R-type, I-type, J-type
} DecodedInstruction;

typedef struct {
    int8_t registers[64];  // R0–R63
    uint8_t SREG;          // flags
    uint16_t PC;           // 16-bit program counter
    uint8_t dataMemory[2048]; // data memory
} CPUState;

void execute(DecodedInstruction* instr, CPUState* cpu, int* flushPipeline, uint16_t* newPC);

#endif
