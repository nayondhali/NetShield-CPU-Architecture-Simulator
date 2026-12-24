#ifndef NETSHIELD_ARCH_H
#define NETSHIELD_ARCH_H

#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>

#define MEMORY_SIZE 256
#define CACHE_LINES 4
#define CACHE_BLOCK_SIZE 1
#define PROGRAM_CAPACITY 64

typedef enum {
    OP_NOP, OP_LDI, OP_LOAD, OP_STORE, OP_ADD, OP_SUB,
    OP_AND, OP_OR, OP_XOR, OP_NOT, OP_JMP, OP_JZ, OP_HALT
} Opcode;

typedef struct {
    Opcode opcode;
    uint8_t operand;
    const char *name;
} Instruction;

typedef struct {
    uint8_t acc;
    uint8_t r0, r1, r2, r3;
    uint8_t pc, mar, mdr, ir;
    bool zero, carry, negative;
    bool halted;
    uint64_t cycles;
} CPU;

typedef struct {
    uint8_t data;
    uint8_t tag;
    bool valid;
} CacheLine;

typedef struct {
    uint8_t memory[MEMORY_SIZE];
    CacheLine lines[CACHE_LINES];
    uint64_t hits, misses, reads, writes;
} MemorySystem;

typedef struct {
    uint8_t result;
    bool zero, carry, negative;
} ALUResult;

void cpu_reset(CPU *cpu);
void memory_reset(MemorySystem *mem);
ALUResult alu_execute(uint8_t a, uint8_t b, char op);
uint8_t memory_read(MemorySystem *mem, CPU *cpu, uint8_t address);
void memory_write(MemorySystem *mem, CPU *cpu, uint8_t address, uint8_t value);
bool cpu_step(CPU *cpu, MemorySystem *mem, const Instruction *program, size_t program_len);
void print_cpu(const CPU *cpu);
void print_memory_stats(const MemorySystem *mem);
void interactive_menu(void);

#endif
