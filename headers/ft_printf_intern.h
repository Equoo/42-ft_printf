
/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   p_printf.h                                         :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: dderny <dderny@student.42lyon.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/11/18 02:09:47 by dderny            #+#    #+#             */
/*   Updated: 2026/02/20 18:45:24 by dderny           ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#ifndef FT_PRINTF_INTERN_H
#define FT_PRINTF_INTERN_H
#include <stdarg.h>
#include <stddef.h>
#include <stdint.h>
#include <sys/types.h>

#define PRINTF_BUFFER_SIZE 4096
#define FORMAT_FLAGS "-+0 #"
#define TYPES_N 10
#define FORMAT_TYPES "diuoxXfFcsp"

#define BASE10 "0123456789"
#define BASE16L "0123456789abcdef"
#define BASE16U "0123456789ABCDEF"

typedef enum e_fmt_sizes {
	FSIZE_NONE,
	FSIZE_HH,
	FSIZE_H,
	FSIZE_LL,
	FSIZE_L,
	FSIZE_Z,
	FSIZE_W,
} t_fmt_sizes;

typedef enum e_fmt_flags {
	FLAG_I = 1,
	FLAG_U = 1 << 1,
	FLAG_O = 1 << 2,
	FLAG_X = 1 << 3,
	FLAG_XU = 1 << 4,
	FLAG_F = 1 << 5,
	FLAG_FU = 1 << 6,
	FLAG_C = 1 << 7,
	FLAG_S = 1 << 8,
	FLAG_P = 1 << 9,
	FLAG_MINUS = 1 << 10,
	FLAG_PLUS = 1 << 11,
	FLAG_ZERO = 1 << 12,
	FLAG_SPACE = 1 << 13,
	FLAG_HASH = 1 << 14,
	FLAG_F_MINUS = 1 << 15,
	FLAG_ERR = 1 << 16
} t_fmt_flags;

typedef struct s_fmt_tag {
	t_fmt_flags flags;
	int width;
	int precision;
	t_fmt_sizes size;
} t_fmt_tag;

typedef union u_fmt_val {
	int64_t int64;
	uint64_t uint64;
	intptr_t ptr;
	char *s;
	double d;
	char c;
	unsigned char uc;
	short int si;
	int i;
	long int li;
	long long int lli;
	unsigned short int su;
	unsigned int u;
	unsigned long int lu;
	unsigned long long int llu;
	size_t size;
} t_fmt_val;

int vformat(char *str, const size_t size, const char *format, va_list ap);

size_t fill_format(char **str, t_fmt_tag tag, const size_t total);
size_t get_nb_len(const int64_t snb, const t_fmt_tag tag, const int issigned,
				  size_t *nblen_out);
size_t unsigned_headers(char *str, uint64_t nb, size_t len, t_fmt_tag tag);
int base_fromtag(char **base, t_fmt_tag tag);

t_fmt_val pop_value(va_list ap, t_fmt_tag tag);

t_fmt_tag extract_tag(char **format);
t_fmt_flags char_to_flag(char c, t_fmt_flags *out);
t_fmt_flags char_to_typeflag(char c, t_fmt_flags *out);
int has_flags(t_fmt_flags a, t_fmt_flags b);
void put_nbr(char *str, uint64_t nb, size_t len, t_fmt_tag tag);

size_t format_value(char *buffer, t_fmt_val value, t_fmt_tag tag);
size_t format_signed(char *str, int64_t nb, t_fmt_tag tag);
size_t format_unsigned(char *str, uint64_t nb, t_fmt_tag tag);
size_t format_pointer(char *str, uint64_t nb, t_fmt_tag tag);
size_t format_double(char *str, double nb, t_fmt_tag tag);
size_t format_string(char *buffer, char *str, t_fmt_tag tag);
size_t format_char(char *buffer, char c, t_fmt_tag tag);

#endif
