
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

#include "ft_printf_intern.h"
#include "libft.h"
#include <stddef.h>
#include <stdlib.h>

size_t format_char(char *buffer, char c, t_fmt_tag tag) {
	size_t written;

	written = 1;
	*buffer = c;
	(void)tag;
	return (written);
}
