/**
 * @file	oemtext.h
 * @breif	Interface of the text converter
 */

#include "codecnv/codecnv.h"

#ifdef __cplusplus
extern "C"
{
#endif

UINT oemtext_mbtoucs2(UINT cp, wchar_t *dst, UINT dcnt, const char *src, UINT scnt);
UINT oemtext_ucs2tomb(UINT cp, char *dst, UINT dcnt, const wchar_t *src, UINT scnt);
UINT oemtext_mbtoutf8(UINT cp, char *dst, UINT dcnt, const char *src, UINT scnt);
UINT oemtext_utf8tomb(UINT cp, char *dst, UINT dcnt, const char *src, UINT scnt);

UINT oemtext_chartoucs2(wchar_t *dst, UINT dcnt, const char *src, UINT scnt);
UINT oemtext_ucs2tochar(char *dst, UINT dcnt, const wchar_t *src, UINT scnt);
UINT oemtext_chartoutf8(char *dst, UINT dcnt, const char *src, UINT scnt);
UINT oemtext_utf8tochar(char *dst, UINT dcnt, const char *src, UINT scnt);

#ifdef __cplusplus
}
#endif

#if defined(OSLANG_UTF8)
#define oemtext_sjistooem(a, b, c, d)	oemtext_mbtoutf8(932, a, b, c, d)
#define oemtext_oemtosjis(a, b, c, d)	oemtext_utf8tomb(932, a, b, c, d)
#elif defined(OSLANG_UCS2)
#define oemtext_sjistooem(a, b, c, d)	oemtext_mbtoucs2(932, a, b, c, d)
#define	oemtext_oemtosjis(a, b, c, d)	oemtext_ucs2tomb(932, a, b, c, d)
#endif

// ---- Windows—p TCHAR-OEMCHAR•ÏŠ·

#undef OEMCHAR_SAME_TCHAR

#if !defined(_UNICODE) && defined(OSLANG_UCS2)
#define tchartooem				oemtext_chartoucs2
#define oemtotchar				oemtext_ucs2tochar
#elif !defined(_UNICODE) && defined(OSLANG_UTF8)
#define tchartooem				oemtext_chartoutf8
#define oemtotchar				oemtext_utf8tochar
#elif defined(_UNICODE) && (defined(OSLANG_ANK) || defined(OSLANG_SJIS))
#define tchartooem(a, b, c, d)	oemtext_ucs2tomb(932, a, b, c, d)
#define oemtotchar(a, b, c, d)	oemtext_mbtoucs2(932, a, b, c, d)
#elif defined(_UNICODE) && defined(OSLANG_UTF8)
#define tchartooem				codecnv_ucs2toutf8
#define oemtotchar				codecnv_utf8toucs2
#else
#define OEMCHAR_SAME_TCHAR
#endif
