/* ************************************************************************** */
/*                                                                            */
/*   tests_numbers.c - %d, %i, %u, %x and %X                                  */
/*                                                                            */
/*   By: Kaan Koç                                                             */
/*                                                                            */
/* ************************************************************************** */

#include "harness.h"
#include <limits.h>

void	test_d(void)
{
	TEST("%d", 0);
	TEST("%d", 1);
	TEST("%d", -1);
	TEST("%d", 9);
	TEST("%d", -9);
	TEST("%d", 10);
	TEST("%d", -10);
	TEST("%d", 42);
	TEST("%d", -42);
	TEST("%d", 100);
	TEST("%d", 1000000);
	TEST("%d", INT_MAX);
	TEST("%d", INT_MIN);
	TEST("%d", INT_MAX - 1);
	TEST("%d", INT_MIN + 1);
	TEST("%d%d", 1, 2);
	TEST(" %d %d ", INT_MIN, INT_MAX);
}

void	test_i(void)
{
	TEST("%i", 0);
	TEST("%i", 7);
	TEST("%i", -7);
	TEST("%i", 42);
	TEST("%i", -42);
	TEST("%i", 1000);
	TEST("%i", INT_MAX);
	TEST("%i", INT_MIN);
	TEST("%i%i%i", 1, -2, 3);
	TEST("%d %i", -100, 100);
}

void	test_u(void)
{
	TEST("%u", 0u);
	TEST("%u", 1u);
	TEST("%u", 9u);
	TEST("%u", 10u);
	TEST("%u", 42u);
	TEST("%u", 1000000u);
	TEST("%u", (unsigned int)INT_MAX);
	TEST("%u", (unsigned int)INT_MAX + 1u);
	TEST("%u", UINT_MAX);
	TEST("%u", UINT_MAX - 1u);
	TEST("%u", (unsigned int)-42);
	TEST("%u%u", 1u, 2u);
	TEST(" %u %u ", 0u, UINT_MAX);
}

void	test_x(void)
{
	TEST("%x", 0u);
	TEST("%x", 1u);
	TEST("%x", 9u);
	TEST("%x", 10u);
	TEST("%x", 15u);
	TEST("%x", 16u);
	TEST("%x", 42u);
	TEST("%x", 255u);
	TEST("%x", 256u);
	TEST("%x", 4096u);
	TEST("%x", 0xdeadbeefu);
	TEST("%x", (unsigned int)INT_MAX);
	TEST("%x", (unsigned int)INT_MIN);
	TEST("%x", UINT_MAX);
	TEST("%x", (unsigned int)-42);
	TEST("%x%x", 10u, 11u);
	TEST(" %x %x ", 0u, UINT_MAX);
}

void	test_upper_x(void)
{
	TEST("%X", 0u);
	TEST("%X", 1u);
	TEST("%X", 9u);
	TEST("%X", 10u);
	TEST("%X", 15u);
	TEST("%X", 16u);
	TEST("%X", 42u);
	TEST("%X", 255u);
	TEST("%X", 256u);
	TEST("%X", 4096u);
	TEST("%X", 0xdeadbeefu);
	TEST("%X", (unsigned int)INT_MAX);
	TEST("%X", (unsigned int)INT_MIN);
	TEST("%X", UINT_MAX);
	TEST("%X", (unsigned int)-42);
	TEST("%X%X", 10u, 11u);
	TEST("%x %X", 0xabcdefu, 0xabcdefu);
}
