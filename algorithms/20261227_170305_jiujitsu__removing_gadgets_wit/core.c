#define _GNU_SOURCE
#define _DEFAULT_SOURCE
#define _POSIX_C_SOURCE 200809L
#include <stdbool.h>
#include <stdint.h>

#include "core.h"
#include "types.h"
#include <stdlib.h>
#include <assert.h>

static inline void update_interval(int *intervals, int reg, size_t idx, bool is_start) {
    if (is_start) {
        if (intervals[reg] == -1) {
            intervals[reg] = (int)idx; // start stored in low bits
        }
    } else {
        // store end in high bits (31..)
        int start = intervals[reg] & 0x7fffffff;
        intervals[reg] = (start) | ((int)idx << 31);
    }
}

int *compute_live_intervals(const Instr *prog, size_t n, int *max_virt_out) {
    int max_virt = -1;
    for (size_t i = 0; i < n; ++i) {
        const Instr *ins = &prog[i];
        int regs[3] = { ins->dst, ins->src1, ins->src2 };
        for (int j = 0; j < 3; ++j) {
            if (regs[j] >= 0 && regs[j] > max_virt) max_virt = regs[j];
        }
    }
    *max_virt_out = max_virt;
    if (max_virt < 0) return NULL; // no registers

    int *intervals = (int *)calloc((size_t)max_virt + 1, sizeof(int));
    if (!intervals) return NULL;
    for (int i = 0; i <= max_virt; ++i) intervals[i] = -1;

    for (size_t i = 0; i < n; ++i) {
        const Instr *ins = &prog[i];
        // definition (dst) starts a live range
        if (ins->dst >= 0) update_interval(intervals, ins->dst, (int)i, true);
        // uses (src) also start if not yet started
        if (ins->src1 >= 0) update_interval(intervals, ins->src1, (int)i, true);
        if (ins->src2 >= 0) update_interval(intervals, ins->src2, (int)i, true);
        // end points are the last occurrence; we will set later
    }
    // Second pass to set ends (the last index where reg appears)
    for (size_t i = n; i-- > 0;) {
        const Instr *ins = &prog[i];
        if (ins->dst >= 0) update_interval(intervals, ins->dst, (int)i, false);
        if (ins->src1 >= 0) update_interval(intervals, ins->src1, (int)i, false);
        if (ins->src2 >= 0) update_interval(intervals, ins->src2, (int)i, false);
    }
    return intervals;
}

bool allocate_registers(Instr *prog, size_t n, int num_phys) {
    assert(num_phys > 0);
    int max_virt;
    int *intervals = compute_live_intervals(prog, n, &max_virt);
    if (!intervals) return true; // nothing to allocate

    // Build list of virtual regs sorted by start
    typedef struct { int reg; int start; int end; } VInfo;
    VInfo *vinfo = (VInfo *)malloc(((size_t)max_virt + 1) * sizeof(VInfo));
    if (!vinfo) { free(intervals); return false; }
    int vcount = 0;
    for (int r = 0; r <= max_virt; ++r) {
        if (intervals[r] != -1) {
            int start = intervals[r] & 0x7fffffff;
            int end   = intervals[r] >> 31;
            vinfo[vcount++] = (VInfo){ r, start, end };
        }
    }
    // Simple insertion sort by start
    for (int i = 1; i < vcount; ++i) {
        VInfo key = vinfo[i];
        int j = i - 1;
        while (j >= 0 && vinfo[j].start > key.start) {
            vinfo[j + 1] = vinfo[j];
            --j;
        }
        vinfo[j + 1] = key;
    }

    int *phys_of_virt = (int *)malloc(((size_t)max_virt + 1) * sizeof(int));
    if (!phys_of_virt) { free(vinfo); free(intervals); return false; }
    for (int i = 0; i <= max_virt; ++i) phys_of_virt[i] = -1;

    bool *phys_used = (bool *)calloc((size_t)num_phys, sizeof(bool));
    if (!phys_used) { free(phys_of_virt); free(vinfo); free(intervals); return false; }

    // Linear scan allocation
    for (int i = 0; i < vcount; ++i) {
        // free registers whose interval ended before current start
        for (int j = 0; j < vcount; ++j) {
            if (phys_of_virt[vinfo[j].reg] != -1 && vinfo[j].end < vinfo[i].start) {
                int p = phys_of_virt[vinfo[j].reg];
                phys_used[p] = false;
                phys_of_virt[vinfo[j].reg] = -1;
            }
        }
        // find free physical register
        int p;
        for (p = 0; p < num_phys; ++p) {
            if (!phys_used[p]) break;
        }
        if (p == num_phys) { // allocation failure
            free(phys_used);
            free(phys_of_virt);
            free(vinfo);
            free(intervals);
            return false;
        }
        phys_used[p] = true;
        phys_of_virt[vinfo[i].reg] = p;
    }

    // Rewrite program
    for (size_t i = 0; i < n; ++i) {
        Instr *ins = &prog[i];
        if (ins->dst >= 0) ins->dst = phys_of_virt[ins->dst];
        if (ins->src1 >= 0) ins->src1 = phys_of_virt[ins->src1];
        if (ins->src2 >= 0) ins->src2 = phys_of_virt[ins->src2];
    }

    free(phys_used);
    free(phys_of_virt);
    free(vinfo);
    free(intervals);
    return true;
}

void remove_gadgets(Instr *prog, size_t *n) {
    if (!prog || !n) return;
    size_t len = *n;
    for (size_t i = 0; i + 2 < len; ++i) {
        if (prog[i].opcode == OP_MOV &&
            prog[i+1].opcode == OP_ADD &&
            prog[i+2].opcode == OP_RET) {
            // Simple heuristic: ensure the MOV destination is used by ADD and RET
            int dst = prog[i].dst;
            if (dst >= 0 &&
                prog[i+1].dst == dst &&
                prog[i+2].dst == dst) {
                prog[i].opcode = OP_NOP;
                prog[i].dst = prog[i].src1 = prog[i].src2 = -1;
            }
        }
    }
}
