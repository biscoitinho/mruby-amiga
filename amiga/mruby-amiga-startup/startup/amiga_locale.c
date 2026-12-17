/*
** amiga_locale.c - a C locale that answers localeconv() on AmigaOS
**
** See Copyright Notice in mruby.h
**
** libnix's localeconv() leaves decimal_point unset, while the Prism parser
** reads *localeconv()->decimal_point to parse every Float literal.  Linked
** with -Wl,--wrap=localeconv, calls land here and get the C locale's "."
** whenever the library has nothing to say.
*/

#include <locale.h>
#include <limits.h>

struct lconv *__real_localeconv(void);

static struct lconv c_locale;

struct lconv *
__wrap_localeconv(void)
{
  struct lconv *lc = __real_localeconv();

  if (lc && lc->decimal_point && *lc->decimal_point) {
    return lc;
  }
  if (lc) {
    c_locale = *lc;
  }
  c_locale.decimal_point = ".";
  if (!c_locale.thousands_sep) c_locale.thousands_sep = "";
  if (!c_locale.grouping) c_locale.grouping = "";
  return &c_locale;
}
