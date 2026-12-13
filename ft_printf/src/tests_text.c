/* ************************************************************************** */
/*                                                                            */
/*   tests_text.c - %c, %s and %%                                             */
/*                                                                            */
/*   By: Kaan Koç                                                             */
/*                                                                            */
/* ************************************************************************** */

#include "harness.h"

void	test_c(void)
{
	TEST("%c", 'a');
	TEST("%c", '0');
	TEST("%c", ' ');
	TEST("%c", '~');
	TEST("%c", '\n');
	TEST("%c", '\t');
	TEST("%c", '%');
	TEST("%c", 0);
	TEST("%c", 127);
	TEST("%c", 128);
	TEST("%c", 255);
	TEST("%c", -1);
	TEST("%c", 'A' + 256);
	TEST("%c%c%c", 'a', 'b', 'c');
	TEST(" %c %c ", 'x', 'y');
	TEST("%c%c", 0, 0);
	TEST("before %c after", 'z');
}

void	test_s(void)
{
	char	big[5001];

	memset(big, 'k', 5000);
	big[5000] = '\0';
	TEST("%s", "hello");
	TEST("%s", "");
	TEST("%s", "a");
	TEST("%s", (char *)NULL);
	TEST("%s", "with spaces and\ttabs\nand newlines");
	TEST("%s", "%d %s %%");
	TEST("%s", "\xc3\xa7\xc4\xb1\xc4\x9f");
	TEST("%s%s", "ab", "cd");
	TEST(" %s %s ", "", "");
	TEST("%s %s %s", "one", (char *)NULL, "three");
	TEST("%s", big);
	TEST("[%s]", big);
}

void	test_percent(void)
{
	TEST("%%");
	TEST("%%%%");
	TEST("100%%");
	TEST("%% at start");
	TEST("at end %%");
	TEST("%%d");
	TEST("%%%d", 42);
	TEST("%d%%", 42);
	TEST(" %% %% %% ");
	TEST("%%c%%s%%p");
}
