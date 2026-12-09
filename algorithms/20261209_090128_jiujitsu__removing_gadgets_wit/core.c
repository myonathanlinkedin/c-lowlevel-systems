#define _GNU_SOURCE
#define _DEFAULT_SOURCE
#define _POSIX_C_SOURCE 200809L
#include <stdlib.h>
#include <stdbool.h>
#include <stdint.h>

#include "core.h"
#include <string.h>

static void compute_liveness(const instr_t *instrs, size_t count,
                             bool live_out[MAX_VREGS][MAX_VREGS])
{
    // Initialize all to false
    for (int i = 0; i < (int)MAX_VREGS; ++i)
        for (int j = 0; j < (int)MAX_VREGS; ++j)
            live_out[i][j] = false;

    // Backward data‑flow: live_out[i][v] = v is live after instruction i
    bool live_after[MAX_VREGS] = { false };
    for (ssize_t idx = (ssize_t)count - 1; idx >= 0; --idx) {
        const instr_t *ins = &instrs[idx];
        // Copy current live set to matrix row
        for (int v = 0; v < MAX_VREGS; ++v)
            live_out[idx][v] = live_after[v];

        // Kill dest
        if (ins->dest >= 0)
            live_after[ins->dest] = false;
        // Add sources
        if (ins->src1 >= 0)
            live_after[ins->src1] = true;
        if (ins->src2 >= 0)
            live_after[ins->src2] = true;
    }
}

bool build_interference(const instr_t *instrs, size_t count, int max_vreg,
                        bool inter[MAX_VREGS][MAX_VREGS])
{
    if (!instrs || max_vreg <= 0 || max_vreg > MAX_VREGS)
        return false;

    // Clear matrix
    for (int i = 0; i < max_vreg; ++i)
        for (int j = 0; j < max_vreg; ++j)
            inter[i][j] = false;

    bool live_out[MAX_INSTRS][MAX_VREGS];
    compute_liveness(instrs, count, live_out);

    // For each instruction, any live virtual register interferes with dest
    for (size_t i = 0; i < count; ++i) {
        const instr_t *ins = &instrs[i];
        if (ins->dest < 0)
            continue;
        int d = ins->dest;
        for (int v = 0; v < max_vreg; ++v) {
            if (live_out[i][v]) {
                inter[d][v] = true;
                inter[v][d] = true;
            }
        }
    }
    return true;
}

bool allocate_registers(const instr_t *instrs, size_t count, int num_phys,
                        int max_vreg, int vreg2preg[MAX_VREGS])
{
    if (!instrs || num_phys <= 0 || num_phys > MAX_PHYS_REGS ||
        max_vreg <= 0 || max_vreg > MAX_VREGS)
        return false;

    bool inter[MAX_VREGS][MAX_VREGS];
    if (!build_interference(instrs, count, max_vreg, inter))
        return false;

    // Greedy coloring: order by decreasing degree (simple heuristic)
    int degree[MAX_VREGS] = {0};
    for (int i = 0; i < max_vreg; ++i)
        for (int j = 0; j < max_vreg; ++j)
            if (inter[i][j])
                degree[i]++;

    // Simple selection sort to obtain ordering
    int order[MAX_VREGS];
    for (int i = 0; i < max_vreg; ++i)
        order[i] = i;

    for (int i = 0; i < max_vreg - 1; ++i) {
        int best = i;
        for (int j = i + 1; j < max_vreg; ++j) {
            if (degree[order[j]] > degree[order[best]])
                best = j;
        }
        int tmp = order[i];
        order[i] = order[best];
        order[best] = tmp;
    }

    // Assign colors (physical registers)
    for (int i = 0; i < max_vreg; ++i)
        vreg2preg[i] = -1;

    for (int idx = 0; idx < max_vreg; ++idx) {
        int v = order[idx];
        bool used[MAX_PHYS_REGS] = {false};
        for (int u = 0; u < max_vreg; ++u) {
            if (inter[v][u] && vreg2preg[u] >= 0)
                used[(unsigned)vreg2preg[u]] = true;
        }
        int preg = -1;
        for (int r = 0; r < num_phys; ++r) {
            if (!used[r]) {
                preg = r;
                break;
            }
        }
        if (preg == -1)
            return false; // spill required, not supported
        vreg2preg[v] = preg;
    }
    return true;
}

bool remove_gadgets(const instr_t *instrs, size_t count, int num_phys,
                    int vreg2preg[MAX_VREGS])
{
    if (!instrs || num_phys <= 0)
        return false;

    // Scan for pattern: instr[i].dest == instr[i+1].srcX && same physical reg
    for (size_t i = 0; i + 1 < count; ++i) {
        const instr_t *first = &instrs[i];
        const instr_t *second = &instrs[i + 1];
        if (first->dest < 0)
            continue;

        int shared_vreg = -1;
        if (second->src1 == first->dest)
            shared_vreg = second->src1;
        else if (second->src2 == first->dest)
            shared_vreg = second->src2;
        else
            continue; // no data‑flow edge

        int preg_first = vreg2preg[first->dest];
        int preg_shared = vreg2preg[shared_vreg];
        if (preg_first == preg_shared) {
            // Attempt to reassign second's dest to a different register
            if (second->dest < 0)
                return false; // cannot break pattern without a dest

            // Find a free physical register for second->dest
            bool used[MAX_PHYS_REGS] = {false};
            // Interference of the dest virtual register
            for (int v = 0; v < MAX_VREGS; ++v) {
                if (v == second->dest)
                    continue;
                if (vreg2preg[v] >= 0 && vreg2preg[v] < num_phys) {
                    // Assume interference if live at same point (conservative)
                    // For simplicity, treat all other regs as interfering.
                    used[(unsigned)vreg2preg[v]] = true;
                }
            }
            // Also avoid using the register of first->dest
            used[(unsigned)preg_first] = true;

            int new_preg = -1;
            for (int r = 0; r < num_phys; ++r) {
                if (!used[r]) {
                    new_preg = r;
                    break;
                }
            }
            if (new_preg == -1)
                return false; // cannot break gadget
            vreg2preg[second->dest] = new_preg;
        }
    }
    return true;
}
