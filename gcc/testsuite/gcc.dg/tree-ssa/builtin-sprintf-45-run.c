/* Verify that the copies of the itoa and utoa helpers emitted by different
   translation units are merged at link time, and that they don't clash
   with global user functions named like the helpers defined in another
   translation unit.
   { dg-do run }
   { dg-require-weak "" }
   { dg-options "-O2 -Wno-format -fno-printf-return-value" }
   { dg-additional-sources "builtin-sprintf-45.c" } */

typedef __SIZE_TYPE__ size_t;

/* Defined in builtin-sprintf-45.c.  */
#define USER_FN(NAME, TYPE)					\
  extern int NAME##_calls;					\
  extern size_t NAME (char *, TYPE);

USER_FN (itoa, long)
USER_FN (utoa, unsigned long)
USER_FN (itoagcc_strlen, long)
USER_FN (utoagcc_strlen, unsigned long)
USER_FN (itoa_gcc_strlen, long)
USER_FN (utoa_gcc_strlen, unsigned long)

extern void format_in_other_tu (char *, int, unsigned);

#define USER_FN_CALLS						\
  (itoa_calls + utoa_calls					\
   + itoagcc_strlen_calls + utoagcc_strlen_calls		\
   + itoa_gcc_strlen_calls + utoa_gcc_strlen_calls)

/* Calling NAME by name must reach the user function.  */
#define CHECK_USER_FN(NAME)					\
  do								\
    {								\
      char b[32];						\
      if (NAME (b, 1) != sizeof #NAME - 1			\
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

/* Folded into calls to this translation unit's copy of the helpers.  */

__attribute__ ((noipa)) void
format_in_this_tu (char *buf, int i, unsigned u)
{
  __builtin_sprintf (buf, "%u|%d", u, i);
}

int
main (void)
{
  char buf[64];

  format_in_this_tu (buf, get_int (-42), get_unsigned (9876));
  if (__builtin_strcmp (buf, "9876|-42") != 0)
    __builtin_abort ();

  format_in_other_tu (buf, get_int (-5), get_unsigned (17));
  if (__builtin_strcmp (buf, "-5/17") != 0)
    __builtin_abort ();

  /* The folded sprintf calls must not use the user functions.  */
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
