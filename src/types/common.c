

#include <stddef.h>

#include "ft_printf_intern.h"
#include "libft.h"

size_t fill_format(char **str, t_fmt_tag tag, const size_t total) {
	size_t written;

	if (tag.width != -1) {
		if (tag.precision < 0 && tag.flags & FLAG_ZERO && ~tag.flags & FLAG_MINUS)
			ft_memset(*str, '0', tag.width);
		else
			ft_memset(*str, ' ', tag.width);
		written = ft_lmax(tag.width - total, 0);
		if (!(tag.flags & FLAG_MINUS)) *str += written;
		return (written);
	}
	return (0);
}

int base_fromtag(char **base, t_fmt_tag tag) {
	int len;

	len = 10;
	if (base) *base = BASE10;
	if (tag.flags & FLAG_I || tag.flags & FLAG_U)
		len = 10;
	else if (tag.flags & FLAG_O)
		len = 8;
	else {
		if (base) *base = BASE16L;
		len = 16;
		if (base && tag.flags & FLAG_XU) *base = BASE16U;
	}
	return (len);
}

size_t unsigned_headers(char *str, uint64_t nb, size_t len, t_fmt_tag tag) {
	size_t written;
	char *header;

	written = 0;
	header = 0;
	if (has_flags(tag.flags, FLAG_HASH | FLAG_O) &&
		(tag.precision < 0 || len >= (size_t)tag.precision))
		header = "0";
	else if (nb && (has_flags(tag.flags, FLAG_HASH | FLAG_X) || tag.flags & FLAG_P))
		header = "0x";
	else if (nb && has_flags(tag.flags, FLAG_HASH | FLAG_XU))
		header = "0X";
	if (header) {
		written = ft_strlen(header);
		if (str) ft_memcpy(str, header, written);
	}
	return (written);
}

size_t get_nb_len(const int64_t snb, const t_fmt_tag tag, const int issigned,
				  size_t *nblen_out) {
	size_t len;
	size_t nblen;
	uint64_t nb;
	const int base = base_fromtag(NULL, tag);

	len = 0;
	nb = snb;
	if (issigned && snb < 0) nb *= -1;
	while (nb) {
		nb /= base;
		len++;
	}
	len = ft_max(1, len);
	nblen = len;
	if (nblen_out) *nblen_out = nblen;
	if (tag.precision > 0) len = ft_max(tag.precision, len);
	if (tag.precision == 0 && snb == 0) len = 0;
	if (!snb && has_flags(tag.flags, FLAG_O | FLAG_HASH)) len = 0;
	if (!issigned) len += unsigned_headers(NULL, snb, nblen, tag);
	if (issigned && (snb < 0 || tag.flags & FLAG_PLUS || tag.flags & FLAG_SPACE ||
					 tag.flags & FLAG_F_MINUS))
		len++;
	return (len);
}

void put_nbr(char *str, uint64_t nb, size_t len, t_fmt_tag tag) {
	char *base;
	const int baselen = base_fromtag(&base, tag);

	if (!nb) str[--len] = base[0];
	while (nb) {
		str[--len] = base[nb % baselen];
		nb /= baselen;
	}
}
