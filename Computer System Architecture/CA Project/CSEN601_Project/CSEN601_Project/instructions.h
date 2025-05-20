#ifndef INSTRUCTIONS_H
#define INSTRUCTIONS_H


typedef enum {
    ADD, SUB, MUL, LDI, BEQZ,
    AND, OR, JR, SLC, SRC,
    LB, SB, HALT, INVALID
} Opcode;


typedef struct {
    Opcode opcode;
    int r1;
    int r2;
    int imm;  // Used for immediate values or addresses
} Instruction;


Instruction parseInstruction(const char* line);
const char* opcodeToString(Opcode opcode);

#endif
