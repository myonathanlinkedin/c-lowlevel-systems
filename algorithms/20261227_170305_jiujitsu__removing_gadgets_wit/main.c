#define _GNU_SOURCE
#define _DEFAULT_SOURCE
#define _POSIX_C_SOURCE 200809L
#include <stdlib.h>
#include <stdbool.h>
#include <stdint.h>

#include "core.h"
#include "types.h"
#include <stdio.h>
#include <assert.h>

static void test_live_interval() {
    Instr prog[] = {
        {OP_MOV, 0, 1, -1},
        {OP_ADD, 2, 0, 3},
        {OP_SUB, 4, 2, 5},
        {OP_RET, 4, -1, -1}
    };
    int max_virt;
    int *intervals = compute_live_intervals(prog, 4, &max_virt);
    assert(intervals != NULL);
    // Register 0 lives from 0 to 1
    assert((intervals[0] & 0x7fffffff) == 0);
    assert((intervals[0] >> 31) == 1);
    // Register 4 lives from 2 to 3
    assert((intervals[4] & 0x7fffffff) == 2);
    assert((intervals[4] >> 31) == 3);
    free(intervals);
}

static void test_allocation_success() {
    Instr prog[] = {
        {OP_MOV, 0, 1, -1},
        {OP_ADD, 2, 0, 3},
        {OP_SUB, 4, 2, 5},
        {OP_RET, 4, -1, -1}
    };
    bool ok = allocate_registers(prog, 4, 4);
    assert(ok);
    // After allocation, physical registers must be in range [0,3]
    for (size_t i = 0; i < 4; ++i) {
        assert(prog[i].dst >= 0 && prog[i].dst < 4);
        if (prog[i].src1 >= 0) assert(prog[i].src1 >= 0 && prog[i].src1 < 4);
        if (prog[i].src2 >= 0) assert(prog[i].src2 >= 0 && prog[i].src2 < 4);
    }
}

static void test_allocation_failure() {
    // Need more registers than available
    Instr prog[] = {
        {OP_MOV, 0, 1, -1},
        {OP_MOV, 2, 3, -1},
        {OP_MOV, 4, 5, -1},
        {OP_RET, 0, -1, -1}
    };
    bool ok = allocate_registers(prog, 4, 2); // only 2 phys regs
    assert(!ok);
}

static void test_gadget_removal() {
    Instr prog[] = {
        {OP_MOV, 0, 1, -1},
        {OP_ADD, 0, 0, 2},
        {OP_RET, 0, -1, -1},
        {OP_MOV, 3, 4, -1} // not part of gadget
    };
    size_t n = 4;
    remove_gadgets(prog, &n);
    assert(prog[0].opcode == OP_NOP);
    assert(prog[1].opcode == OP_ADD);
    assert(prog[2].opcode == OP_RET);
    assert(prog[3].opcode == OP_MOV);
}

static void test_no_gadget() {
    Instr prog[] = {
        {OP_MOV, 0, 1, -1},
        {OP_SUB, 0, 0, 2},
        {OP_RET, 0, -1, -1}
    };
    size_t n = 3;
    remove_gadgets(prog, &n);
    assert(prog[0].opcode == OP_MOV); // unchanged
}

int main(void) {
    test_live_interval();
    test_allocation_success();
    test_allocation_failure();
    test_gadget_removal();
    test_no_gadget();
    printf("All tests passed.\n");
    return 0;
}
