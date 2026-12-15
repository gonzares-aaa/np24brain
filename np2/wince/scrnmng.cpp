#include	"compiler.h"
#include	<gx.h>
#include	"bmpdata.h"
#include	"scrnmng.h"
#include	"np2.h"
#include	"winkbd.h"
#include	"scrndraw.h"
#include	"vramhdl.h"
#include	"menubase.h"
#include	"nekop2.res"
#include	"cmndraw.h"
#include	"softkbd.h"


#if defined(GX_DLL)
#pragma comment(lib, "gx.lib")
#endif


typedef struct {
	BOOL	rotate;
	VRAMHDL	vram;
	UINT	posx;
	UINT	posy;
	int		width;
	int		height;
	long	start;
	long	xalign;
	long	yalign;
#if defined(SUPPORT_SOFTKBD)
	int		kbdposy;
	int		kbdheight;
	int		allflash;
#endif
} SCRNMNG;

typedef struct {
	int		width;
	int		height;
} SCRNSTAT;

	GXDisplayProperties		gx_dp;

static	SCRNMNG		scrnmng;
static	SCRNSTAT	scrnstat;
static	SCRNSURF	scrnsurf;

static	UINT8		gx_disable = 1;
extern	GXKeyList	gx_keylist;

static const TCHAR	errmsg[] = _T("Error");


typedef struct {
	int		xalign;
	int		yalign;
	int		width;
	int		height;
	int		srcpos;
	int		dstpos;
} DRAWRECT;


// ---- GX DLL‚Æ‚©

#if !defined(WIN32_PLATFORM_PSPC) || !defined(SIZE_VGA)

#define	GXGETDISPLAYPROPERTIES()	GXGetDisplayProperties()
#define	GXBEGINDRAW()				GXBeginDraw()
#define	GXENDDRAW()					GXEndDraw()

#else // PocketPC2003SE VGA

typedef struct {
	WORD	wFormat;
	WORD	wBPP;
	VOID	*pFramePointer;
	int		cxStride;
	int		cyStride;
	int		cxPixels;
	int		cyPixels;
} RAWFRAMEBUFFERINFO;

#define	GETRAWFRAMEBUFFER	0x00020001

enum {
	RFBIFMT_565		= 1,
	RFBIFMT_555		= 2,
	RFBIFMT_OTHER	= 3
};

static	RAWFRAMEBUFFERINFO	rfbi;

static GXDisplayProperties GXGETDISPLAYPROPERTIES(void) {

	HDC					hdc;
	GXDisplayProperties	ret;

	hdc = GetDC(NULL);
	ExtEscape(hdc, GETRAWFRAMEBUFFER, 0, NULL, sizeof(rfbi), (char *)&rfbi);
	ReleaseDC(NULL, hdc);
	ret.cxWidth = rfbi.cxPixels;
	ret.cyHeight = rfbi.cyPixels;
	ret.cbxPitch = rfbi.cxStride;
	ret.cbyPitch = rfbi.cyStride;
	ret.cBPP = rfbi.wBPP;
	ret.ffFormat = 0;
	switch(rfbi.wFormat) {
		case RFBIFMT_565:
			ret.ffFormat |= kfDirect565;
			break;

		case RFBIFMT_555:
			ret.ffFormat |= kfDirect555;
			break;
	}
	return(ret);
}
#define	GXBEGINDRAW()		(rfbi.pFramePointer)
#define	GXENDDRAW()
#endif


// ----

static BOOL calcdrawrect(DRAWRECT *dr, VRAMHDL s, const RECT_T *rt) {

	int		pos;

	dr->xalign = scrnmng.xalign;
	dr->yalign = scrnmng.yalign;
	dr->srcpos = 0;
	dr->dstpos = scrnmng.start;
	dr->width = min(scrnmng.width, s->width);
	dr->height = min(scrnmng.height, s->height);
	if (rt) {
		pos = max(rt->left, 0);
		dr->srcpos += pos;
		dr->dstpos += pos * dr->xalign;
		dr->width = min(rt->right, dr->width) - pos;

		pos = max(rt->top, 0);
		dr->srcpos += pos * s->width;
		dr->dstpos += pos * dr->yalign;
		dr->height = min(rt->bottom, dr->height) - pos;
	}
	if ((dr->width <= 0) || (dr->height <= 0)) {
		return(FAILURE);
	}
	return(SUCCESS);
}

static void palcnv(CMNPAL *dst, const RGB32 *src, UINT pals, UINT bpp) {

	UINT	i;

	if (bpp == 16) {
		for (i=0; i<pals; i++) {
			dst[i].pal16 = ((src[i].p.r & 0xf8) << 8) |
							((src[i].p.g & 0xfc) << 3) |
							(src[i].p.b >> 3);
		}
	}
}

static void bmp16draw(void *bmp, UINT8 *dst, int width, int height,
												int xalign, int yalign) {

	CMNVRAM	vram;

	vram.ptr = dst;
	vram.width = width;
	vram.height = height;
	vram.xalign = xalign;
	vram.yalign = yalign;
	vram.bpp = 16;
	cmndraw_bmp16(&vram, bmp, palcnv, CMNBMP_CENTER | CMNBMP_MIDDLE);
}


// ----

void scrnmng_initialize(void) {

	scrnstat.width = 640;
	scrnstat.height = 400;
}

BOOL scrnmng_create(HWND hWnd, LONG width, LONG height) {

	TCHAR	msg[32];
#if defined(SUPPORT_SOFTKBD)
	int		kbdheight;
#endif

	if ((width <= 0) || (height <= 0)) {
		return(FAILURE);
	}
	if (GXOpenDisplay(hWnd, GX_FULLSCREEN) == 0) {
		MessageBox(hWnd, _T("Couldn't GAPI Object"),
											errmsg, MB_OK | MB_ICONSTOP);
		return(FAILURE);
	}
	gx_dp = GXGETDISPLAYPROPERTIES();
	if (gx_dp.cBPP != 16) {
		MessageBox(hWnd, _T("Only 16bit color support..."),
											errmsg, MB_OK | MB_ICONSTOP);
		return(FAILURE);
	}
	if (!(gx_dp.ffFormat & kfDirect565)) {
		MessageBox(hWnd, _T("Only 16bit(565) support..."),
											errmsg, MB_OK | MB_ICONSTOP);
		return(FAILURE);
	}

	if ((gx_dp.cxWidth >= (DWORD)width) &&
		(gx_dp.cyHeight >= (DWORD)height)) {
		scrnmng.rotate = FALSE;
	}
	else if ((gx_dp.cxWidth >= (DWORD)height) &&
			(gx_dp.cyHeight >= (DWORD)width)) {
		scrnmng.rotate = TRUE;
	}
	else {
		wsprintf(msg, _T("Required %dx%d..."), width, height);
		MessageBox(hWnd, msg, errmsg, MB_OK | MB_ICONSTOP);
		return(FAILURE);
	}

	if (!scrnmng.rotate) {
		scrnmng.posx = ((gx_dp.cxWidth - width) / 2);
		scrnmng.posy = ((gx_dp.cyHeight - height) / 2);
		scrnmng.start = scrnmng.posx * gx_dp.cbxPitch +
						scrnmng.posy * gx_dp.cbyPitch;
		scrnmng.width = width;
		scrnmng.height = height;
		scrnmng.xalign = gx_dp.cbxPitch;
		scrnmng.yalign = gx_dp.cbyPitch;
	}
	else {
		scrnmng.posx = ((gx_dp.cxWidth - height) / 2);
		scrnmng.posy = ((gx_dp.cyHeight - width) / 2);
		scrnmng.start = ((scrnmng.posy + width - 1) * gx_dp.cbyPitch) +
						(scrnmng.posx * gx_dp.cbxPitch);
		scrnmng.width = width;
		scrnmng.height = height;
		scrnmng.xalign = -gx_dp.cbyPitch;
		scrnmng.yalign = gx_dp.cbxPitch;
	}
	gx_disable = 0;
	scrnmng_clear(TRUE);
#if defined(SUPPORT_SOFTKBD)
	softkbd_initialize();
	if (softkbd_getsize(NULL, &kbdheight) != SUCCESS) {
		kbdheight = 0;
	}
	kbdheight = min(kbdheight, height);
	scrnmng.kbdposy = height - kbdheight;
	scrnmng.kbdheight = kbdheight;
#endif
	return(SUCCESS);
}

void scrnmng_destroy(void) {

	gx_disable = 1;
	GXCloseDisplay();
#if defined(SUPPORT_SOFTKBD)
	softkbd_deinitialize();
#endif
}

#if defined(SUPPORT_SOFTKBD)
void scrnmng_allflash(void) {

	scrnmng.allflash = 1;
}
#endif

RGB16 scrnmng_makepal16(RGB32 pal32) {

	RGB16	ret;

	ret = (pal32.p.r & 0xf8) << 8;
#if defined(SIZE_QVGA) && !defined(SIZE_VGATEST)
	ret += (pal32.p.g & 0xfc) << (3 + 16);
#else
	ret += (pal32.p.g & 0xfc) << 3;
#endif
	ret += pal32.p.b >> 3;
	return(ret);
}

void scrnmng_setwidth(int posx, int width) {

	scrnstat.width = width;
}

void scrnmng_setheight(int posy, int height) {

	scrnstat.height = height;
}

const SCRNSURF *scrnmng_surflock(void) {

	if (gx_disable) {
		return(NULL);
	}
	if (scrnmng.vram == NULL) {
		scrnsurf.ptr = (UINT8 *)GXBEGINDRAW() + scrnmng.start;
		scrnsurf.xalign = scrnmng.xalign;
		scrnsurf.yalign = scrnmng.yalign;
	}
	else {
		scrnsurf.ptr = scrnmng.vram->ptr;
		scrnsurf.xalign = 2;
		scrnsurf.yalign = scrnmng.vram->yalign;
	}
#if !defined(SIZE_VGATEST)
	scrnsurf.width = min(scrnstat.width, 640);
	scrnsurf.height = min(scrnstat.height, 400);
#else
	scrnsurf.width = min(scrnstat.width, 320);
	scrnsurf.height = min(scrnstat.height, 200);
#endif
	scrnsurf.bpp = 16;
	scrnsurf.extend = 0;
	return(&scrnsurf);
}

static void draw_onmenu(void) {

	RECT_T		rt;
	DRAWRECT	dr;
const UINT8		*p;
	UINT8		*q;
const UINT8		*a;
	int			salign;
	int			dalign;
	int			r;

	rt.left = 0;
	rt.top = 0;
#if defined(SUPPORT_SOFTKBD)
	if (!scrnmng.allflash) {
#endif
		rt.right = min(scrnstat.width, 640);
		rt.bottom = min(scrnstat.height, 400);
#if defined(SIZE_QVGA)
		rt.right >>= 1;
		rt.bottom >>= 1;
#endif
#if defined(SUPPORT_SOFTKBD)
	}
	else {
		scrnmng.allflash = 0;
		rt.right = scrnmng.width;
		rt.bottom = scrnmng.height;
	}
#endif
	if (calcdrawrect(&dr, menuvram, &rt) != SUCCESS) {
		return;
	}
	p = scrnmng.vram->ptr + (dr.srcpos * 2);
	q = (UINT8 *)GXBEGINDRAW() + dr.dstpos;
	a = menuvram->alpha + dr.srcpos;
	salign = menuvram->width - dr.width;
	dalign = dr.yalign - (dr.width * dr.xalign);
	do {
		r = dr.width;
		do {
			if (a[0] == 0) {
				*(UINT16 *)q = *(UINT16 *)p;
			}
			p += 2;
			q += dr.xalign;
			a += 1;
		} while(--r);
		p += salign * 2;
		q += dalign;
		a += salign;
	} while(--dr.height);
	GXENDDRAW();
}

#if defined(SUPPORT_BRAINSTATUS)
static void status_draw(const SCRNSURF *surf);
#endif

void scrnmng_surfunlock(const SCRNSURF *surf) {

#if defined(SUPPORT_SOFTKBD)
	CMNVRAM	vram;
#endif

	if (surf) {
		if (scrnmng.vram == NULL) {
#if defined(SUPPORT_SOFTKBD)
			if (scrnmng.allflash) {
				scrnmng.allflash = 0;
				vram.ptr = surf->ptr + (scrnmng.kbdposy * surf->yalign);
				vram.width = scrnmng.width;
				vram.height = scrnmng.kbdheight;
				vram.xalign = surf->xalign;
				vram.yalign = surf->yalign;
				vram.bpp = 16;
				softkbd_paint(&vram, palcnv, TRUE);
			}
#endif
#if defined(SUPPORT_BRAINSTATUS)
			status_draw(surf);
#endif
			GXENDDRAW();
		}
		else {
			if (menuvram) {
				draw_onmenu();
			}
		}
	}
}


// ---- status display (SUPPORT_BRAINSTATUS): input state boxes + speaker mark
// Drawn into the frame buffer margin below the game screen (like M88).
// Glyphs are the same 16x16 dot font as M88 (Latin/digits: Nimbus Sans
// Bold, kana: Noto Sans CJK Bold), so no OS font is involved.

#if defined(SUPPORT_BRAINSTATUS)

#define STATUSRGB(r, g, b) \
	((UINT16)((((r) >> 3) << 11) | (((g) >> 2) << 5) | ((b) >> 3)))

typedef struct {
	UINT8	code;
	UINT16	rows[16];
} STATUSGLYPH;

static const STATUSGLYPH statusglyphs[] = {
	{ 0x31, { 0x0000, 0x0060, 0x00e0, 0x07e0, 0x07e0, 0x00e0, 0x00e0, 0x00e0, 0x00e0, 0x00e0, 0x00e0, 0x00e0, 0x00e0, 0x00e0, 0x00e0, 0x0000 } },	// 1
	{ 0x32, { 0x0000, 0x07e0, 0x0ff0, 0x0e78, 0x1c38, 0x1c38, 0x0038, 0x0070, 0x00f0, 0x03c0, 0x0780, 0x0f00, 0x1ff0, 0x1ff8, 0x1ff8, 0x0000 } },	// 2
	{ 0x33, { 0x0000, 0x07c0, 0x0fe0, 0x1ce0, 0x1c70, 0x0860, 0x00e0, 0x03c0, 0x01e0, 0x0070, 0x0070, 0x1c70, 0x1ef0, 0x0fe0, 0x07c0, 0x0000 } },	// 3
	{ 0x41, { 0x0000, 0x0380, 0x07c0, 0x07c0, 0x07c0, 0x0ee0, 0x0ee0, 0x0ee0, 0x1c70, 0x1c70, 0x3ff0, 0x3ff8, 0x3838, 0x783c, 0x701c, 0x0000 } },	// A
	{ 0x42, { 0x0000, 0x3fe0, 0x3ff0, 0x3ff0, 0x3838, 0x3838, 0x3ff0, 0x3fe0, 0x3ff0, 0x3838, 0x3838, 0x3838, 0x3ff8, 0x3ff0, 0x3fe0, 0x0000 } },	// B
	{ 0x43, { 0x0000, 0x07e0, 0x0ff0, 0x1f78, 0x1c1c, 0x381c, 0x3800, 0x3800, 0x3800, 0x3800, 0x381c, 0x1c1c, 0x1e78, 0x0ff0, 0x07e0, 0x0000 } },	// C
	{ 0x52, { 0x0000, 0x3ff0, 0x3ff8, 0x3ffc, 0x383c, 0x381c, 0x3838, 0x3ff8, 0x3ff0, 0x3ff8, 0x3838, 0x3838, 0x3838, 0x3838, 0x383c, 0x0000 } },	// R
	{ 0x4f, { 0x0000, 0x07c0, 0x1ff0, 0x3ef8, 0x3838, 0x701c, 0x701c, 0x701c, 0x701c, 0x701c, 0x701c, 0x3838, 0x3ef8, 0x1ff0, 0x07c0, 0x0000 } },	// O
	{ 0x4d, { 0x0000, 0x7c3e, 0x7c3e, 0x7c3e, 0x7c3e, 0x7e7e, 0x7e7e, 0x766e, 0x766e, 0x766e, 0x77ee, 0x73ce, 0x73ce, 0x73ce, 0x73ce, 0x0000 } },	// M
	{ 0xb6, { 0x0000, 0x0e00, 0x0c00, 0x0c18, 0x1f98, 0xffdc, 0xfccc, 0x18ce, 0x18ce, 0x38c4, 0x30c0, 0x30c0, 0x71c0, 0xef80, 0x6780, 0x0000 } },	// ka
	{ 0xc5, { 0x0000, 0x0600, 0x0600, 0x0790, 0x7fbc, 0x3e1e, 0x0c64, 0x1c60, 0x1860, 0x3860, 0x73f0, 0x267c, 0x067c, 0x07e4, 0x03c0, 0x0000 } },	// na
};

static int status_drawn = -1;

static void status_putpixel(const SCRNSURF *surf, int x, int y, UINT16 col) {

	UINT8	*p;

	p = surf->ptr + (x * surf->xalign) + (y * surf->yalign);
	*(UINT16 *)p = col;
}

static void status_fillrect(const SCRNSURF *surf, int x, int y,
										int w, int h, UINT16 col) {

	int		i;
	int		j;

	for (j = 0; j < h; j++) {
		for (i = 0; i < w; i++) {
			status_putpixel(surf, x + i, y + j, col);
		}
	}
}

static void status_line(const SCRNSURF *surf, int x0, int y0,
										int x1, int y1, UINT16 col) {

	int		dx;
	int		dy;
	int		sx;
	int		sy;
	int		err;
	int		e2;

	dx = (x1 > x0) ? (x1 - x0) : (x0 - x1);
	dy = (y1 > y0) ? (y0 - y1) : (y1 - y0);
	sx = (x0 < x1) ? 1 : -1;
	sy = (y0 < y1) ? 1 : -1;
	err = dx + dy;
	while (1) {
		status_putpixel(surf, x0, y0, col);
		status_putpixel(surf, x0 + 1, y0, col);
		status_putpixel(surf, x0, y0 + 1, col);
		status_putpixel(surf, x0 + 1, y0 + 1, col);
		if ((x0 == x1) && (y0 == y1)) {
			break;
		}
		e2 = err * 2;
		if (e2 >= dy) {
			err += dy;
			x0 += sx;
		}
		if (e2 <= dx) {
			err += dx;
			y0 += sy;
		}
	}
}

static void status_box(const SCRNSURF *surf, int x, int y,
										UINT16 fill) {

	status_fillrect(surf, x, y, 66, 30, fill);
	status_fillrect(surf, x, y, 66, 2, STATUSRGB(170, 170, 170));
	status_fillrect(surf, x, y + 28, 66, 2, STATUSRGB(170, 170, 170));
	status_fillrect(surf, x, y, 2, 30, STATUSRGB(170, 170, 170));
	status_fillrect(surf, x + 64, y, 2, 30, STATUSRGB(170, 170, 170));
}

static void status_text(const SCRNSURF *surf, int cx, int cy,
										const char *str, UINT16 col) {

	int		len;
	int		totalw;
	int		x0;
	int		y0;
	int		i;
	int		g;
	int		x;
	int		y;
const STATUSGLYPH	*gl;

	len = 0;
	while (str[len]) {
		len++;
	}
	if (len == 0) {
		return;
	}
	totalw = 16 + ((len - 1) * 15);
	x0 = cx - (totalw / 2);
	y0 = cy - 8;
	for (i = 0; i < len; i++) {
		gl = NULL;
		for (g = 0; g < (int)NELEMENTS(statusglyphs); g++) {
			if (statusglyphs[g].code == (UINT8)str[i]) {
				gl = statusglyphs + g;
				break;
			}
		}
		if (gl == NULL) {
			continue;
		}
		for (y = 0; y < 16; y++) {
			for (x = 0; x < 16; x++) {
				if (gl->rows[y] & (0x8000 >> x)) {
					status_putpixel(surf, x0 + (i * 15) + x, y0 + y, col);
				}
			}
		}
	}
}

static int status_bandheight(void) {

	return (int)gx_dp.cyHeight - (int)scrnmng.posy - scrnmng.height;
}

static void status_draw(const SCRNSURF *surf) {

	int		state;
	int		band;
	int		boxty;
	int		ix;
	int		iy;
	UINT16	spkcol;

	if (scrnmng.rotate) {
		return;
	}
	band = status_bandheight();
	if (band < 32) {
		return;
	}
	state = (winkbd_is_charswitch() ? 1 : 0)
			| (np2oscfg.KANA_SW ? 2 : 0)
			| (np2oscfg.ROMAJI_SW ? 4 : 0)
			| (np2oscfg.MUTE_SW ? 8 : 0);
	if (state == status_drawn) {
		return;
	}
	status_drawn = state;
	boxty = scrnmng.height + ((band - 30) / 2);

	// band background
	status_fillrect(surf, 0, scrnmng.height, scrnmng.width, band,
											STATUSRGB(10, 10, 10));

	// box1: ABC / 123 (character switch layer)
	if (winkbd_is_charswitch()) {
		status_box(surf, 0, boxty, STATUSRGB(170, 170, 170));
		status_text(surf, 33, boxty + 15, "123", STATUSRGB(25, 25, 25));
	}
	else {
		status_box(surf, 0, boxty, STATUSRGB(42, 42, 42));
		status_text(surf, 33, boxty + 15, "ABC", STATUSRGB(235, 235, 235));
	}

	// box2: ROMA / kana (lit while kana locked)
	if (np2oscfg.KANA_SW) {
		status_box(surf, 74, boxty, STATUSRGB(170, 170, 170));
		status_text(surf, 74 + 33, boxty + 15,
				np2oscfg.ROMAJI_SW ? "ROMA" : "\xb6\xc5",
				STATUSRGB(25, 25, 25));
	}
	else {
		status_box(surf, 74, boxty, STATUSRGB(26, 26, 26));
		status_text(surf, 74 + 33, boxty + 15,
				np2oscfg.ROMAJI_SW ? "ROMA" : "\xb6\xc5",
				STATUSRGB(120, 120, 120));
	}

	// speaker mark at the right end of the game screen
	ix = scrnmng.width - 33;
	iy = boxty;
	spkcol = np2oscfg.MUTE_SW ? STATUSRGB(120, 120, 120)
							   : STATUSRGB(200, 200, 200);
	status_line(surf, ix + 5, iy + 12, ix + 12, iy + 12, spkcol);
	status_line(surf, ix + 12, iy + 12, ix + 20, iy + 5, spkcol);
	status_line(surf, ix + 20, iy + 5, ix + 20, iy + 26, spkcol);
	status_line(surf, ix + 20, iy + 26, ix + 12, iy + 18, spkcol);
	status_line(surf, ix + 12, iy + 18, ix + 5, iy + 18, spkcol);
	status_line(surf, ix + 5, iy + 18, ix + 5, iy + 12, spkcol);
	if (np2oscfg.MUTE_SW) {
		// small x next to the speaker (same gray as the speaker)
		status_line(surf, ix + 24, iy + 11, ix + 31, iy + 18,
											STATUSRGB(120, 120, 120));
		status_line(surf, ix + 31, iy + 11, ix + 24, iy + 18,
											STATUSRGB(120, 120, 120));
	}
	else {
		status_line(surf, ix + 22, iy + 10, ix + 27, iy + 15, spkcol);
		status_line(surf, ix + 27, iy + 15, ix + 22, iy + 20, spkcol);
		status_line(surf, ix + 25, iy + 7, ix + 31, iy + 15, spkcol);
		status_line(surf, ix + 31, iy + 15, ix + 25, iy + 23, spkcol);
	}
}

#endif	// defined(SUPPORT_BRAINSTATUS)


// ---- for wince

void scrnmng_enable(BOOL enable) {

	if (enable) {
		gx_disable &= ~2;
	}
	else {
		gx_disable |= 2;
	}
}

BOOL scrnmng_mousepos(LPARAM *lp) {

	UINT	x;
	UINT	y;

	if (!scrnmng.rotate) {
		x = LOWORD(*lp) - scrnmng.posx;
		y = HIWORD(*lp) - scrnmng.posy;
	}
	else {
		x = scrnmng.width - HIWORD(*lp) - 1 - scrnmng.posy;
		y = LOWORD(*lp) - scrnmng.posx;
	}
	if ((x >= (UINT)scrnmng.width) || (y >= (UINT)scrnmng.height)) {
		return(FAILURE);
	}
	*lp = (x & 0xffff) | ((y << 16) & 0xffff0000);
	return(SUCCESS);
}

BOOL scrnmng_statustap(LPARAM lp) {

#if defined(SUPPORT_BRAINSTATUS)
	UINT	x;
	UINT	y;
	int		band;

	if (scrnmng.rotate) {
		return(FAILURE);
	}
	band = status_bandheight();
	if (band < 32) {
		return(FAILURE);
	}
	x = LOWORD(lp) - scrnmng.posx;
	y = HIWORD(lp) - scrnmng.posy;
	if ((x >= (UINT)(scrnmng.width - 48)) && (x < (UINT)scrnmng.width) &&
		(y >= (UINT)scrnmng.height) && (y < (UINT)(scrnmng.height + band))) {
		return(SUCCESS);
	}
	return(FAILURE);
#else
	(void)lp;
	return(FAILURE);
#endif
}

void scrnmng_clear(BOOL logo) {

	void	*bmp;
	UINT8	*p;
	UINT8	*q;
	int		y;
	int		x;
	long	yalign;

	if (gx_disable) {
		return;
	}
	bmp = NULL;
	if (logo) {
		bmp = (void *)bmpdata_solvedata(nekop2_bmp);
	}
#if defined(SUPPORT_BRAINSTATUS)
	status_drawn = -1;
#endif
	p = (UINT8 *)GXBEGINDRAW();
	q = p;
	y = gx_dp.cyHeight;
	yalign = gx_dp.cbyPitch - (gx_dp.cbxPitch * gx_dp.cxWidth);
	do {
		x = gx_dp.cxWidth;
		do {
			*(UINT16 *)q = 0;
			q += gx_dp.cbxPitch;
		} while(--x);
		q += yalign;
	} while(--y);
	bmp16draw(bmp, p + scrnmng.start, scrnmng.width, scrnmng.height,
												scrnmng.xalign, scrnmng.yalign);	GXENDDRAW();
	if (bmp) {
		_MFREE(bmp);
	}
}

void scrnmng_keybinds(void) {

	short	tmp;

	if (scrnmng.rotate) {
		tmp = gx_keylist.vkLeft;
		gx_keylist.vkLeft = gx_keylist.vkDown;
		gx_keylist.vkDown = gx_keylist.vkRight;
		gx_keylist.vkRight = gx_keylist.vkUp;
		gx_keylist.vkUp = tmp;
	}
}


// ---- for menubase

BOOL scrnmng_entermenu(SCRNMENU *smenu) {

	VRAMHDL	vram;
#if defined(SUPPORT_SOFTKBD)
	CMNVRAM	kbdvram;
#endif

	if (smenu == NULL) {
		goto smem_err;
	}
	vram_destroy(scrnmng.vram);
	vram = vram_create(scrnmng.width, scrnmng.height, FALSE, 16);
	scrnmng.vram = vram;
	if (vram == NULL) {
		goto smem_err;
	}
	scrndraw_redraw();
#if defined(SUPPORT_SOFTKBD)
	kbdvram.ptr = vram->ptr + (vram->yalign * scrnmng.kbdposy);
	kbdvram.width = vram->width;
	kbdvram.height = scrnmng.kbdheight;
	kbdvram.xalign = vram->xalign;
	kbdvram.yalign = vram->yalign;
	kbdvram.bpp = vram->bpp;
	softkbd_paint(&kbdvram, palcnv, TRUE);
#endif
	smenu->width = scrnmng.width;
	smenu->height = scrnmng.height;
	smenu->bpp = 16;
	return(SUCCESS);

smem_err:
	return(FAILURE);
}

void scrnmng_leavemenu(void) {

	VRAM_RELEASE(scrnmng.vram);
}

void scrnmng_menudraw(const RECT_T *rct) {

	DRAWRECT	dr;
const UINT8		*p;
const UINT8		*q;
	UINT8		*r;
	UINT8		*a;
	int			salign;
	int			dalign;
	int			x;

	if ((gx_disable) || (menuvram == NULL)) {
		return;
	}
	if (calcdrawrect(&dr, menuvram, rct) != SUCCESS) {
		return;
	}
	p = scrnmng.vram->ptr + (dr.srcpos * 2);
	q = menuvram->ptr + (dr.srcpos * 2);
	r = (UINT8 *)GXBEGINDRAW() + dr.dstpos;
	a = menuvram->alpha + dr.srcpos;
	salign = menuvram->width;
	dalign = dr.yalign - (dr.width * dr.xalign);
	do {
		x = 0;
		do {
			if (a[x]) {
				if (a[x] & 2) {
					*(UINT16 *)r = *(UINT16 *)(q + x * 2);
				}
				else {
					a[x] = 0;
					*(UINT16 *)r = *(UINT16 *)(p + x * 2);
				}
			}
			r += dr.xalign;
		} while(++x < dr.width);
		p += salign * 2;
		q += salign * 2;
		r += dalign;
		a += salign;
	} while(--dr.height);
	GXENDDRAW();
}


// ----

#if defined(SUPPORT_SOFTKBD)
BOOL scrnmng_kbdpos(LPARAM *lp) {

	UINT	x;
	UINT	y;

	x = LOWORD(*lp);
	y = HIWORD(*lp) - scrnmng.kbdposy;
	*lp = (x & 0xffff) | ((y << 16) & 0xffff0000);
	return(SUCCESS);
}

BOOL scrnmng_ismenu(LPARAM lp) {

	if ((LOWORD(lp) < 32) && (HIWORD(lp) >= (scrnmng.height - 32))) {
		return(TRUE);
	}
	else {
		return(FALSE);
	}
}
#endif

