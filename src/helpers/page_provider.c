/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   page_provider.c                                    :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: dlesieur <dlesieur@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/06 12:00:00 by dlesieur          #+#    #+#             */
/*   Updated: 2026/12/06 12:00:00 by dlesieur         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

/*
** ft_sbrk: the one place the allocator moves its program break.
**
** Every caller wants sbrk() semantics: a contiguous heap that grows and
** shrinks at its top, (void *)-1 on failure. Linux keeps the real sbrk.
** Darwin marks sbrk deprecated (an -Werror build fails) and its emulation
** is a fixed 4 MiB region, so there the break lives inside one mmap
** reservation: reserved PROT_NONE up front, committed read/write as the
** break rises, decommitted (MADV_FREE + PROT_NONE) as it falls.
**
** Callers already run under the allocator lock (lock.c), so the break
** state needs no lock of its own.
**
** Caveat: on Darwin the heap is capped at FTM_BRK_RESERVE bytes of address
** space; growth past it fails with ENOMEM exactly like a refused sbrk, and
** the allocator falls back to its mmap path. Raise the constant if a
** workload needs a larger contiguous heap.
*/

#include "alloc.h"

#ifdef __APPLE__

# define FTM_BRK_RESERVE 0x400000000UL

typedef struct s_brk
{
	char	*base;
	char	*cur;
	char	*committed;
	char	*end;
}	t_brk;

static t_brk	*brk_state(void)
{
	static t_brk	state;
	void			*map;

	if (state.base)
		return (&state);
	map = mmap(NULL, FTM_BRK_RESERVE, PROT_NONE,
			MAP_PRIVATE | MAP_ANON, -1, 0);
	if (map == MAP_FAILED)
		return (NULL);
	state.base = (char *)map;
	state.cur = state.base;
	state.committed = state.base;
	state.end = state.base + FTM_BRK_RESERVE;
	return (&state);
}

static int	brk_commit(t_brk *b, char *newbrk)
{
	size_t	page;
	char	*top;

	page = (size_t)getpagesize();
	top = (char *)(((uintptr_t)newbrk + page - 1) & ~(uintptr_t)(page - 1));
	if (top > b->committed)
	{
		if (mprotect(b->committed, (size_t)(top - b->committed),
			PROT_READ | PROT_WRITE) != 0)
			return (-1);
	}
	else if (top < b->committed)
	{
		madvise(top, (size_t)(b->committed - top), MADV_FREE);
		mprotect(top, (size_t)(b->committed - top), PROT_NONE);
	}
	b->committed = top;
	return (0);
}

static void	*brk_refuse(void)
{
	errno = ENOMEM;
	return ((void *)-1);
}

void	*ft_sbrk(intptr_t increment)
{
	t_brk	*b;
	char	*old;

	b = brk_state();
	if (!b)
		return (brk_refuse());
	old = b->cur;
	if ((increment > 0 && increment > b->end - b->cur)
		|| (increment < 0 && -increment > b->cur - b->base))
		return (brk_refuse());
	if (increment != 0 && brk_commit(b, b->cur + increment) != 0)
		return (brk_refuse());
	b->cur += increment;
	return (old);
}

#else

void	*ft_sbrk(intptr_t increment)
{
	return (sbrk(increment));
}

#endif
