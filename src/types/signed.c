
/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   signed.c                                           :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: dderny <dderny@student.42lyon.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/11/18 02:03:24 by dderny            #+#    #+#             */
/*   Updated: 2025/11/18 02:04:07 by dderny           ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "ft_printf_intern.h"
#include "libft.h"

static void add_sign(char *str, int64_t nb, t_fmt_flags flags) {
	if (nb < 0 || flags & FLAG_F_MINUS)
		str[0] = '-';
	else if (flags & FLAG_PLUS)
		str[0] = '+';
	else if (flags & FLAG_SPACE)
		str[0] = ' ';
}

static void put_nbr(char *str, int64_t nb, size_t len) {
	if (nb < 0) nb *= -1;
	if (!nb) str[--len] = '0';
	while (nb) {
		str[--len] = nb % 10 + '0';
		nb /= 10;
	}
}

size_t format_signed(char *str, int64_t nb, t_fmt_tag tag) {
	const size_t len = get_nb_len(nb, tag, 1, NULL);
	const size_t total = ft_lmax(tag.width, len);
	const size_t fill = fill_format(&str, tag, len);

	// printf("feur %.0d\n", 0);
	if (tag.precision > 0) ft_memset(str, '0', total - fill);
	if (tag.flags & FLAG_ZERO && ~tag.flags & FLAG_MINUS && tag.precision < 0)
		add_sign(str - fill, nb, tag.flags);
	else
		add_sign(str, nb, tag.flags);
	if (tag.precision == 0 && nb == 0) return (total);
	if (tag.flags & FLAG_MINUS)
		put_nbr(str, nb, len);
	else
		put_nbr(str, nb, total - fill);
	return (total);
}
