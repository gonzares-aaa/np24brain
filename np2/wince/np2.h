/*
 * The Brain build (np2sig3, 800x480) is identified by the combination
 * of defines it already has: GX frame buffer, VGA size and no
 * software keyboard (the PocketPC VGA build has SUPPORT_SOFTKBD).
 * No extra project define is added for the status display / history.
 */
#if defined(GX_DLL) && defined(SIZE_VGA) && !defined(SUPPORT_SOFTKBD)
#define	SUPPORT_BRAINSTATUS
#endif

typedef struct {
	UINT8	NOWAIT;
	UINT8	DRAW_SKIP;
	UINT8	F12KEY;
	UINT8	resume;

#if !defined(GX_DLL)
	int		winx;
	int		winy;
#endif
#if defined(WIN32_PLATFORM_PSPC)
	UINT8	bindcur;
	UINT8	bindbtn;
#endif

	UINT8	jastsnd;
	BYTE	MOUSE_SW;		/* マウス機能ON/OFFフラグ */
	BYTE	MUTE_SW;		/* Mute機能ON/OFFフラグ */
	BYTE	ROMAJI_SW;		/* ローマ字入力ON/OFFフラグ */
	BYTE	KANA_SW;		/* カナ入力モードON/OFFフラグ */
#if defined(SUPPORT_BRAINSTATUS)
	BYTE	CURSOR_SW;		/* cursor keys: 0 = tenkey, 1 = cursor */
#endif
} NP2OSCFG;


#if defined(SIZE_QVGA)
#if defined(SUPPORT_SOFTKBD)
enum {
	FULLSCREEN_WIDTH	= 320,
	FULLSCREEN_HEIGHT	= 240
};
#else
enum {
	FULLSCREEN_WIDTH	= 320,
	FULLSCREEN_HEIGHT	= 200
};
#endif
#else
#if defined(SUPPORT_SOFTKBD)
enum {
	FULLSCREEN_WIDTH	= 640,
	FULLSCREEN_HEIGHT	= 480
};
#else
enum {
	FULLSCREEN_WIDTH	= 640,
	FULLSCREEN_HEIGHT	= 400
};
#endif
#endif

enum {
	WM_NP2CMD			= (WM_USER + 200)
};

enum {
	NP2CMD_EXIT			= 0,
	NP2CMD_RESET		= 1,
	NP2CMD_EXIT2		= 0x0100,
	NP2CMD_DUMMY		= 0xffff
};


#ifdef __cplusplus
extern "C" {
#endif
extern	NP2OSCFG	np2oscfg;
#ifdef __cplusplus
}
#endif
extern	HWND		hWndMain;
extern	HINSTANCE	hInst;
extern	HINSTANCE	hPrev;
extern	OEMCHAR		modulefile[MAX_PATH];

