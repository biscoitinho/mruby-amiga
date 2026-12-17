/*
** amiga_stack.c - run main() on a large enough stack on AmigaOS
**
** See Copyright Notice in mruby.h
**
** AmigaOS starts a CLI program on the stack the shell was given (4 KB by
** default), far too little for the mruby VM and compiler, and libnix has no
** stack cookie.  Linked with -Wl,--wrap=main, the startup code calls
** __wrap_main() below, which swaps to a stack of AMIGA_STACK_SIZE bytes with
** exec's StackSwap() when the current one is smaller, then calls the real
** main().  Everything that has to survive the swap lives in static storage,
** since the old stack frame is out of reach while the new stack is in use,
** and GCC must pop each call's arguments right away: deferred pops would
** take arguments pushed on one stack off the other.
*/

#include <exec/tasks.h>
#include <exec/memory.h>
#include <proto/exec.h>
#include <stdlib.h>

#ifndef AMIGA_STACK_SIZE
#define AMIGA_STACK_SIZE (256 * 1024)
#endif

int __real_main(int argc, char **argv);

static struct StackSwapStruct swap;
static APTR stack_mem;
static int saved_argc, result;
static char **saved_argv;

static void
free_stack(void)
{
  /* exit() inside main() leaves through libnix's startup code, which puts
     the original stack back first: only the memory is left to free */
  if (stack_mem) {
    FreeVec(stack_mem);
    stack_mem = NULL;
  }
}

/* kept out of __wrap_main() so that its argument is off the stack before
   the swap */
static __attribute__((noinline)) void
register_cleanup(void)
{
  atexit(free_stack);
}

int
__wrap_main(int argc, char **argv)
{
  struct Task *self = FindTask(NULL);
  ULONG have = (ULONG)self->tc_SPUpper - (ULONG)self->tc_SPLower;

  if (have >= AMIGA_STACK_SIZE) {
    return __real_main(argc, argv);
  }

  stack_mem = AllocVec(AMIGA_STACK_SIZE, MEMF_ANY);
  if (stack_mem == NULL) {
    /* not enough memory for a new stack: try with the one we have */
    return __real_main(argc, argv);
  }
  register_cleanup();

  saved_argc = argc;
  saved_argv = argv;
  swap.stk_Lower = stack_mem;
  swap.stk_Upper = (ULONG)stack_mem + AMIGA_STACK_SIZE;
  swap.stk_Pointer = (APTR)swap.stk_Upper;

  /* Swap, call main(), swap back, in one asm block: compiled C would keep
     track of the stack pointer across the swaps and get it wrong.  All the
     operands are statics, addressed absolutely, not through the stack. */
  __asm__ volatile (
    "move.l %[sysbase],a6\n\t"
    "lea %[swap],a0\n\t"
    "jsr -732(a6)\n\t"              /* StackSwap(): to the new stack */
    "move.l %[argv],-(sp)\n\t"
    "move.l %[argc],-(sp)\n\t"
    "jsr (%[fn])\n\t"
    "addq.l #8,sp\n\t"
    "move.l d0,%[result]\n\t"
    "move.l %[sysbase],a6\n\t"
    "lea %[swap],a0\n\t"
    "jsr -732(a6)"                   /* StackSwap(): back to the old one */
    : [result] "=m" (result), [swap] "+m" (swap)
    : [sysbase] "m" (SysBase), [argc] "m" (saved_argc), [argv] "m" (saved_argv),
      [fn] "a" (__real_main)
    : "d0", "d1", "a0", "a1", "a6", "cc", "memory");

  free_stack();
  return result;
}
