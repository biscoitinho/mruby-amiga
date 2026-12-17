/*
** gem.c - mruby-amiga-startup has nothing to add to the VM; its work is
** done around main() (see startup/)
*/

#include <mruby.h>

void
mrb_mruby_amiga_startup_gem_init(mrb_state *mrb)
{
  (void)mrb;
}

void
mrb_mruby_amiga_startup_gem_final(mrb_state *mrb)
{
  (void)mrb;
}
