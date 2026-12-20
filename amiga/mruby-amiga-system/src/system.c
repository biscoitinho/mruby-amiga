/*
** system.c - running AmigaDOS commands and reading Shell variables
**
** AmigaOS 3 has no fork(), exec() or pipes between processes, so commands
** run through dos.library SystemTagList(), synchronously, with their input
** and output on files when Ruby wants to feed or capture them (see
** mrblib/system.rb).  ENV is backed by Shell variables: GetVar() finds a
** local variable first, then a global one in ENV:; ENV[]= sets a local
** variable, like the Shell's Set command.  Local variables belong to the
** Shell process mruby runs in, so every variable changed through ENV is put
** back the way it was when the mruby state is closed.
*/

#include <string.h>
#include <stdio.h>

#include <exec/types.h>
#include <exec/memory.h>
#include <dos/dos.h>
#include <dos/dostags.h>
#include <dos/var.h>
#include <proto/exec.h>
#include <proto/dos.h>

#include <mruby.h>
#include <mruby/string.h>
#include <mruby/array.h>
#include <mruby/variable.h>

/* Amiga.run_command(cmd, input_path, output_path) -> return code
   The paths may be nil for the caller's own input and output.  Returns -1
   when the command could not be started (SystemTagList() itself failed). */
static mrb_value
amiga_run_command(mrb_state *mrb, mrb_value self)
{
  const char *cmd, *in_path, *out_path;
  BPTR in, out;
  LONG rc;

  mrb_get_args(mrb, "zz!z!", &cmd, &in_path, &out_path);

  in = in_path ? Open((STRPTR)in_path, MODE_OLDFILE) : Input();
  if (!in) {
    mrb_raisef(mrb, E_RUNTIME_ERROR, "can't open %s for the command's input", in_path);
  }
  out = out_path ? Open((STRPTR)out_path, MODE_NEWFILE) : Output();
  if (!out) {
    if (in_path) Close(in);
    mrb_raisef(mrb, E_RUNTIME_ERROR, "can't open %s for the command's output", out_path);
  }

  /* Synchronous: the handles stay ours and are not closed by the call.
     SYS_UserShell uses the user's shell, so aliases and resident
     commands work as they do when typed. */
  rc = SystemTags((STRPTR)cmd,
                  SYS_Input, in,
                  SYS_Output, out,
                  SYS_UserShell, TRUE,
                  NP_StackSize, 32768,
                  TAG_DONE);

  if (in_path) Close(in);
  if (out_path) Close(out);
  return mrb_fixnum_value(rc);
}

/* Amiga.last_status = status: sets $? (Ruby code may not assign it) */
static mrb_value
amiga_set_last_status(mrb_state *mrb, mrb_value self)
{
  mrb_value st;

  mrb_get_args(mrb, "o", &st);
  mrb_gv_set(mrb, mrb_intern_lit(mrb, "$?"), st);
  return st;
}

/* ---- Shell variables ---- */

/* Variables changed through ENV, with the value each had before the first
   change (NULL: it did not exist), restored in gem_final. */
struct saved_var {
  struct saved_var *next;
  char *name;
  char *value;
};
static struct saved_var *saved_vars;

static char *
dup_str(const char *s)
{
  size_t n = strlen(s) + 1;
  char *p = AllocVec(n, MEMF_ANY);
  if (p) memcpy(p, s, n);
  return p;
}

/* local variable `name`, or NULL; the result is AllocVec()ed */
static char *
get_local(const char *name)
{
  struct LocalVar *lv = FindVar((STRPTR)name, LV_VAR);
  char *p;

  if (!lv || !lv->lv_Value) return NULL;
  p = AllocVec(lv->lv_Len + 1, MEMF_ANY);
  if (!p) return NULL;
  memcpy(p, lv->lv_Value, lv->lv_Len);
  p[lv->lv_Len] = '\0';
  return p;
}

static void
remember(const char *name)
{
  struct saved_var *s;

  for (s = saved_vars; s; s = s->next) {
    if (strcmp(s->name, name) == 0) return;
  }
  s = AllocVec(sizeof(*s), MEMF_ANY | MEMF_CLEAR);
  if (!s) return;
  s->name = dup_str(name);
  if (!s->name) { FreeVec(s); return; }
  s->value = get_local(name);
  s->next = saved_vars;
  saved_vars = s;
}

/* Amiga.getvar(name) -> String or nil (local first, then global) */
static mrb_value
amiga_getvar(mrb_state *mrb, mrb_value self)
{
  const char *name;
  LONG size = 256, len;
  char *buf;
  mrb_value str;

  mrb_get_args(mrb, "z", &name);
  for (;;) {
    buf = mrb_malloc(mrb, size);
    len = GetVar((STRPTR)name, (STRPTR)buf, size, GVF_BINARY_VAR);
    if (len < 0) {
      mrb_free(mrb, buf);
      return mrb_nil_value();
    }
    /* GetVar() truncates to the buffer; only a full buffer can be cut */
    if (len < size - 1 || size >= 1024 * 1024) break;
    mrb_free(mrb, buf);
    size *= 4;
  }
  /* global variables saved by SetEnv often end with a newline */
  str = mrb_str_new(mrb, buf, len);
  mrb_free(mrb, buf);
  return str;
}

/* Amiga.setvar(name, value) -> value; sets a local variable */
static mrb_value
amiga_setvar(mrb_state *mrb, mrb_value self)
{
  const char *name;
  mrb_value value;

  mrb_get_args(mrb, "zS", &name, &value);
  remember(name);
  if (!SetVar((STRPTR)name, (STRPTR)RSTRING_PTR(value), RSTRING_LEN(value),
              GVF_LOCAL_ONLY | GVF_BINARY_VAR)) {
    mrb_raisef(mrb, E_RUNTIME_ERROR, "can't set variable %s", name);
  }
  return value;
}

/* Amiga.deletevar(name) -> true if a local variable was deleted */
static mrb_value
amiga_deletevar(mrb_state *mrb, mrb_value self)
{
  const char *name;

  mrb_get_args(mrb, "z", &name);
  if (!FindVar((STRPTR)name, LV_VAR)) return mrb_false_value();
  remember(name);
  return mrb_bool_value(DeleteVar((STRPTR)name, GVF_LOCAL_ONLY));
}

/* Amiga.local_var_names -> names of the local Shell variables */
static mrb_value
amiga_local_var_names(mrb_state *mrb, mrb_value self)
{
  struct Process *pr = (struct Process *)FindTask(NULL);
  struct Node *n;
  mrb_value names = mrb_ary_new(mrb);

  for (n = (struct Node *)pr->pr_LocalVars.mlh_Head; n->ln_Succ; n = n->ln_Succ) {
    if (n->ln_Type == LV_VAR && n->ln_Name) {
      mrb_ary_push(mrb, names, mrb_str_new_cstr(mrb, n->ln_Name));
    }
  }
  return names;
}

void
mrb_mruby_amiga_system_gem_init(mrb_state *mrb)
{
  struct RClass *mod = mrb_define_module(mrb, "Amiga");

  mrb_define_module_function(mrb, mod, "run_command", amiga_run_command, MRB_ARGS_REQ(3));
  mrb_define_module_function(mrb, mod, "last_status=", amiga_set_last_status, MRB_ARGS_REQ(1));
  mrb_define_module_function(mrb, mod, "getvar", amiga_getvar, MRB_ARGS_REQ(1));
  mrb_define_module_function(mrb, mod, "setvar", amiga_setvar, MRB_ARGS_REQ(2));
  mrb_define_module_function(mrb, mod, "deletevar", amiga_deletevar, MRB_ARGS_REQ(1));
  mrb_define_module_function(mrb, mod, "local_var_names", amiga_local_var_names, MRB_ARGS_NONE());
}

void
mrb_mruby_amiga_system_gem_final(mrb_state *mrb)
{
  struct saved_var *s, *next;

  (void)mrb;
  for (s = saved_vars; s; s = next) {
    next = s->next;
    if (s->value) {
      SetVar((STRPTR)s->name, (STRPTR)s->value, strlen(s->value),
             GVF_LOCAL_ONLY | GVF_BINARY_VAR);
      FreeVec(s->value);
    }
    else {
      DeleteVar((STRPTR)s->name, GVF_LOCAL_ONLY);
    }
    FreeVec(s->name);
    FreeVec(s);
  }
  saved_vars = NULL;
}
