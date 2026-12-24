#include <stdio.h>
#include <string.h>
#include "netshield_arch.h"

void cpu_reset(CPU *cpu) {
    memset(cpu, 0, sizeof(*cpu));
}

void memory_reset(MemorySystem *mem) {
    memset(mem, 0, sizeof(*mem));
}

ALUResult alu_execute(uint8_t a, uint8_t b, char op) {
    ALUResult out = {0};
    unsigned int wide = 0;
    switch (op) {
        case '+': wide = (unsigned int)a + (unsigned int)b; out.result = (uint8_t)wide; out.carry = wide > 255U; break;
        case '-': out.result = (uint8_t)(a - b); out.carry = a >= b; break;
        case '&': out.result = (uint8_t)(a & b); break;
        case '|': out.result = (uint8_t)(a | b); break;
        case '^': out.result = (uint8_t)(a ^ b); break;
        case '~': out.result = (uint8_t)(~a); break;
        default: out.result = 0; break;
    }
    out.zero = out.result == 0;
    out.negative = (out.result & 0x80U) != 0;
    return out;
}

uint8_t memory_read(MemorySystem *mem, CPU *cpu, uint8_t address) {
    cpu->mar = address;
    mem->reads++;
    unsigned int index = address % CACHE_LINES;
    CacheLine *line = &mem->lines[index];
    if (line->valid && line->tag == address) {
        mem->hits++;
        cpu->mdr = line->data;
        return line->data;
    }
    mem->misses++;
    uint8_t value = mem->memory[address];
    line->data = value;
    line->tag = address;
    line->valid = true;
    cpu->mdr = value;
    return value;
}

void memory_write(MemorySystem *mem, CPU *cpu, uint8_t address, uint8_t value) {
    cpu->mar = address;
    cpu->mdr = value;
    mem->writes++;
    mem->memory[address] = value; /* write-through policy */
    unsigned int index = address % CACHE_LINES;
    CacheLine *line = &mem->lines[index];
    line->data = value;
    line->tag = address;
    line->valid = true;
}

static void set_flags(CPU *cpu, ALUResult r) {
    cpu->zero = r.zero;
    cpu->carry = r.carry;
    cpu->negative = r.negative;
}

bool cpu_step(CPU *cpu, MemorySystem *mem, const Instruction *program, size_t program_len) {
    if (cpu->halted || cpu->pc >= program_len) {
        cpu->halted = true;
        return false;
    }
    cpu->ir = (uint8_t)program[cpu->pc].opcode;
    cpu->pc++;
    const Instruction ins = program[cpu->pc - 1];
    cpu->cycles++;

    switch (ins.opcode) {
        case OP_NOP: break;
        case OP_LDI: {
            ALUResult r = alu_execute(ins.operand, 0, '+');
            cpu->acc = r.result; set_flags(cpu, r); break;
        }
        case OP_LOAD: {
            cpu->acc = memory_read(mem, cpu, ins.operand);
            ALUResult r = alu_execute(cpu->acc, 0, '+'); set_flags(cpu, r); break;
        }
        case OP_STORE: memory_write(mem, cpu, ins.operand, cpu->acc); break;
        case OP_ADD: {
            ALUResult r = alu_execute(cpu->acc, ins.operand, '+');
            cpu->acc = r.result; set_flags(cpu, r); break;
        }
        case OP_SUB: {
            ALUResult r = alu_execute(cpu->acc, ins.operand, '-');
            cpu->acc = r.result; set_flags(cpu, r); break;
        }
        case OP_AND: {
            ALUResult r = alu_execute(cpu->acc, ins.operand, '&');
            cpu->acc = r.result; set_flags(cpu, r); break;
        }
        case OP_OR: {
            ALUResult r = alu_execute(cpu->acc, ins.operand, '|');
            cpu->acc = r.result; set_flags(cpu, r); break;
        }
        case OP_XOR: {
            ALUResult r = alu_execute(cpu->acc, ins.operand, '^');
            cpu->acc = r.result; set_flags(cpu, r); break;
        }
        case OP_NOT: {
            ALUResult r = alu_execute(cpu->acc, 0, '~');
            cpu->acc = r.result; set_flags(cpu, r); break;
        }
        case OP_JMP: cpu->pc = ins.operand; break;
        case OP_JZ: if (cpu->zero) cpu->pc = ins.operand; break;
        case OP_HALT: cpu->halted = true; break;
        default: cpu->halted = true; return false;
    }
    return !cpu->halted;
}

void print_cpu(const CPU *cpu) {
    printf("\n--- CPU REGISTER SNAPSHOT ---\n");
    printf("ACC=%3u (0x%02X)  R0=%3u  R1=%3u  R2=%3u  R3=%3u\n",
           cpu->acc, cpu->acc, cpu->r0, cpu->r1, cpu->r2, cpu->r3);
    printf("PC =%3u           MAR=%3u  MDR=%3u  IR=%3u\n",
           cpu->pc, cpu->mar, cpu->mdr, cpu->ir);
    printf("FLAGS: Z=%d C=%d N=%d | Cycles=%llu | State=%s\n",
           cpu->zero, cpu->carry, cpu->negative,
           (unsigned long long)cpu->cycles, cpu->halted ? "HALTED" : "READY");
}

void print_memory_stats(const MemorySystem *mem) {
    printf("\n--- MEMORY / CACHE STATISTICS ---\n");
    printf("Reads=%llu Writes=%llu Hits=%llu Misses=%llu\n",
           (unsigned long long)mem->reads, (unsigned long long)mem->writes,
           (unsigned long long)mem->hits, (unsigned long long)mem->misses);
    if (mem->reads) {
        double rate = (double)mem->hits / (double)mem->reads * 100.0;
        printf("Read hit rate = %.2f%%\n", rate);
    } else {
        printf("Read hit rate = N/A (no reads)\n");
    }
}
