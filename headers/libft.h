

#ifndef LIBFT_H
#define LIBFT_H

#include <stddef.h>
size_t ft_strlen(const char *str);
void *ft_memset(void *s, int c, size_t n);
void *ft_memcpy(void *dest, const void *src, size_t n);
long int ft_lmax(long int a, long int b);
int ft_max(int a, int b);
int ft_min(int a, int b);
int ft_isdigit(int c);

#endif
