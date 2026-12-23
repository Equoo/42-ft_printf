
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
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <sys/types.h>

#include "ft_printf_intern.h"

static int format_double_err(char *str, float nb, t_fmt_tag tag, size_t *written) {
	if (nb > FLT_MAX) {
		if (tag.flags & FLAG_FU)
			*written = format_string(str, "INF", tag);
		else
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

static double power10(double val, int pow) {
	int i;

	i = 0;
	while (i < pow) {
		val *= 10;
		i++;
	}
	return (val);
}

static int64_t from_double(double n, int precision, uint64_t *fract) {
	double fract_d;
	int64_t base;
	double sign;

	sign = 1.f;
	if (n < 0) {
		n *= -1.f;
		sign = -1.f;
	}
	base = (int64_t)n;
	if (precision == 0 && n > 1 && n - base >= 0.5f) base++;
	fract_d = power10(n - (int64_t)n, precision);
	*fract = (uint64_t)(fract_d);
	if (fract_d - *fract > 0.5f) (*fract)++;
	if (*fract >= power10(1, precision)) {
		*fract = 0;
		base++;
	}
	return (base * sign);
}

size_t format_double(char *str, double nb, t_fmt_tag tag) {
	int64_t base;
	uint64_t fract;
	size_t written;
	t_fmt_tag base_tag;
	int precision;

	if (format_double_err(str, nb, tag, &written)) return (written);
	precision = 6;
	if (tag.precision >= 0) precision = tag.precision;
	base = from_double(nb, precision, &fract);
	// printf("TEST: %ld, %lu, %.16f\n", base, fract, nb);
	base_tag = (t_fmt_tag){
		.flags = tag.flags | FLAG_I, .precision = -1, .width = tag.width};
	if (*((uint64_t *)&nb) >> 63) base_tag.flags |= FLAG_F_MINUS;
	written = format_signed(str, base, base_tag);
	if (precision > 0 || tag.flags & FLAG_HASH) str[written++] = '.';
	if (precision > 0) {
		written += format_unsigned(
			str + written, fract,
			(t_fmt_tag){.flags = FLAG_U, .precision = precision, .width = -1});
	}
	return (written);
}
