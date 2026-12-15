
/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   tag.c                                              :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: dderny <dderny@student.42lyon.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/11/18 02:03:26 by dderny            #+#    #+#             */
/*   Updated: 2026/02/17 03:59:26 by dderny           ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include <limits.h>

#include "ft_printf_intern.h"
#include "libft.h"

static t_fmt_sizes tag_get_size(char **c) {
	if (**c == 'l' && (*c)++) {
		if (**c == 'l' && (*c)++)
			return (FSIZE_LL);
		else
			return (FSIZE_L);
	} else if (**c == 'h' && (*c)++) {
		if (**c == 'h' && (*c)++)
			return (FSIZE_HH);
		else
			return (FSIZE_H);
	} else if (**c == 'z' && (*c)++)
		return (FSIZE_Z);
	else if (**c == 'w' && (*c)++)
		return (FSIZE_W);
	return (0);
}

static int take_digit(char **c) {
	int nbr;

	nbr = -1;
	if (ft_isdigit(**c)) {
		nbr = **c - '0';
		(*c)++;
	}
	return (nbr);
}

int tag_get_number(char **str) {
	int oldnbr;
	int nbr;
	int digit;

	nbr = 0;
	oldnbr = 0;
	if (!ft_isdigit(**str)) return (0);
	digit = take_digit(str);
	while (digit != -1) {
		oldnbr = nbr;
		if (nbr > (INT_MAX - digit) / 10) {
			nbr = INT_MAX;
			break;
		} else
			nbr = nbr * 10 + digit;
		if (nbr < oldnbr) return (-1);
		digit = take_digit(str);
	}
	return (nbr);
}

t_fmt_tag extract_tag(char **format) {
	t_fmt_tag tag;

	tag = (t_fmt_tag){.precision = -1};
	while (char_to_flag(**format, &tag.flags)) (*format)++;
	tag.width = tag_get_number(format);
	if (tag.width < 0) return ((t_fmt_tag){.flags = FLAG_ERR});
	if (**format == '.' && (*format)++) {
		if (**format == '*') {
			tag.precision = -2;
			(*format)++;
		} else {
			tag.precision = tag_get_number(format);
			if (tag.precision < 0) return ((t_fmt_tag){.flags = FLAG_ERR});
		}
	}
	tag.size = tag_get_size(format);
	if (char_to_typeflag(**format, &tag.flags))
		(*format)++;
	else
		return ((t_fmt_tag){0});
	return (tag);
}
