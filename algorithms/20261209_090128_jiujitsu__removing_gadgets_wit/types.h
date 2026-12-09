#define _GNU_SOURCE
#define _DEFAULT_SOURCE
#define _POSIX_C_SOURCE 200809L

#pragma once
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define MAX_VREGS 32
#define MAX_INSTRS 128
#define MAX_PHYS_REGS 8

typedef enum {
    OP_NOP,
    OP_ADD,
    OP_SUB,
    OP_MUL,
    OP_DIV,
    OP_MOV
} opcode_t;

typedef struct {
    opcode_t op;
    int src1;   // virtual register index or -1 for none
    int src2;   // virtual register index or -1 for none
    int dest;   // virtual register index or -1 for none
} instr_t;
