#include "execute.h"
#include <stdio.h>
#include <stdint.h>
#include "instructions.h"

void update_flags(int8_t result, int8_t op1, int8_t op2, CPUState* cpu) {
    // Zero flag
    if (result == 0) cpu->SREG |= (1 << 1); else cpu->SREG &= ~(1 << 1);

    // Negative flag
    if (result < 0) cpu->SREG |= (1 << 2); else cpu->SREG &= ~(1 << 2);

    // Overflow flag
    int carry6 = ((op1 & 0x40) >> 6) + ((op2 & 0x40) >> 6);
    int carry7 = ((op1 & 0x80) >> 7) + ((op2 & 0x80) >> 7);
    int V = (carry6 ^ carry7);
    if (V) cpu->SREG |= (1 << 3); else cpu->SREG &= ~(1 << 3);

    // Sign flag: S = N ^ V
    int N = (cpu->SREG >> 2) & 1;
    if (N ^ V) cpu->SREG |= (1 << 4); else cpu->SREG &= ~(1 << 4);
}

void update_carry(int op1, int op2, char op) {
    // Not used in Package 4 since only ADD sets Carry
    // You may implement this separately for clarity
}

void execute(DecodedInstruction* instr, CPUState* cpu, int* flushPipeline, uint16_t* newPC) {
    *flushPipeline = 0;

    int8_t r1 = cpu->registers[instr->Rd];
    int8_t r2 = cpu->registers[instr->Rs1];
    int8_t imm = instr->immediate;
    int8_t res;

    switch (instr->opcode) {
        case ADD:
            res = r1 + r2;
            cpu->registers[instr->Rd] = res;
            update_flags(res, r1, r2, cpu);
            // Carry flag (bit 8 of unsigned sum)
            if (((uint16_t)(uint8_t)r1 + (uint16_t)(uint8_t)r2) & 0x100)
                cpu->SREG |= (1 << 0);
            else
                cpu->SREG &= ~(1 << 0);
            break;

        case SUB:
            res = r1 - r2;
            cpu->registers[instr->Rd] = res;
            update_flags(res, r1, -r2, cpu);
            break;

        case MUL:
            res = r1 * r2;
            cpu->registers[instr->Rd] = res;
            update_flags(res, r1, r2, cpu);
            break;

        case LDI:
            cpu->registers[instr->Rd] = imm;
            break;

        case BEQZ:
            if (cpu->registers[instr->Rd] == 0) {
                *flushPipeline = 1;
                *newPC = cpu->PC + imm; // PC already incremented in fetch
            }
            break;

        case AND:
            res = r1 & r2;
            cpu->registers[instr->Rd] = res;
            update_flags(res, r1, r2, cpu);
            break;

        case OR:
            res = r1 | r2;
            cpu->registers[instr->Rd] = res;
            update_flags(res, r1, r2, cpu);
            break;

        case JR:
            *flushPipeline = 1;
            *newPC = ((uint16_t)cpu->registers[instr->Rd] << 8) | (uint8_t)cpu->registers[instr->Rs1];
            break;

        case SLC: {
            uint8_t value = cpu->registers[instr->Rd];
            uint8_t result = (value << imm) | (value >> (8 - imm));
            cpu->registers[instr->Rd] = result;
            update_flags(result, value, 0, cpu);
            break;
        }

        case SRC: {
            uint8_t value = cpu->registers[instr->Rd];
            uint8_t result = (value >> imm) | (value << (8 - imm));
            cpu->registers[instr->Rd] = result;
            update_flags(result, value, 0, cpu);
            break;
        }

        case LB: {
            uint8_t addr = imm;
            cpu->registers[instr->Rd] = cpu->dataMemory[addr];
            break;
        }

        case SB: {
            uint8_t addr = imm;
            cpu->dataMemory[addr] = cpu->registers[instr->Rd];
            break;
        }

        default:
            printf("Unknown opcode: %d\n", instr->opcode);
            break;
    }
}
