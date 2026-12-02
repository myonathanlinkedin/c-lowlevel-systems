#define _GNU_SOURCE
#define _DEFAULT_SOURCE
#define _POSIX_C_SOURCE 200809L
#include <stdbool.h>

#pragma once
#include "types.h"

void smr_init(void);
void smr_thread_register(void);
void smr_thread_unregister(void);
void lf_stack_init(lf_stack* s);
bool lf_stack_push(lf_stack* s, int value);
bool lf_stack_pop(lf_stack* s, int* out);
void smr_cleanup(void);
