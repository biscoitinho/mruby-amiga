/*
** console.c - raw keyboard input and window size for text UIs on AmigaOS
**
** The console handler (CON:, or a replacement such as ViNCEd or KingCON)
** normally hands a program whole lines, after the user pressed Return.
** dos.library SetMode(Input(), 1) switches it to raw mode: every key comes
** at once, and cursor and function keys arrive as control sequences from
** console.device, introduced by CSI (the single byte 0x9B, or ESC [):
**
**   cursor keys        CSI A / B / C / D
**   Shift+Up/Down      CSI T / S
**   Shift+Left/Right   CSI SPACE A / CSI SPACE @
**   F1..F10            CSI 0~ .. CSI 9~,  with Shift CSI 10~ .. CSI 19~
**   Help               CSI ?~
**   Shift+Tab          CSI Z
**
** Amiga::Console.getkey turns these into symbols.  Output needs nothing
** special: the console understands ANSI-style sequences for cursor
** movement, colours and clearing, so a program writes them with print, or
** with Amiga::Console.write, which sends a whole screen in one Write().
**
** Raw mode belongs to the Shell window, not to mruby: if a script ends
** while the window is raw, the Shell would get its keys one by one and no
** line editing, so the gem puts the window back when the mruby state
** closes, even after an exception.
*/

#include <stdio.h>
#include <string.h>

#include <exec/types.h>
#include <dos/dos.h>
#include <proto/dos.h>

#include <mruby.h>
#include <mruby/string.h>
#include <mruby/array.h>

#define CSI 0x9B
#define SEQ_WAIT 50000          /* microseconds for the rest of a sequence */
#define KEY_IGNORED ((const char *)-1)

static mrb_bool raw_now = FALSE;

static int
con_getc(long timeout_us)
{
  unsigned char c;
  BPTR in = Input();

  if (timeout_us >= 0 && !WaitForChar(in, timeout_us)) return -1;
  if (Read(in, &c, 1) != 1) return -1;
  return c;
}

/* The rest of a control sequence after CSI: parameter and intermediate
   bytes go to buf, the final byte is returned (-1 if it never came). */
static int
read_csi(char *buf, size_t size)
{
  size_t n = 0;
  int c;

  for (;;) {
    c = con_getc(SEQ_WAIT);
    if (c < 0) return -1;
    if (c >= 0x40 && c <= 0x7E) break;
    if (n + 1 < size) buf[n++] = (char)c;
  }
  buf[n] = '\0';
  return c;
}

/* Name of the key a control sequence stands for, NULL for a lone ESC,
   KEY_IGNORED for sequences with no key behind them (input event
   reports and the like). */
static const char *
decode_csi(char *fbuf)
{
  static const char *cursor[] = { "up", "down", "right", "left" };
  char params[16];
  int final = read_csi(params, sizeof(params));
  int n;

  if (final < 0) return NULL;
  if (params[0] == '\0') {
    switch (final) {
    case 'A': case 'B': case 'C': case 'D': return cursor[final - 'A'];
    case 'T': return "shift_up";
    case 'S': return "shift_down";
    case 'H': return "home";          /* sent by some console replacements */
    case 'F': return "end";
    case 'Z': return "shift_tab";
    }
    return KEY_IGNORED;
  }
  if (params[0] == ' ' && params[1] == '\0') {
    if (final == 'A') return "shift_left";
    if (final == '@') return "shift_right";
    return KEY_IGNORED;
  }
  if (final == '~') {
    if (params[0] == '?' && params[1] == '\0') return "help";
    if (sscanf(params, "%d", &n) == 1 && strspn(params, "0123456789") == strlen(params)) {
      if (n >= 0 && n <= 9) {
        sprintf(fbuf, "f%d", n + 1);
        return fbuf;
      }
      if (n >= 10 && n <= 19) {
        sprintf(fbuf, "shift_f%d", n - 9);
        return fbuf;
      }
    }
  }
  return KEY_IGNORED;
}

/* Amiga::Console.raw = true/false; the previous setting is kept so the
   window can be put back. */
static mrb_value
console_set_raw(mrb_state *mrb, mrb_value self)
{
  mrb_bool on;

  mrb_get_args(mrb, "b", &on);
  if (on == raw_now) return mrb_bool_value(on);
  fflush(stdout);
  if (!SetMode(Input(), on ? 1 : 0)) {
    mrb_raise(mrb, E_RUNTIME_ERROR, "the input is not a console window");
  }
  raw_now = on;
  return mrb_bool_value(on);
}

static mrb_value
console_raw_p(mrb_state *mrb, mrb_value self)
{
  return mrb_bool_value(raw_now);
}

static mrb_value
console_interactive_p(mrb_state *mrb, mrb_value self)
{
  return mrb_bool_value(IsInteractive(Input()) && IsInteractive(Output()));
}

/* Amiga::Console.getkey(timeout = nil)
   Waits for one key (at most timeout seconds when given) and returns it:
   a one-character String for ordinary keys, a Symbol for the others
   (:up :down :left :right :shift_up ... :home :end :enter :tab :shift_tab
   :backspace :delete :esc :help :f1..:f10 :shift_f1..:shift_f10), or nil
   when the time ran out.  The window must be raw (Console.raw = true). */
static mrb_value
console_getkey(mrb_state *mrb, mrb_value self)
{
  mrb_value timeout = mrb_nil_value();
  long timeout_us = -1;
  char fbuf[16];
  const char *name;
  char ch;
  int c;

  mrb_get_args(mrb, "|o", &timeout);
  if (!mrb_nil_p(timeout)) {
    mrb_float t = mrb_as_float(mrb, timeout);
    timeout_us = t <= 0 ? 0 : (long)(t * 1000000.0);
  }
  if (!raw_now) {
    mrb_raise(mrb, E_RUNTIME_ERROR, "Amiga::Console.getkey needs raw mode (Amiga::Console.raw = true)");
  }
  fflush(stdout);

  for (;;) {
    c = con_getc(timeout_us);
    if (c < 0) return mrb_nil_value();

    if (c == CSI) {
      name = decode_csi(fbuf);
    }
    else if (c == 27) {
      int next = con_getc(SEQ_WAIT);
      name = (next == '[') ? decode_csi(fbuf) : NULL;
    }
    else {
      switch (c) {
      case 8:   name = "backspace"; break;
      case 9:   name = "tab"; break;
      case 10:
      case 13:  name = "enter"; break;
      case 127: name = "delete"; break;     /* the Amiga Del key */
      default:
        ch = (char)c;
        return mrb_str_new(mrb, &ch, 1);
      }
    }
    if (name == KEY_IGNORED) continue;   /* read on */
    if (name == NULL) name = "esc";
    return mrb_symbol_value(mrb_intern_cstr(mrb, name));
  }
}

/* Amiga::Console.size -> [rows, cols]
   Asks the console: CSI 0 SPACE q is answered with
   CSI 1;1;<rows>;<cols> SPACE r.  [24, 80] if it does not answer. */
static mrb_value
console_size(mrb_state *mrb, mrb_value self)
{
  char buf[32];
  int rows = 24, cols = 80, r, k, c;
  mrb_bool was_raw = raw_now;
  mrb_value ret;

  if (IsInteractive(Input()) && IsInteractive(Output()) &&
      (was_raw || SetMode(Input(), 1))) {
    fflush(stdout);
    Write(Output(), "\x9b" "0 q", 4);
    c = con_getc(500000);
    while (c >= 0 && c != CSI) {        /* skip keys typed ahead */
      c = con_getc(SEQ_WAIT);
    }
    if (c == CSI && read_csi(buf, sizeof(buf)) == 'r' &&
        sscanf(buf, "1;1;%d;%d", &r, &k) == 2 && r > 0 && k > 0) {
      rows = r;
      cols = k;
    }
    if (!was_raw) SetMode(Input(), 0);
  }
  ret = mrb_ary_new_capa(mrb, 2);
  mrb_ary_push(mrb, ret, mrb_fixnum_value(rows));
  mrb_ary_push(mrb, ret, mrb_fixnum_value(cols));
  return ret;
}

/* Amiga::Console.write(str): straight to the window in one Write(), no
   buffering on the way; returns the number of bytes written. */
static mrb_value
console_write(mrb_state *mrb, mrb_value self)
{
  char *p;
  mrb_int len;
  LONG n;

  mrb_get_args(mrb, "s", &p, &len);
  fflush(stdout);
  n = Write(Output(), p, len);
  if (n < 0) mrb_raise(mrb, E_RUNTIME_ERROR, "can't write to the console");
  return mrb_fixnum_value(n);
}

void
mrb_mruby_amiga_console_gem_init(mrb_state *mrb)
{
  struct RClass *amiga_mod = mrb_define_module(mrb, "Amiga");
  struct RClass *con = mrb_define_module_under(mrb, amiga_mod, "Console");

  mrb_define_module_function(mrb, con, "raw=", console_set_raw, MRB_ARGS_REQ(1));
  mrb_define_module_function(mrb, con, "raw?", console_raw_p, MRB_ARGS_NONE());
  mrb_define_module_function(mrb, con, "interactive?", console_interactive_p, MRB_ARGS_NONE());
  mrb_define_module_function(mrb, con, "getkey", console_getkey, MRB_ARGS_OPT(1));
  mrb_define_module_function(mrb, con, "size", console_size, MRB_ARGS_NONE());
  mrb_define_module_function(mrb, con, "write", console_write, MRB_ARGS_REQ(1));
}

void
mrb_mruby_amiga_console_gem_final(mrb_state *mrb)
{
  (void)mrb;
  if (raw_now) {
    fflush(stdout);
    SetMode(Input(), 0);
    raw_now = FALSE;
  }
}
