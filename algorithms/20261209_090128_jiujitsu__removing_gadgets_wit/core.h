#define _GNU_SOURCE
#define _DEFAULT_SOURCE
#define _POSIX_C_SOURCE 200809L
#include <stdbool.h>
#include <stdint.h>

#pragma once
#include "types.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * Perform liveness analysis and build an interference matrix.
 * @param instrs   Array of instructions.
 * @param count    Number of instructions.
 * @param max_vreg Highest virtual register index + 1.
 * @param inter    Output interference matrix (max_vreg x max_vreg).
 * @return true on success.
 */
bool build_interference(const instr_t *instrs, size_t count, int max_vreg,
                        bool inter[MAX_VREGS][MAX_VREGS]);

/**
 * Allocate physical registers to virtual registers using greedy coloring.
 * @param instrs   Array of instructions.
 * @param count    Number of instructions.
 * @param num_phys Number of available physical registers.
 * @param max_vreg Highest virtual register index + 1.
 * @param vreg2preg Output mapping from virtual to physical register.
 * @return true if allocation succeeded.
 */
bool allocate_registers(const instr_t *instrs, size_t count, int num_phys,
                        int max_vreg, int vreg2preg[MAX_VREGS]);

/**
 * Scan for forbidden gadget patterns and attempt to resolve them.
 * A gadget is defined as two consecutive instructions where the dest
 * of the first instruction is used as src of the second instruction
 * and both map to the same physical register.
 * @param instrs   Array of instructions.
 * @param count    Number of instructions.
 * @param num_phys Number of physical registers.
 * @param vreg2preg Mapping from virtual to physical registers (in/out).
 * @return true if all gadgets were removed or none existed.
 */
bool remove_gadgets(const instr_t *instrs, size_t count, int num_phys,
                    int vreg2preg[MAX_VREGS]);

#ifdef __cplusplus
}
#endif
