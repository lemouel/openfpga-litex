/*
 * Copyright (c) 2008, Noel Lemouel
 */

#include <stddef.h>

void *memcpy(void *s1, const void *s2, size_t n)
{
	unsigned char *d = (unsigned char *)s1;
	unsigned char *s = (unsigned char *)s2;

	while (n--) *d++ = *s++;

	return s1;
}

void *memset(void *s, int c, size_t n)
{
	unsigned char *d = (unsigned char *)s;

	while (n--) *d++ = (unsigned char)c;

	return s;
}

int strcmp(const char *s1, const char *s2)
{
	while (*s1==*s2 && *s1 && *s2) s1++, s2++;
	return *s1-*s2;
}

char tolower(char s)
{
	if(('A' <= s) && (s <= 'Z'))
		return 'a' + (s - 'A');
	return s;
}

int strcasecmp(const char *s1, const char *s2)
{
	while ((tolower(*s1)==tolower(*s2)) && *s1 && *s2) s1++, s2++;
	return *s1-*s2;
}

char *strcpy(char *s1, const char *s2)
{
	while (*s1++ = *s2++);
	return s1;
}

char *strncpy(char *s1, const char *s2, size_t n)
{
	if(n) while ((*s1++ = *s2++) && --n);
	return s1;
}

int strncmp(char *s1, const char *s2, size_t n)
{
	while (*s1==*s2 && *s1 && *s2 && --n) s1++, s2++;
	return *s1-*s2;
}

int strncasecmp(char *s1, const char *s2, size_t n)
{
	while ((tolower(*s1)==tolower(*s2)) && *s1 && *s2 && --n) s1++, s2++;
	return *s1-*s2;
}

size_t strlen(const char *s)
{
	const char *sc = s;

	if(!s) return 0;

	while(*sc) ++sc;

	return (size_t)(sc - s);
}

size_t strnlen(const char *s, size_t maxlen)
{
	const char *sc = s;

	if(!s) return 0;

	while(*sc && maxlen--) ++sc;

	return (size_t)(sc - s);
}

// https://git.musl-libc.org/cgit/musl/tree/COPYRIGHT
// Copyright (c) 2005-2020 Rich Felker, et al.

// musl libc, src/string/strcat.c

char *strcat(char *restrict dest, const char *restrict src)
{
	strcpy(dest + strlen(dest), src);
	return dest;
}

// musl libc, src/string/memcmp.c

int memcmp(const void *vl, const void *vr, size_t n)
{
	const unsigned char *l=vl, *r=vr;
	for (; n && *l == *r; n--, l++, r++);
	return n ? *l-*r : 0;
}
