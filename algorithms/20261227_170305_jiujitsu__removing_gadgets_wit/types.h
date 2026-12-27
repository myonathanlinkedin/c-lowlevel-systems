#define _GNU_SOURCE
#define _DEFAULT_SOURCE
#define _POSIX_C_SOURCE 200809L

#pragma once
#include <stddef.h>
#include <stdbool.h>
#include <stdint.h>

typedef enum {
    OP_NOP = 0,
    OP_MOV,   // dst = src1
    OP_ADD,   // dst = src1 + src2
    OP_SUB,   // dst = src1 - src2
    OP_RET    // return dst
} OpCode;

typedef struct {
    OpCode opcode;
    int dst;   // virtual register id (>=0) or -1 for none
    int src1;  // virtual register id or -1
    int src2;  // virtual register id or -1
} Instr;
