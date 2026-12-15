
/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   string.c                                           :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: dderny <dderny@student.42lyon.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/02/20 18:40:00 by dderny            #+#    #+#             */
/*   Updated: 2026/02/20 18:46:57 by dderny           ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include <stddef.h>
#include <stdlib.h>

#include "ft_printf_intern.h"
#include "libft.h"

size_t format_string(char *buffer, char *str, t_fmt_tag tag) {
	size_t written;
	size_t len;

	if (!str) {
		if (tag.precision > 0 && tag.precision < 6)
			str = "";
		else
			str = "(null)";
	}
	len = ft_strlen(str);
	if (tag.precision != -1) len = ft_min(len, tag.precision);
	written = fill_format(&buffer, tag, len);
	ft_memcpy(buffer, str, len);
	written += len;
	return (written);
}
