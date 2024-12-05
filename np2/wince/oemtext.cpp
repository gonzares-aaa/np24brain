#include "compiler.h"
#include "oemtext.h"

// Use WinAPI version

UINT oemtext_mbtoucs2(UINT cp, wchar_t *dst, UINT dcnt, const char *src, UINT scnt)
{
	const int srccnt = (static_cast<SINT>(scnt) > 0) ? scnt : -1;

	int dstcnt = 0;
	if (static_cast<SINT>(dcnt) > 0)
	{
		dstcnt = dcnt;
		if (srccnt < 0)
		{
			dstcnt = dstcnt - 1;
			if (dstcnt == 0)
			{
				if (dst)
				{
					dst[0] = '\0';
				}
				return 1;
			}
		}
	}

	int r = MultiByteToWideChar(cp, MB_PRECOMPOSED, src, srccnt, dst, dstcnt);
	if ((r == 0) && (dstcnt != 0))
	{
		r = dstcnt;
		if (srccnt < 0)
		{
			if (dst)
			{
				dst[r] = '\0';
			}
			r++;
		}
	}
	return r;
}

UINT oemtext_ucs2tomb(UINT cp, char *dst, UINT dcnt, const wchar_t *src, UINT scnt)
{
	const int srccnt = (static_cast<SINT>(scnt) > 0) ? scnt : -1;

	int dstcnt = 0;
	if (static_cast<SINT>(dcnt) > 0)
	{
		dstcnt = dcnt;
		if (srccnt < 0)
		{
			dstcnt = dstcnt - 1;
			if (dstcnt == 0)
			{
				if (dst)
				{
					dst[0] = '\0';
				}
				return 1;
			}
		}
	}

	int r = WideCharToMultiByte(cp, 0, src, srccnt, dst, dstcnt, NULL, NULL);
	if ((r == 0) && (dstcnt != 0))
	{
		r = dstcnt;
		if (srccnt < 0)
		{
			if (dst)
			{
				dst[r] = '\0';
			}
			r++;
		}
	}
	return r;
}

UINT oemtext_mbtoutf8(UINT cp, char *dst, UINT dcnt, const char *src, UINT scnt)
{
	UINT leng = MultiByteToWideChar(cp, MB_PRECOMPOSED, src, scnt, NULL, 0);
	if (leng == 0)
	{
		return 0;
	}
	wchar_t* ucs2 = new wchar_t[leng];
	MultiByteToWideChar(cp, MB_PRECOMPOSED, src, scnt, ucs2, leng);
	if (static_cast<SINT>(scnt) < 0)
	{
		leng = static_cast<UINT>(-1);
	}
	const UINT ret = codecnv_ucs2toutf8(dst, dcnt, reinterpret_cast<UINT16*>(ucs2), leng);
	delete[] ucs2;
	return ret;
}

UINT oemtext_utf8tomb(UINT cp, char *dst, UINT dcnt, const char *src, UINT scnt)
{
	UINT leng = codecnv_utf8toucs2(NULL, 0, src, scnt);
	if (leng == 0)
	{
		return 0;
	}
	wchar_t* ucs2 = new wchar_t[leng];
	codecnv_utf8toucs2(reinterpret_cast<UINT16*>(ucs2), leng, src, scnt);
	if (static_cast<SINT>(scnt) < 0)
	{
		leng = static_cast<UINT>(-1);
	}
	const UINT ret = WideCharToMultiByte(cp, 0, ucs2, leng, dst, dcnt, NULL, NULL);
	delete[] ucs2;
	return ret;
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
