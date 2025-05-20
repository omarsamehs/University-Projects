#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include "execute.h"


#define INSTR_MEM_SIZE 1024    // 1024 * 16-bit instructions
#define DATA_MEM_SIZE 2048     // 2048 * 8-bit data
#define REG_COUNT 64           // 64 General Purpose Registers (R0-R63)

#define ADD  0
#define SUB  1
#define MUL  2
#define LDI  3
#define BEQZ 4
#define AND  5
#define OR   6
#define JR   7
#define SLC  8
#define SRC  9
#define LB   10
#define SB   11

uint16_t instruction_memory[INSTR_MEM_SIZE];  // 16-bit instruction memory
uint16_t PC;                                 // 16-bit Program Counter

// Remove duplicate struct definition and keep only the function
DecodedInstruction decode_instruction(uint16_t instruction) {
    DecodedInstruction d = {0};
    d.opcode = (instruction >> 12) & 0xF;
    d.Rd = (instruction >> 6) & 0x3F;
    d.Rs1 = instruction & 0x3F;
    // For I-type, treat Rs1 as immediate (signed if needed)
    if (d.opcode == LDI || d.opcode == BEQZ || d.opcode == SLC || d.opcode == SRC || d.opcode == LB || d.opcode == SB) {
        // Sign-extend 6-bit immediate if needed
        d.immediate = (d.Rs1 & 0x20) ? (d.Rs1 | 0xC0) : d.Rs1;
        d.type = 1; // I-type
    } else if (d.opcode == JR) {
        // For JR, both are registers
        d.immediate = 0;
        d.type = 0; // R-type
    } else {
        d.immediate = 0;
        d.type = 0; // R-type
    }
    return d;
}

void print_decoded(const DecodedInstruction* d) {
    printf("Decoded: OPCODE=%u, RD=%u, RS1=%d, IMM=%d, TYPE=%d\n",
        d->opcode, d->Rd, d->Rs1, d->immediate, d->type);
}

void initialize() {
    memset(instruction_memory, 0, sizeof(instruction_memory));
    
    PC = 0;
}

// Function to parse an instruction from a string
void parse_instruction(char* line, int pc) {
    char instr[10];
    uint16_t binary_instruction = 0;
    sscanf(line, "%s", instr);

    if (strcmp(instr, "ADD") == 0 || strcmp(instr, "SUB") == 0 || strcmp(instr, "MUL") == 0 || strcmp(instr, "AND") == 0 || strcmp(instr, "OR") == 0) {
        int rd, rs;
        sscanf(line, "%*s R%d R%d", &rd, &rs);
        int opcode = 0;
        if (strcmp(instr, "ADD") == 0) opcode = ADD;
        else if (strcmp(instr, "SUB") == 0) opcode = SUB;
        else if (strcmp(instr, "MUL") == 0) opcode = MUL;
        else if (strcmp(instr, "AND") == 0) opcode = AND;
        else if (strcmp(instr, "OR") == 0) opcode = OR;
        // OPCODE(4) | RD(6) | RS(6)
        binary_instruction = (opcode << 12) | ((rd & 0x3F) << 6) | (rs & 0x3F);
    } else if (strcmp(instr, "LDI") == 0) {
        int rd, imm;
        sscanf(line, "%*s R%d %d", &rd, &imm);
        // OPCODE(4) | RD(6) | IMM(6)
        binary_instruction = (LDI << 12) | ((rd & 0x3F) << 6) | (imm & 0x3F);
    } else if (strcmp(instr, "BEQZ") == 0) {
        int rs, imm;
        sscanf(line, "%*s R%d %d", &rs, &imm);
        // OPCODE(4) | RS(6) | IMM(6)
        binary_instruction = (BEQZ << 12) | ((rs & 0x3F) << 6) | (imm & 0x3F);
    } else if (strcmp(instr, "JR") == 0) {
        int rs1, rs2;
        sscanf(line, "%*s R%d R%d", &rs1, &rs2);
        // OPCODE(4) | RS1(6) | RS2(6)
        binary_instruction = (JR << 12) | ((rs1 & 0x3F) << 6) | (rs2 & 0x3F);
    } else if (strcmp(instr, "SLC") == 0 || strcmp(instr, "SRC") == 0) {
        int rd, imm;
        sscanf(line, "%*s R%d %d", &rd, &imm);
        int opcode = (strcmp(instr, "SLC") == 0) ? SLC : SRC;
        // OPCODE(4) | RD(6) | IMM(6)
        binary_instruction = (opcode << 12) | ((rd & 0x3F) << 6) | (imm & 0x3F);
    } else if (strcmp(instr, "LB") == 0) {
        int rd, addr;
        sscanf(line, "%*s R%d %d", &rd, &addr);
        // OPCODE(4) | RD(6) | ADDR(6)
        binary_instruction = (LB << 12) | ((rd & 0x3F) << 6) | (addr & 0x3F);
    } else if (strcmp(instr, "SB") == 0) {
        int rs, addr;
        sscanf(line, "%*s R%d %d", &rs, &addr);
        // OPCODE(4) | RS(6) | ADDR(6)
        binary_instruction = (SB << 12) | ((rs & 0x3F) << 6) | (addr & 0x3F);
    } else {
        printf("Unknown instruction: %s\n", instr);
        return;
    }
    instruction_memory[pc] = binary_instruction;
}

int read_program_from_file(const char* filename) {
    FILE* file = fopen(filename, "r");
    if (file == NULL) {
        printf("Error opening file: %s\n", filename);
        return 0;
    }
    
    char line[100];
    int pc = 0;
    
    while (fgets(line, sizeof(line), file) && pc < INSTR_MEM_SIZE) {
        if (line[0] == '\n' || line[0] == '#' || line[0] == '/') continue;
        
        parse_instruction(line, pc);
        pc++;
    }
    
    fclose(file);
    return pc; 
}

// Function to fetch the instruction
uint16_t fetch_instruction(CPUState* cpu) {
    if (cpu->PC >= INSTR_MEM_SIZE || instruction_memory[cpu->PC] == 0) {
        return 0;
    }

    uint16_t instruction = instruction_memory[cpu->PC];
    printf("IF Stage: PC=%d, Instruction=0x%04X\n", cpu->PC, instruction);

    cpu->PC++;
    return instruction;
}


void print_instruction_memory() {
    printf("\nInstruction Memory Contents:\n");
    for (int i = 0; i < INSTR_MEM_SIZE; i++) {
        if (instruction_memory[i] != 0) {
            printf("Address %d: 0x%04X\n", i, instruction_memory[i]);
        }
    }
}

// Add these functions before main()
void print_registers(CPUState* cpu) {
    printf("\nRegister Contents:\n");
    for (int i = 0; i < REG_COUNT; i++) {
        if (cpu->registers[i] != 0) {  // Only print non-zero registers
            printf("R%d = %d (0x%02X)\n", i, cpu->registers[i], (uint8_t)cpu->registers[i]);
        }
    }
}

void print_data_memory(CPUState* cpu) {
    printf("\nData Memory Contents:\n");
    for (int i = 0; i < DATA_MEM_SIZE; i++) {
        if (cpu->dataMemory[i] != 0) {  // Only print non-zero memory locations
            printf("Address %d: %d (0x%02X)\n", i, cpu->dataMemory[i], (uint8_t)cpu->dataMemory[i]);
        }
    }
}

void print_instruction_details(const DecodedInstruction* instr) {
    printf("Instruction Details:\n");
    printf("  Opcode: %d (", instr->opcode);
    switch(instr->opcode) {
        case ADD: printf("ADD"); break;
        case SUB: printf("SUB"); break;
        case MUL: printf("MUL"); break;
        case LDI: printf("LDI"); break;
        case BEQZ: printf("BEQZ"); break;
        case AND: printf("AND"); break;
        case OR: printf("OR"); break;
        case JR: printf("JR"); break;
        case SLC: printf("SLC"); break;
        case SRC: printf("SRC"); break;
        case LB: printf("LB"); break;
        case SB: printf("SB"); break;
        default: printf("Unknown"); break;
    }
    printf(")\n");
    printf("  Rd: R%d\n", instr->Rd);
    printf("  Rs1: R%d\n", instr->Rs1);
    printf("  Immediate: %d\n", instr->immediate);
    printf("  Type: %s\n", instr->type ? "I-type" : "R-type");
}

int main() {
    // Pipeline registers
    typedef struct {
        uint16_t instruction;
        uint16_t pc;
        int valid;
    } IFIDRegister;

    typedef struct {
        DecodedInstruction decoded;
        uint16_t pc;
        int valid;
    } IDEXRegister;

    initialize();
    CPUState cpu = {0};  // Zero-initialize registers, memory, SREG, and PC

    int num_instructions = read_program_from_file("Program.txt");
    if (num_instructions == 0) {
        printf("No instructions were read from the file.\n");
        return 1;
    }
    
    printf("Successfully read %d instructions.\n", num_instructions);
    print_instruction_memory();
    
    // Initialize pipeline registers
    IFIDRegister ifid = {0, 0, 0};
    IDEXRegister idex = {0, 0, 0};
    
    cpu.PC = 0;
    printf("\nPipelined execution:\n");
    
    int cycle = 1;
    int instructions_completed = 0;
    
    // Continue until all stages are empty and all instructions processed
    while (instructions_completed < num_instructions || ifid.valid || idex.valid) {
        printf("\n=== Clock Cycle %d ===\n", cycle);
        printf("Pipeline State:\n");
        printf("  Instructions Completed: %d/%d\n", instructions_completed, num_instructions);
        printf("  PC: %d\n", cpu.PC);
        
        // Execute stage (EX)
        if (idex.valid) {
            printf("\nEX Stage:\n");
            printf("  Executing instruction at PC=%d\n", idex.pc);
            print_instruction_details(&idex.decoded);
            
            // Store old values for comparison
            int8_t old_reg_values[REG_COUNT];
            uint8_t old_mem_values[DATA_MEM_SIZE];
            memcpy(old_reg_values, cpu.registers, sizeof(old_reg_values));
            memcpy(old_mem_values, cpu.dataMemory, sizeof(old_mem_values));
            
            int flush = 0;
            uint16_t newPC = 0;
            execute(&idex.decoded, &cpu, &flush, &newPC);
            
            // Check for register changes
            printf("\nRegister Updates:\n");
            int reg_changes = 0;
            for (int i = 0; i < REG_COUNT; i++) {
                if (old_reg_values[i] != cpu.registers[i]) {
                    printf("  R%d: %d -> %d\n", i, old_reg_values[i], cpu.registers[i]);
                    reg_changes++;
                }
            }
            if (reg_changes == 0) {
                printf("  No register updates in this cycle\n");
            }
            
            // Check for memory changes
            printf("\nMemory Updates:\n");
            int mem_changes = 0;
            for (int i = 0; i < DATA_MEM_SIZE; i++) {
                if (old_mem_values[i] != cpu.dataMemory[i]) {
                    printf("  Address %d: %d -> %d\n", i, old_mem_values[i], cpu.dataMemory[i]);
                    mem_changes++;
                }
            }
            if (mem_changes == 0) {
                printf("  No memory updates in this cycle\n");
            }
            
            if (flush) {
                cpu.PC = newPC;
                printf("\nBranch taken. PC updated to %d. Pipeline flushed.\n", newPC);
                ifid.valid = 0;
                idex.valid = 0;
            } else {
                idex.valid = 0;
                instructions_completed++;
            }
        }
        
        // Decode stage (ID)
        if (ifid.valid && !idex.valid) {
            printf("\nID Stage:\n");
            printf("  Decoding instruction 0x%04X from PC=%d\n", ifid.instruction, ifid.pc);
            idex.decoded = decode_instruction(ifid.instruction);
            idex.pc = ifid.pc;
            idex.valid = 1;
            print_instruction_details(&idex.decoded);
            ifid.valid = 0;
        }
        
        // Fetch stage (IF)
        if (!ifid.valid && cpu.PC < INSTR_MEM_SIZE) {
            uint16_t instruction = instruction_memory[cpu.PC];
            if (instruction != 0) {
                printf("\nIF Stage:\n");
                printf("  Fetching instruction 0x%04X from PC=%d\n", instruction, cpu.PC);
                ifid.instruction = instruction;
                ifid.pc = cpu.PC;
                ifid.valid = 1;
                cpu.PC++;
            } else {
                printf("\nIF Stage: No more instructions at PC=%d\n", cpu.PC);
                break;
            }
        }
        
        cycle++;
        
        // Safety check
        if (cycle > 1000) {
            printf("\nError: Too many cycles executed. Possible infinite loop detected.\n");
            break;
        }
    }
    
    // Print final state
    printf("\n=== Final State After %d Cycles ===\n", cycle - 1);
    print_registers(&cpu);
    print_data_memory(&cpu);
    print_instruction_memory();
    
    return 0;
}