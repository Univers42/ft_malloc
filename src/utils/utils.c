/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   utils.c                                            :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: dlesieur <dlesieur@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/11/01 20:05:42 by dlesieur          #+#    #+#             */
/*   Updated: 2026/03/14 00:30:11 by dlesieur         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "alloc.h"
#include <unistd.h>
#include <sys/mman.h>

/* could also use (((x) & -(x)) == x) */
int	is_powerof2(int x)
{
	return (((x - 1) & x) == 0);
}

/* round up to pages */
size_t	pages_round_up(size_t bytes)
{
	size_t	p;

	p = (size_t) getpagesize();
	return ((bytes + p - 1) & ~(p - 1));
}

/* allocate a new anonymous mapping of new_pages */
/* Same hugepage advice as zone_allocate_memory: large re-mappings are
   exactly the ones whose fault storm shows up as system time. */
void	*alloc_new_mapping(size_t new_pages)
{
	void	*newptr;

	newptr = mmap(NULL, new_pages, PROT_READ | PROT_WRITE,
			MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
	if (newptr == MAP_FAILED)
		return (MAP_FAILED);
#ifdef MADV_HUGEPAGE
	if (new_pages >= (size_t)(2 * 1024 * 1024))
		madvise(newptr, new_pages, MADV_HUGEPAGE);
#endif
	return (newptr);
}
