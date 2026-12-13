
/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   double.c                                           :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: dderny <dderny@student.42lyon.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/02/17 04:05:12 by dderny            #+#    #+#             */
/*   Updated: 2026/02/17 04:48:09 by dderny           ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include <float.h>
#include <math.h>
#include <stddef.h>
#include <stdint.h>
#include <sys/types.h>

#include "ft_printf_intern.h"
#include "libft.h"

static int format_double_err(char *str, float nb, t_fmt_tag tag, size_t *written) {
	if (nb > FLT_MAX) {
		*written = format_string(str, "inf", tag);
	} else if (nb < -FLT_MAX) {
		*written = format_string(str, "-inf", tag);
	} else if (nb != nb) {
		*written = format_string(str, "-nan", tag);
	} else {
		*written = 0;
		return (0);
	}
	return (1);
}

static size_t power10(float val, int pow) {
	int i;

	i = 0;
	while (i < pow) {
		val *= 10;
		i++;
	}
	return (val);
}

static int64_t ft_round(int64_t x) {
	if (x % 10 >= 5) x += 10;
	return (x / 10);
}

size_t format_double(char *str, double nb, t_fmt_tag tag) {
	int64_t base;
	uint64_t fract;
	size_t written;
	t_fmt_tag base_tag;
	int precision;

	precision = 6;
	if (tag.precision >= 0) precision = tag.precision;
	if (format_double_err(str, nb, tag, &written)) return (written);
	base = (int64_t)nb;
	fract = (uint64_t)(power10(nb - base, precision));
	if (precision == 0) base += fract;
	base_tag = (t_fmt_tag){.flags = tag.flags, .precision = -1, .width = -1};
	base_tag.flags |= FLAG_I;
	if (nb == 0.f) base_tag.flags |= FLAG_F_MINUS;
	written = format_signed(str, base, base_tag);
	if (precision != 0) {
		str[written] = '.';
		written++;
		written += format_unsigned(
			str + written, fract,
			(t_fmt_tag){.flags = FLAG_U, .precision = precision, .width = -1});
	}
	return (written);
}
