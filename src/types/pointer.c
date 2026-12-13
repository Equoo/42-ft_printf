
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

#include "ft_printf_intern.h"

size_t format_pointer(char *str, uint64_t nb, t_fmt_tag tag) {
	size_t written;

	if (nb == 0) {
		written = format_string(str, "(nil)", tag);
	} else {
		written = format_unsigned(str, nb, tag);
	}
	return (written);
}
