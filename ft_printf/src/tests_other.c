/* ************************************************************************** */
/*                                                                            */
/*   tests_other.c - %p, mixed formats and argument sizes                     */
/*                                                                            */
/*   By: Kaan Koç                                                             */
/*                                                                            */
/* ************************************************************************** */

#include "harness.h"
#include <limits.h>

void	test_p(void)
{
	int		local;
	char	*heap;

	local = 0;
	heap = malloc(16);
	TEST("%p", (void *)NULL);
	TEST("%p", (void *)1);
	TEST("%p", (void *)15);
	TEST("%p", (void *)16);
	TEST("%p", (void *)0xdeadbeef);
	TEST("%p", (void *)&local);
	TEST("%p", (void *)heap);
	TEST("%p", (void *)LONG_MAX);
	TEST("%p", (void *)LONG_MIN);
	TEST("%p", (void *)ULONG_MAX);
	TEST("%p%p", (void *)1, (void *)2);
	TEST(" %p %p ", (void *)NULL, (void *)NULL);
	TEST("%p %p", (void *)0x7fffffff, (void *)0x100000000);
	free(heap);
}

void	test_mix(void)
{
	char	text[5001];

	memset(text, 'z', 5000);
	text[5000] = '\0';
	TEST("");
	TEST("hello");
	TEST("\n");
	TEST("plain text, no conversion at all.\n");
	TEST("abc\0def");
	TEST(text);
	TEST("%d at start", 5);
	TEST("at end %d", 5);
	TEST("%c %s %p %d %i %u %x %X %%", 'k', "str", (void *)0x42, -42, 42,
		42u, 255u, 255u);
	TEST("%c%s%p%d%i%u%x%X%%", 'k', "str", (void *)0x42, -42, 42,
		42u, 255u, 255u);
	TEST("%s has %d lives and %u%% battery\n", "Marvin", -1, 87u);
	TEST("%d %d %d %d %d %d %d %d %d %d", 1, 2, 3, 4, 5, 6, 7, 8, 9, 10);
	TEST("%s%c%x%d%s%p%u%i%X%c%s", "a", 'b', 0xcu, 4, "e", (void *)0xf,
		6u, -7, 0x8u, '9', (char *)NULL);
	TEST("%%%c%%%s%%%d%%", 'a', "b", 3);
}

/*
** Each conversion must read exactly the size of its argument type:
** int for %c %d %i, unsigned int for %u %x %X.
** The values below are 64 bits wide with a different upper half, like the
** garbage that can sit above an int in a register or stack slot. printf
** only reads the lower 32 bits, so a ft_printf that uses
** va_arg(args, long) or va_arg(args, unsigned long) prints something else.
*/
void	test_types(void)
{
	TEST("%c", 0x7700000041UL);
	TEST("%d", 0x0000000700000005UL);
	TEST("%d", 0xFFFFFFFF80000000UL);
	TEST("%i", 0xFFFFFFFF0000002AUL);
	TEST("%u", 0x00000001FFFFFFFFUL);
	TEST("%x", 0xFFFFFFFF0000002AUL);
	TEST("%X", 0x00000001000000ABUL);
	TEST("%x %x %x %x %x %x %x %x",
		0xAAAAAAAA00000001UL, 0xBBBBBBBB00000002UL, 0xCCCCCCCC00000003UL,
		0xDDDDDDDD00000004UL, 0xEEEEEEEE00000005UL, 0xFFFFFFFF00000006UL,
		0x1111111100000007UL, 0x2222222200000008UL);
	TEST("%d %u %x %X %c %i %d %u",
		0x10000000FFFFFFFFUL, 0x2000000000000001UL, 0x30000000000000ABUL,
		0x40000000000000CDUL, 0x5000000000000042UL, 0x60000000FFFFFFFEUL,
		0x7000000000000007UL, 0x8000000000000008UL);
}
