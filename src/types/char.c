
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

size_t format_char(char *buffer, char c, t_fmt_tag tag) {
	size_t written;

	written = fill_format(&buffer, tag, 1);
	written++;
	*buffer = c;
	return (written);
}
