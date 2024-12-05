#include "compiler.h"
#include "oemtext.h"

// Use WinAPI version

UINT oemtext_mbtoucs2(UINT cp, wchar_t *dst, UINT dcnt, const char *src, UINT scnt) {

	int		srccnt;
	int		dstcnt;
	int		r;

	if (((SINT)scnt) > 0) {
		srccnt = scnt;
	}
	else {
		srccnt = -1;
	}
	if (((SINT)dcnt) > 0) {
		dstcnt = dcnt;
		if (srccnt < 0) {
			dstcnt = dstcnt - 1;
			if (dstcnt == 0) {
				if (dst) {
					dst[0] = '\0';
				}
				return(1);
			}
		}
	}
	else {
		dstcnt = 0;
	}
	r = MultiByteToWideChar(cp, MB_PRECOMPOSED, src, srccnt, dst, dstcnt);
	if ((r == 0) && (dstcnt != 0)) {
		r = dstcnt;
		if (srccnt < 0) {
			if (dst) {
				dst[r] = '\0';
			}
			r++;
		}
	}
	return(r);
}

UINT oemtext_ucs2tomb(UINT cp, char *dst, UINT dcnt, const wchar_t *src, UINT scnt) {

	int		srccnt;
	int		dstcnt;
	int		r;

	if (((SINT)scnt) > 0) {
		srccnt = scnt;
	}
	else {
		srccnt = -1;
	}
	if (((SINT)dcnt) > 0) {
		dstcnt = dcnt;
		if (srccnt < 0) {
			dstcnt = dstcnt - 1;
			if (dstcnt == 0) {
				if (dst) {
					dst[0] = '\0';
				}
				return(1);
			}
		}
	}
	else {
		dstcnt = 0;
	}
	r = WideCharToMultiByte(cp, 0, src, srccnt, dst, dstcnt, NULL, NULL);
	if ((r == 0) && (dstcnt != 0)) {
		r = dstcnt;
		if (srccnt < 0) {
			if (dst) {
				dst[r] = '\0';
			}
			r++;
		}
	}
	return(r);
}

UINT oemtext_mbtoutf8(UINT cp, char *dst, UINT dcnt, const char *src, UINT scnt) {

	UINT	leng;
	wchar_t	*ucs2;
	UINT	ret;

	(void)scnt;

	leng = MultiByteToWideChar(cp, MB_PRECOMPOSED, src, scnt, NULL, 0);
	if (leng == 0) {
		return(0);
	}
	ucs2 = (wchar_t *)_MALLOC(leng * sizeof(wchar_t), "");
	if (ucs2 == NULL) {
		return(0);
	}
	MultiByteToWideChar(cp, MB_PRECOMPOSED, src, scnt, ucs2, leng);
	if (((SINT)scnt) < 0) {
		leng = (UINT)-1;
	}
	ret = codecnv_ucs2toutf8(dst, dcnt, (UINT16 *)ucs2, leng);
	_MFREE(ucs2);
	return(ret);
}

UINT oemtext_utf8tomb(UINT cp, char *dst, UINT dcnt, const char *src, UINT scnt) {

	UINT	leng;
	wchar_t	*ucs2;
	UINT	ret;

	(void)scnt;

	leng = codecnv_utf8toucs2(NULL, 0, src, scnt);
	if (leng == 0) {
		return(0);
	}
	ucs2 = (wchar_t *)_MALLOC(leng * sizeof(wchar_t), "");
	if (ucs2 == NULL) {
		return(0);
	}
	codecnv_utf8toucs2((UINT16 *)ucs2, leng, src, scnt);
	if (((SINT)scnt) < 0) {
		leng = (UINT)-1;
	}
	ret = WideCharToMultiByte(cp, 0, ucs2, leng, dst, dcnt, NULL, NULL);
	_MFREE(ucs2);
	return(ret);
}

// ----

UINT oemtext_chartoucs2(wchar_t *dst, UINT dcnt, const char *src, UINT scnt)
{
	return oemtext_mbtoucs2(CP_ACP, dst, dcnt, src, scnt);
}

UINT oemtext_ucs2tochar(char *dst, UINT dcnt, const wchar_t *src, UINT scnt)
{
	return oemtext_ucs2tomb(CP_ACP, dst, dcnt, src, scnt);
}

UINT oemtext_chartoutf8(char *dst, UINT dcnt, const char *src, UINT scnt)
{
	return oemtext_mbtoutf8(CP_ACP, dst, dcnt, src, scnt);
}

UINT oemtext_utf8tochar(char *dst, UINT dcnt, const char *src, UINT scnt)
{
	return oemtext_utf8tomb(CP_ACP, dst, dcnt, src, scnt);
}
