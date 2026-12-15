
/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   format.c                                           :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: dderny <dderny@student.42lyon.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/10/29 16:08:38 by dderny            #+#    #+#             */
/*   Updated: 2026/02/17 04:02:45 by dderny           ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include <limits.h>
#include <stdarg.h>
#include <stdint.h>

#include "ft_printf_intern.h"

static size_t cp_to_next_tag(char *buffer, char **format, const size_t size) {
	size_t i;

	i = 0;
	while ((i + 1) < size && **format) {
		if (**format == '%') {
			(*format)++;
			if (**format == '%') {
				buffer[i] = **format;
				i++;
				(*format)++;
				continue;
			}
			return (i);
		}
		buffer[i] = **format;
		i++;
		(*format)++;
	}
	return (i);
}

int vformat(char *str, const size_t size, const char *format, va_list ap) {
	size_t written;
	t_fmt_tag tag;
	t_fmt_val value;
	char *fmt;

	fmt = (char *)format;
	written = 0;
	while (*fmt) {
		written += cp_to_next_tag(str + written, &fmt, size - written);
		if (!*fmt) break;
		tag = extract_tag(&fmt);
		if (tag.flags & FLAG_ERR) return (-1);
		if (tag.precision == -2) tag.precision = va_arg(ap, int);
		value = pop_value(ap, tag);
		written += format_value(str + written, value, tag);
	}
	str[written] = 0;
	return (written);
}
