/* Verify that the itoa and utoa helpers emitted when folding sprintf calls
   with %d and %u directives whose arguments are not known at compile time
   don't clash with user functions named like the helpers, even when those
   have the same prototype as the helpers.
   { dg-do run }
   { dg-require-weak "" }
   { dg-options "-O2 -Wno-format -fno-printf-return-value -fdump-tree-optimized" } */

typedef __SIZE_TYPE__ size_t;

/* Define a user function NAME with the same prototype as the helpers.  It
   writes its own name instead of the number, so that calling it in place
   of a helper, or the other way around, changes the output.  */
#define USER_FN(NAME, TYPE)					\
  static int NAME##_calls;					\
  __attribute__ ((noipa)) size_t				\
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

#define USER_FN_CALLS						\
  (itoa_calls + utoa_calls					\
   + itoagcc_strlen_calls + utoagcc_strlen_calls		\
   + itoa_gcc_strlen_calls + utoa_gcc_strlen_calls)

/* Calling NAME by name must reach the user function.  */
#define CHECK_USER_FN(NAME)					\
  do								\
    {								\
      char b[32];						\
      if (NAME (b, 5) != sizeof #NAME - 1			\
	  || __builtin_strcmp (b, #NAME) != 0			\
	  || NAME##_calls != 1)					\
	__builtin_abort ();					\
    }								\
  while (0)

__attribute__ ((noipa)) int
get_int (int x)
{
  return x;
}

__attribute__ ((noipa)) unsigned
get_unsigned (unsigned x)
{
  return x;
}

/* Folded into calls to the itoa and utoa helpers.  */

__attribute__ ((noipa)) void
format_values (char *buf, int i, unsigned u)
{
  __builtin_sprintf (buf, "i=%d u=%u", i, u);
}

int
main (void)
{
  char buf[64];

  format_values (buf, get_int (-1234), get_unsigned (40000));
  if (__builtin_strcmp (buf, "i=-1234 u=40000") != 0)
    __builtin_abort ();

  /* The folded sprintf call must not use the user functions.  */
  if (USER_FN_CALLS != 0)
    __builtin_abort ();

  CHECK_USER_FN (itoa);
  CHECK_USER_FN (utoa);
  CHECK_USER_FN (itoagcc_strlen);
  CHECK_USER_FN (utoagcc_strlen);
  CHECK_USER_FN (itoa_gcc_strlen);
  CHECK_USER_FN (utoa_gcc_strlen);

  return 0;
}

/* On LLP64 targets, size_t is wider than long, which the itoa and utoa
   helpers use, so the calls are not folded there.  The helpers' names are
   matched exactly, so that the user functions above don't match.  */
/* { dg-final { scan-tree-dump-not "sprintf \\(" "optimized" { target { ! llp64 } } } } */
/* { dg-final { scan-tree-dump "(?:itoa\[.$\]|__itoa_)gcc_strlen \\(" "optimized" { target { ! llp64 } } } } */
/* { dg-final { scan-tree-dump "(?:utoa\[.$\]|__utoa_)gcc_strlen \\(" "optimized" { target { ! llp64 } } } } */
