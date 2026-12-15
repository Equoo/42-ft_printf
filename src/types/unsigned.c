/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   unsigned.c                                         :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: dderny <dderny@student.42lyon.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/11/18 02:03:10 by dderny            #+#    #+#             */
/*   Updated: 2025/11/18 02:03:12 by dderny           ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

#include "ft_printf_intern.h"
#include "libft.h"

static void put_nbr(char *str, uint64_t nb, size_t len, t_fmt_tag tag) {
	char *base;
	const int baselen = base_fromtag(&base, tag);

	if (!nb) str[--len] = base[0];
	while (nb) {
		str[--len] = base[nb % baselen];
		nb /= baselen;
	}
}

size_t format_unsigned(char *str, uint64_t nb, t_fmt_tag tag) {
	size_t nblen;
	const size_t len = get_nb_len(nb, tag, 0, &nblen);
	const size_t fill = fill_format(&str, tag, len);
	size_t total;

	total = ft_lmax(tag.width, len);
	if (tag.precision > 0) ft_memset(str, '0', total - fill);
	if (tag.flags & FLAG_ZERO && ~tag.flags & FLAG_MINUS && tag.precision < 0)
		unsigned_headers(str - fill, nb, nblen, tag);
	else
		unsigned_headers(str, nb, nblen, tag);
	if (nb == 0 && (tag.precision == 0 || has_flags(tag.flags, FLAG_O | FLAG_HASH)))
		return (total);
	if (tag.flags & FLAG_MINUS)
		put_nbr(str, nb, len, tag);
	else
		put_nbr(str, nb, total - fill, tag);
	return (total);
}
