#define _GNU_SOURCE
#define _DEFAULT_SOURCE
#define _POSIX_C_SOURCE 200809L
#include <stdbool.h>
#include <stdint.h>

#include "core.h"
#include "types.h"
#include <assert.h>
#include <stdio.h>

static void test_simple_allocation(void)
{
    instr_t prog[] = {
        {OP_MOV, -1, -1, 0},          // v0 = const
        {OP_MOV, -1, -1, 1},          // v1 = const
        {OP_ADD, 0, 1, 2},            // v2 = v0 + v1
        {OP_SUB, 2, 0, 3},            // v3 = v2 - v0
        {OP_MUL, 3, 1, 4},            // v4 = v3 * v1
        {OP_DIV, 4, 2, 5}             // v5 = v4 / v2
    };
    const size_t cnt = sizeof(prog) / sizeof(prog[0]);
    int v2p[MAX_VREGS];
    bool ok = allocate_registers(prog, cnt, 4, 6, v2p);
    assert(ok);
    // Verify that no two interfering vregs share a physical register
    bool inter[MAX_VREGS][MAX_VREGS];
    assert(build_interference(prog, cnt, 6, inter));
    for (int i = 0; i < 6; ++i) {
        for (int j = 0; j < 6; ++j) {
            if (inter[i][j])
                assert(v2p[i] != v2p[j]);
        }
    }
    // Ensure gadget removal succeeds (should be no gadgets)
    assert(remove_gadgets(prog, cnt, 4, v2p));
}

static void test_gadget_detection_and_fix(void)
{
    // Construct a program that would create a gadget if both use same phys reg
    instr_t prog[] = {
        {OP_MOV, -1, -1, 0},          // v0 = const
        {OP_ADD, 0, 0, 1},            // v1 = v0 + v0
        {OP_SUB, 1, 0, 2}             // v2 = v1 - v0  <-- gadget candidate
    };
    const size_t cnt = sizeof(prog) / sizeof(prog[0]);
    int v2p[MAX_VREGS];
    bool ok = allocate_registers(prog, cnt, 2, 3, v2p);
    assert(ok);
    // Force a gadget by manually setting registers to same value
    v2p[0] = 0;
    v2p[1] = 0; // same as v0, creates gadget between instr 1 and 2
    v2p[2] = 1;
    // Now invoke gadget remover
    bool cleaned = remove_gadgets(prog, cnt, 2, v2p);
    assert(cleaned);
    // After cleaning, dest of second instruction must differ from src register
    assert(v2p[1] != v2p[0]); // v1's physical register must differ from v0's
}

static void test_allocation_failure(void)
{
    // More virtual registers than physical registers, with full interference
    instr_t prog[MAX_VREGS];
    for (int i = 0; i < 5; ++i) {
        prog[i] = (instr_t){OP_MOV, -1, -1, i};
    }
    // Add instructions that make all vregs live simultaneously
    prog[5] = (instr_t){OP_ADD, 0, 1, 5};
    prog[6] = (instr_t){OP_ADD, 2, 3, 6};
    prog[7] = (instr_t){OP_ADD, 4, 5, 7};
    const size_t cnt = 8;
    int v2p[MAX_VREGS];
    bool ok = allocate_registers(prog, cnt, 3, 8, v2p);
    assert(!ok); // should fail because 8 vregs need >3 phys regs
}

int main(void)
{
    test_simple_allocation();
    test_gadget_detection_and_fix();
    test_allocation_failure();
    printf("All JiuJITsu unit tests passed.\n");
    return 0;
}
