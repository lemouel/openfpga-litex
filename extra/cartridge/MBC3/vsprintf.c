/*
 * Copyright (c) 2008-2019, Noel Lemouel
 */

/*
 * %[parameter][flags][width][.precision][length]type
 *
 * limitations:
 *   unsigned int has to be >= 16bits
 *   '*' or '*m$' not supported in width field
 *   '*' or '*m$' not supported in precision field
 */

#include <stdarg.h>

#define FLAG_POS  0x0001
#define FLAG_NEG  0x0002
#define FLAG_ALT  0x0004
#define FLAG_ZRO  0x0008
#define FLAG_SPC  0x0010

#define LMOD_H    0x0001
#define LMOD_HH   0x0002
#define LMOD_L    0x0004
#define LMOD_LL   0x0008
#define LMOD__L   0x0010
/* #define LMOD_Q    0x0020 = LMOD_LL */
#define LMOD_J    0x0040
#define LMOD_Z    0x0080
#define LMOD_T    0x0100

#define FLD_FLAG  0x0001
#define FLD_WDTH  0x0002
#define FLD_PCSN  0x0004
#define FLD_LMOD  0x0008

static const char* chr_lower = "0123456789abcdef";
static const char* chr_upper = "0123456789ABCDEF";

typedef struct {
	unsigned int fields;
	unsigned int base;
	unsigned int uc;

	unsigned int param;
	unsigned int flags;
	unsigned int fldwdth;
	unsigned int fldpcsn;
	unsigned int fldmod;
} format_t;

static int uintcvrt(char *s, unsigned long val, format_t *f)
{
	int i;
	char c;
	char *p = s;

	/* convert */

	if (!val) *(p++) = '0'; /* ? */

	while(val) {
		f->uc ? (*(p++)=chr_upper[val%f->base]) : (*(p++)=chr_lower[val%f->base]);
		val = val / f->base;
	}

	/* pad */

	c = ' ';
	if(f->fldwdth) {
		/* '+' & ' ' are ignored in unsigned conversion ? */
		/* if(f->flags |= FLAG_SPC) c = ' '; */
		if(f->flags & FLAG_ZRO) c = '0';
		i = f->fldwdth - (p - s);
		if(i > 0) {
			while(i--)
				*(p++) = c;
		}
	}

	if(f->fldpcsn) {
		i = f->fldpcsn - (p - s);
		if(i > 0) {
			while(i--)
				*(p++) = '0';
		}
	}

	/* reverse */

	i = p-- - s;

	while(s < p) {
		c = *s, *s++ = *p, *p-- = c;
	}

	return i;
}

static int intcvrt(char *s, int val, format_t *f)
{
	if(val < 0) {
		*s++ = '-';
		if(f->fldwdth) f->fldwdth--;
		if(f->fldpcsn) f->fldpcsn--;
		return uintcvrt(s, ~(val - 1), f) + 1;
	} else {
		return uintcvrt(s, val, f);
	}
}

#ifdef NO_STRING_H
static void *memset(void *s, int c, unsigned long n)
{
	unsigned char *d = (unsigned char *)s;

	while (n--) *d++ = (unsigned char)c;

	return s;
}
#else
#include <string.h>
#endif

int vsprintf(char *s, const char *format, va_list ap)
{
	int i, n;
	int brk;
	char *o = s;

	char *p;
	format_t f;

	while(*format) {

		if(*format == '%') {
			format++;

			memset((void *)&f, 0, sizeof(format_t));

			if(*(format) == '%') { /* % escape a regular '%' char */
				*(s++) = '%';
				format++;
				continue;
			}

			/* parameters POSIX extension not C99 */
			if (*(format+2) == '$') {
				f.param = *(format+1);
				format+=3;
				/* ... ignore them ? */
				continue;
			}

			/* flags */
			brk = 0;
			while(!brk) {
				switch(*format) {
				case '+':
					f.flags |= FLAG_POS;
					f.fields |= FLD_FLAG;
					format++;
					break;
				case '-':
					f.flags |= FLAG_NEG;
					f.fields |= FLD_FLAG;
					format++;
					break;
				case '#':
					f.flags |= FLAG_ALT;
					f.fields |= FLD_FLAG;
					format++;
					break;
				case '0':
					f.flags |= FLAG_ZRO;
					f.fields |= FLD_FLAG;
					format++;
					break;
				case ' ':
					f.flags |= FLAG_SPC;
					f.fields |= FLD_FLAG;
					format++;
					break;
				default:
					brk++;
					break;
				}
			}

			/* field width */
			brk = 0;
			f.fldwdth = 0;
			while(!brk) {
				/* can start with '0' */
				if ((*format >= 0x30) && (*format <= 0x39)) {
					f.fields |= FLD_WDTH;
					f.fldwdth = f.fldwdth * ((f.fldwdth | (*format-30)) ? 10 : 0) + (*format-0x30);
					format++;
				} else
					/* insert '*' or '*m$' support here */
					brk++;
			}

			/* precision */
			f.fldpcsn = 0;
			if(*format == '.') {
				format++;
				brk = 0;
				f.fldpcsn = 0;
				while(!brk) {
					/* can start with '0' */
					if ((*format >= 0x30) && (*format <= 0x39)) {
						f.fields |= FLD_PCSN;
						f.fldpcsn = f.fldpcsn * ((f.fldpcsn | (*format-30)) ? 10 : 0) + (*format-0x30);
						format++;
					} else
						/* insert '*' or '*m$' support here */
						brk++;
				}
			}

			/* length modifier */
			switch(*format) {
			case 'h':
				f.fields |= FLD_LMOD;
				format++;
				/* hh */
				if(*format == 'h') {
					f.fldmod |= LMOD_HH;
					format++;
				} else {
					f.fldmod |= LMOD_H;
				}
				break;
			case 'l':
				f.fields |= FLD_LMOD;
				format++;
				/* ll */
				if(*format == 'l') {
					f.fldmod |= LMOD_LL;
					format++;
				} else {
					f.fldmod |= LMOD_L;
				}
				break;
			case 'L':
				f.fldmod |= LMOD__L;
				f.fields |= FLD_LMOD;
				format++;
				break;
			case 'q':
				/* ('quad'. 4.4BSD and Linux libc5 only. Don't use.)
				 * This is a synonym for ll.
				 */
				f.fldmod |= LMOD_LL;
				f.fields |= FLD_LMOD;
				format++;
			case 'j':
				f.fldmod |= LMOD_J;
				f.fields |= FLD_LMOD;
				format++;
				break;
			case 'z':
				f.fldmod |= LMOD_Z;
				f.fields |= FLD_LMOD;
				format++;
				break;
			case 't':
				f.fldmod |= LMOD_T;
				f.fields |= FLD_LMOD;
				format++;
				break;
			default:
				break;
			}

			/* conversion specifier */
			f.uc = 0;
			switch(*format) {
			case 'c':
				/* char */
				/* gcc: `char' is promoted to `int' when passed through `...' */
				i = va_arg(ap, int /* char */);
				*(s++) = (char)i;
				format++;
				break;
			case 'd':
			case 'i':
				/* signed decimal */
				f.base = 10;
				if(f.fields & FLD_LMOD)
					s += intcvrt(s, va_arg(ap, unsigned long), &f);
				else
					s += intcvrt(s, va_arg(ap, unsigned int), &f);
				format++;
				break;
			case 'o':
				/* unsigned octal */
				f.base = 8;
				if(f.fields & FLD_LMOD)
					s += uintcvrt(s, va_arg(ap, unsigned long), &f);
				else
					s += uintcvrt(s, va_arg(ap, unsigned int), &f);
				format++;
				break;
			case 'u':
				/* unsigned decimal */
				f.base = 10;
				if(f.fields & FLD_LMOD)
					s += uintcvrt(s, va_arg(ap, unsigned long), &f);
				else
					s += uintcvrt(s, va_arg(ap, unsigned int), &f);
				format++;
				break;
			case 'X':
				f.uc = 1;
			case 'x':
				/* unsigned hexadecimal */
				f.base = 16;
				if(f.fields & FLD_LMOD)
					s += uintcvrt(s, va_arg(ap, unsigned long), &f);
				else
					s += uintcvrt(s, va_arg(ap, unsigned int), &f);
				format++;
				break;
			case 'f':
				*(s++) = '?';
				break;
			case 's':
				/* character string */
				p = va_arg(ap, char*);
				if(f.fldpcsn) {
					while(*p && f.fldpcsn--) *(s++) = *(p++);
				} else {
					i = 0, n = 0;
					if(f.fldwdth) {
						while(*p++) i++;
						p-=i+1;
						if((f.fldwdth - i) > 0) {
							n = f.fldwdth - i;
							if(f.flags & FLAG_NEG) s+=(f.fldwdth-n);
							while(n--) *s++ = ' ';
							n = (f.flags & FLAG_NEG) ? (s-=f.fldwdth, f.fldwdth-i) : 0;	// extra parenthesis => SDCC
						}
					}
					while(*p) *(s++) = *(p++); s+=n;
				}
				format++;
				break;
			case 'b':
				/* custom specifier: binary */
				f.base = 2;
				if(f.fields & FLD_LMOD)
					s += uintcvrt(s, va_arg(ap, unsigned long), &f);
				else
					s += uintcvrt(s, va_arg(ap, unsigned int), &f);
				format++;
				break;
			default:
				*(s++) = '?';
				break;
			}
		} else {
			*(s++) = *(format++);
		}
	}
	*(s++) = '\0';
	/* return the number of characters printed  */
	return (s - o - 1);
}
