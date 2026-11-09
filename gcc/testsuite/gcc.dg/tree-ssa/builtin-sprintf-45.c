/* Second translation unit of builtin-sprintf-45-run.c.  It defines global
   user functions named like the itoa and utoa helpers, with the same
   prototypes as the helpers, and also folds sprintf calls, so it emits its
   own copy of the helpers.
   { dg-do compile }
   { dg-require-weak "" }
   { dg-options "-O2 -Wno-format -fno-printf-return-value" } */

typedef __SIZE_TYPE__ size_t;

/* Define a global user function NAME with the same prototype as the
   helpers.  It writes its own name instead of the number, so that calling
   it in place of a helper, or the other way around, changes the output.  */
#define USER_FN(NAME, TYPE)					\
  int NAME##_calls;						\
  size_t							\
  NAME (char *str, TYPE val)					\
  {								\
    (void) val;							\
    NAME##_calls++;						\
    __builtin_memcpy (str, #NAME, sizeof #NAME);		\
    return sizeof #NAME - 1;					\
  }

/* The helpers are named itoa and utoa followed by a separator and the
   suffix gcc_strlen.  Use those names without the suffix, and with the
   suffix but no separator or an underscore as the separator.  */
USER_FN (itoa, long)
USER_FN (utoa, unsigned long)
USER_FN (itoagcc_strlen, long)
USER_FN (utoagcc_strlen, unsigned long)
USER_FN (itoa_gcc_strlen, long)
USER_FN (utoa_gcc_strlen, unsigned long)

/* Folded into calls to this translation unit's copy of the helpers.  */

void
format_in_other_tu (char *buf, int i, unsigned u)
{
  __builtin_sprintf (buf, "%d/%u", i, u);
}

/* On LLP64 targets, size_t is wider than long, which the itoa and utoa
   helpers use, so the calls are not folded there.  The helpers' names are
   matched exactly, so that the user functions above don't match.  */
/* { dg-final { scan-assembler "(?:itoa\[.$\]|__itoa_)gcc_strlen" { target { ! llp64 } } } } */
/* { dg-final { scan-assembler "(?:utoa\[.$\]|__utoa_)gcc_strlen" { target { ! llp64 } } } } */
