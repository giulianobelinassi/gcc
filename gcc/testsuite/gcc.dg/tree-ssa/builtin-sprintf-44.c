/* Verify that the itoa and utoa helpers emitted when folding sprintf calls
   with %d and %u directives whose arguments are not known at compile time
   don't clash with static user functions named like the helpers that have
   the common non-standard signature char *itoa (int, char *, int).
   { dg-do run }
   { dg-require-weak "" }
   { dg-options "-O2 -Wno-format -fno-printf-return-value -fdump-tree-optimized" } */

/* Define a static user function NAME.  It writes its own name instead of
   the number, so that calling it in place of a helper changes the
   output.  */
#define USER_FN(NAME, TYPE)					\
  static int NAME##_calls;					\
  __attribute__ ((noipa)) static char *				\
  NAME (TYPE val, char *str, int base)				\
  {								\
    (void) val;							\
    (void) base;						\
    NAME##_calls++;						\
    __builtin_memcpy (str, #NAME, sizeof #NAME);		\
    return str;							\
  }

/* The helpers are named itoa and utoa followed by a separator and the
   suffix gcc_strlen.  Use those names without the suffix, and with the
   suffix but no separator or an underscore as the separator.  */
USER_FN (itoa, int)
USER_FN (utoa, unsigned)
USER_FN (itoagcc_strlen, int)
USER_FN (utoagcc_strlen, unsigned)
USER_FN (itoa_gcc_strlen, int)
USER_FN (utoa_gcc_strlen, unsigned)

/* Each user function writes into its own 32-byte slot of BUF2.  */
#define SLOT(N) (buf2 + 32 * (N))

/* The user function NAME, which wrote into slot N, must have been called
   exactly once.  */
#define CHECK_USER_FN(NAME, N)					\
  do								\
    {								\
      if (__builtin_strcmp (SLOT (N), #NAME) != 0		\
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

/* Folded into calls to the itoa and utoa helpers, in a function that also
   calls the user functions.  The formats stay within the default limit of
   --param sprintf-fold-max-pieces.  */

__attribute__ ((noipa)) void
format_values (char *buf, char *buf2, int i, unsigned u)
{
  __builtin_sprintf (buf, "%d,%u", i, u);
  itoa (i, SLOT (0), 10);
  utoa (u, SLOT (1), 10);
  itoagcc_strlen (i, SLOT (2), 10);
  __builtin_sprintf (buf + __builtin_strlen (buf), ";%u,%d", u, i);
  utoagcc_strlen (u, SLOT (3), 10);
  itoa_gcc_strlen (i, SLOT (4), 10);
  utoa_gcc_strlen (u, SLOT (5), 10);
}

int
main (void)
{
  char buf[64], buf2[32 * 6];

  format_values (buf, buf2, get_int (-7), get_unsigned (123));
  if (__builtin_strcmp (buf, "-7,123;123,-7") != 0)
    __builtin_abort ();

  CHECK_USER_FN (itoa, 0);
  CHECK_USER_FN (utoa, 1);
  CHECK_USER_FN (itoagcc_strlen, 2);
  CHECK_USER_FN (utoagcc_strlen, 3);
  CHECK_USER_FN (itoa_gcc_strlen, 4);
  CHECK_USER_FN (utoa_gcc_strlen, 5);

  return 0;
}

/* On LLP64 targets, size_t is wider than long, which the itoa and utoa
   helpers use, so the calls are not folded there.  The helpers' names are
   matched exactly, so that the user functions above don't match.  */
/* { dg-final { scan-tree-dump-not "sprintf \\(" "optimized" { target { ! llp64 } } } } */
/* { dg-final { scan-tree-dump "(?:itoa\[.$\]|__itoa_)gcc_strlen \\(" "optimized" { target { ! llp64 } } } } */
/* { dg-final { scan-tree-dump "(?:utoa\[.$\]|__utoa_)gcc_strlen \\(" "optimized" { target { ! llp64 } } } } */
