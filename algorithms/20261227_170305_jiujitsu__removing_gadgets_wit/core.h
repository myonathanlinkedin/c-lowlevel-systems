#define _GNU_SOURCE
#define _DEFAULT_SOURCE
#define _POSIX_C_SOURCE 200809L
#include <stdlib.h>
#include <stdbool.h>
#include <stdint.h>

#pragma once
#include "types.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief Compute live intervals for virtual registers in a program.
 *
 * @param prog   Pointer to array of instructions.
 * @param n      Number of instructions.
 * @param max_virt_out  Output: maximum virtual register id encountered (>=0, -1 if none).
 * @return Pointer to array of size (max_virt_out+1) of start indices,
 *         or NULL on allocation failure. Caller must free().
 *         The end indices are stored in the same array with sign bit set:
 *         start = intervals[i] & 0x7fffffff, end = intervals[i] >> 31.
 */
int *compute_live_intervals(const Instr *prog, size_t n, int *max_virt_out);

/**
 * @brief Allocate physical registers to virtual registers using a linear scan.
 *
 * @param prog          Program to rewrite (virtual regs will be replaced by phys regs).
 * @param n             Number of instructions.
 * @param num_phys      Number of available physical registers (>=1).
 * @return true on success, false if allocation impossible (e.g., not enough phys regs).
 */
bool allocate_registers(Instr *prog, size_t n, int num_phys);

/**
 * @brief Remove simple "gadget" patterns (MOV; ADD; RET) by NOP-ing the first instruction.
 *
 * @param prog   Program array (modified in place).
 * @param n      Pointer to number of instructions; may be unchanged.
 */
void remove_gadgets(Instr *prog, size_t *n);

#ifdef __cplusplus
}
#endif
