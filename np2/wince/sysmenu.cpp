#include	"compiler.h"
#include	"strres.h"
#include	"np2.h"
#include	"fontmng.h"
#include	"scrnmng.h"
#include	"sysmng.h"
#include	"taskmng.h"
#include	"winkbd.h"
#include	"pccore.h"
#include	"iocore.h"
#include	"pc9861k.h"
#include	"mpu98ii.h"
#include	"sound.h"
#include	"beep.h"
#include	"diskdrv.h"
#include	"keystat.h"
#include	"vramhdl.h"
#include	"menudlg.h"
#include	"menuicon.h"
#include	"menusys.h"
#include	"sysmenu.h"
#include	"filesel.h"
#include	"dosio.h"
#include	"scrndraw.h"
#include	"history.h"
#include	"menumbox.h"
#include	"dlgcfg.h"
#include	"dlgscr.h"
#include	"dlgabout.h"
#include	"menustr.h"
#include	"sysmenu.res"
#include	"sysmenu.str"
#include	"quicksave.h"
#include	"mousemng.h"
#include	"romaji.h"

DWORD mute_before_vol;	// Volume before mute

extern void winkbd_set_romajimode(bool);

#if defined(SUPPORT_BRAINSTATUS)
// Brain: release every key code the navigation cluster can
// produce, so switching Cursor/Tenkey never leaves a key held.
static const UINT8 curkeycodes[] = {
	0x43, 0x4b, 0x46, 0x48, 0x44, 0x4c, 0x42, 0x4a,	// tenkey
	0x3a, 0x3d, 0x3b, 0x3c, 0x35, 0x36, 0x3e, 0x3f};	// cursor etc.

static void curkey_release(void) {

	UINT	i;

	for (i = 0; i < NELEMENTS(curkeycodes); i++) {
		keystat_forcerelease(curkeycodes[i]);
	}
}
#endif

void sysmenu_togglemute(void) {

	if (!np2oscfg.MUTE_SW) {	// Mute it because it is not muted
		waveOutGetVolume(NULL, &mute_before_vol);	// Save volume value before mute
		waveOutSetVolume(NULL, 0);					// Set volume to 0
	} else {	// Restore the value before muting
		if (mute_before_vol != 0) {
			waveOutSetVolume(NULL, mute_before_vol);	// Set to the saved volume value
		}
	}
	np2oscfg.MUTE_SW ^= 1;
	sysmng_update(SYS_UPDATEOSCFG);
#if defined(SUPPORT_BRAINSTATUS)
	scrndraw_redraw();
#endif	// defined(SUPPORT_BRAINSTATUS)
}

#if defined(SUPPORT_BRAINSTATUS)
static void history_select(int kind, int idx) {

	const OEMCHAR	*path;

	path = history_get(kind, idx);
	if (path == NULL) {
		return;
	}
	if (file_attr(path) == -1) {
		menumbox(OEMTEXT("File not found."), OEMTEXT("History"),
												MBOX_OK | MBOX_ICONEXCLAME);
		history_remove(kind, idx);
		return;
	}
	if (kind < HISTORY_SASI1) {
		diskdrv_setfdd((REG8)kind, path, 0);
	}
	else {
		diskdrv_setsxsi((REG8)(kind - HISTORY_SASI1), path);
	}
}
#endif	// defined(SUPPORT_BRAINSTATUS)

static void sys_cmd(MENUID id) {

	UINT	update;

	update = 0;
	switch(id) {
		case MID_RESET:
			pccore_cfgupdate();
			pccore_reset();
			break;

		case MID_MUTE:	// Mute processing
			sysmenu_togglemute();
			break;

		case MID_ROMAJI:	// Romaji input
			np2oscfg.ROMAJI_SW ^= 1;
			update |= SYS_UPDATEOSCFG;
			winkbd_set_romajimode((np2oscfg.ROMAJI_SW & 1));
#if defined(SUPPORT_BRAINSTATUS)
			scrndraw_redraw();
#endif	// defined(SUPPORT_BRAINSTATUS)
		break;

#if defined(SUPPORT_BRAINSTATUS)
		case MID_FDD1HIST_1: case MID_FDD1HIST_2: case MID_FDD1HIST_3:
		case MID_FDD1HIST_4: case MID_FDD1HIST_5:
			history_select(HISTORY_FDD1, id - MID_FDD1HIST_1);
			break;

		case MID_FDD2HIST_1: case MID_FDD2HIST_2: case MID_FDD2HIST_3:
		case MID_FDD2HIST_4: case MID_FDD2HIST_5:
			history_select(HISTORY_FDD2, id - MID_FDD2HIST_1);
			break;

		case MID_SASI1HIST_1: case MID_SASI1HIST_2: case MID_SASI1HIST_3:
		case MID_SASI1HIST_4: case MID_SASI1HIST_5:
			history_select(HISTORY_SASI1, id - MID_SASI1HIST_1);
			break;

		case MID_SASI2HIST_1: case MID_SASI2HIST_2: case MID_SASI2HIST_3:
		case MID_SASI2HIST_4: case MID_SASI2HIST_5:
			history_select(HISTORY_SASI2, id - MID_SASI2HIST_1);
			break;
#endif	// defined(SUPPORT_BRAINSTATUS)

		case MID_CONFIG:
			menudlg_create(DLGCFG_WIDTH, DLGCFG_HEIGHT, mstr_cfg, dlgcfg_cmd);
			break;

		case MID_FDD1OPEN:
			filesel_fdd(0);
			break;

		case MID_FDD1EJECT:
			diskdrv_setfdd(0, NULL, 0);
			break;

		case MID_FDD2OPEN:
			filesel_fdd(1);
			break;

		case MID_FDD2EJECT:
			diskdrv_setfdd(1, NULL, 0);
			break;

		case MID_SASI1OPEN:
			filesel_hdd(0x00);
			break;

		case MID_SASI1EJECT:
			diskdrv_setsxsi(0x00, NULL);
			break;

		case MID_SASI2OPEN:
			filesel_hdd(0x01);
			break;

		case MID_SASI2EJECT:
			diskdrv_setsxsi(0x01, NULL);
			break;
#if defined(SUPPORT_SCSI)
		case MID_SCSI0OPEN:
			filesel_hdd(0x20);
			break;

		case MID_SCSI0EJECT:
			diskdrv_setsxsi(0x20, NULL);
			break;

		case MID_SCSI1OPEN:
			filesel_hdd(0x21);
			break;

		case MID_SCSI1EJECT:
			diskdrv_setsxsi(0x21, NULL);
			break;

		case MID_SCSI2OPEN:
			filesel_hdd(0x22);
			break;

		case MID_SCSI2EJECT:
			diskdrv_setsxsi(0x22, NULL);
			break;

		case MID_SCSI3OPEN:
			filesel_hdd(0x23);
			break;

		case MID_SCSI3EJECT:
			diskdrv_setsxsi(0x23, NULL);
			break;
#endif
		case MID_DISPSYNC:
			np2cfg.DISPSYNC ^= 1;
			update |= SYS_UPDATECFG;
			break;

		case MID_RASTER:
			np2cfg.RASTER ^= 1;
			update |= SYS_UPDATECFG;
			break;

		case MID_NOWAIT:
			np2oscfg.NOWAIT ^= 1;
			update |= SYS_UPDATECFG;
			break;

		case MID_AUTOFPS:
			np2oscfg.DRAW_SKIP = 0;
			update |= SYS_UPDATECFG;
			break;

		case MID_60FPS:
			np2oscfg.DRAW_SKIP = 1;
			update |= SYS_UPDATECFG;
			break;

		case MID_30FPS:
			np2oscfg.DRAW_SKIP = 2;
			update |= SYS_UPDATECFG;
			break;

		case MID_20FPS:
			np2oscfg.DRAW_SKIP = 3;
			update |= SYS_UPDATECFG;
			break;

		case MID_15FPS:
			np2oscfg.DRAW_SKIP = 4;
			update |= SYS_UPDATECFG;
			break;

		case MID_SCREENOPT:
			menudlg_create(DLGSCR_WIDTH, DLGSCR_HEIGHT,
													mstr_scropt, dlgscr_cmd);
			break;

#if defined(WIN32_PLATFORM_PSPC)
		case MID_CURDEF:
			winkbd_bindcur(0);
			np2oscfg.bindcur = 0;
			update |= SYS_UPDATEOSCFG;
			break;

		case MID_CUR1:
			winkbd_bindcur(1);
			np2oscfg.bindcur = 1;
			update |= SYS_UPDATEOSCFG;
			break;

		case MID_CUR2:
			winkbd_bindcur(2);
			np2oscfg.bindcur = 2;
			update |= SYS_UPDATEOSCFG;
			break;

		case MID_BTNDEF:
			winkbd_bindbtn(0);
			np2oscfg.bindbtn = 0;
			update |= SYS_UPDATEOSCFG;
			break;

		case MID_BTN1:
			winkbd_bindbtn(1);
			np2oscfg.bindbtn = 1;
			update |= SYS_UPDATEOSCFG;
			break;

		case MID_BTN2:
			winkbd_bindbtn(2);
			np2oscfg.bindbtn = 2;
			update |= SYS_UPDATEOSCFG;
			break;
#endif

		case MID_MOUSE:
			np2oscfg.MOUSE_SW ^= 1;
			update |= SYS_UPDATEOSCFG;
			break;

		case MID_KEY:
			np2cfg.KEY_MODE = 0;
			keystat_resetjoykey();
			update |= SYS_UPDATECFG;
			break;

#if defined(SUPPORT_BRAINSTATUS)
		case MID_CKCURSOR:
			np2oscfg.CURSOR_SW = 1;
			curkey_release();
			update |= SYS_UPDATEOSCFG;
			break;

		case MID_CKTENKEY:
			np2oscfg.CURSOR_SW = 0;
			curkey_release();
			update |= SYS_UPDATEOSCFG;
			break;
#endif

		case MID_JOY1:
			np2cfg.KEY_MODE = 1;
			keystat_resetjoykey();
			update |= SYS_UPDATECFG;
			break;

		case MID_JOY2:
			np2cfg.KEY_MODE = 2;
			keystat_resetjoykey();
			update |= SYS_UPDATECFG;
			break;

		case MID_MOUSEKEY:
			np2cfg.KEY_MODE = 3;
			keystat_resetjoykey();
			update |= SYS_UPDATECFG;
			break;

		case MID_XSHIFT:
			np2cfg.XSHIFT ^= 1;
			keystat_forcerelease(0x70);
			update |= SYS_UPDATECFG;
			break;

		case MID_XCTRL:
			np2cfg.XSHIFT ^= 2;
			keystat_forcerelease(0x74);
			update |= SYS_UPDATECFG;
			break;

		case MID_XGRPH:
			np2cfg.XSHIFT ^= 4;
			keystat_forcerelease(0x73);
			update |= SYS_UPDATECFG;
			break;

		case MID_F12MOUSE:
			np2oscfg.F12KEY = 0;
			winkbd_resetf12();
			update |= SYS_UPDATEOSCFG;
			break;

		case MID_F12COPY:
			np2oscfg.F12KEY = 1;
			winkbd_resetf12();
			update |= SYS_UPDATEOSCFG;
			break;

		case MID_F12STOP:
			np2oscfg.F12KEY = 2;
			winkbd_resetf12();
			update |= SYS_UPDATEOSCFG;
			break;

		case MID_F12EQU:
			np2oscfg.F12KEY = 3;
			winkbd_resetf12();
			update |= SYS_UPDATEOSCFG;
			break;

		case MID_F12COMMA:
			np2oscfg.F12KEY = 4;
			winkbd_resetf12();
			update |= SYS_UPDATEOSCFG;
			break;

		case MID_BEEPOFF:
			np2cfg.BEEP_VOL = 0;
			beep_setvol(0);
			update |= SYS_UPDATECFG;
			break;

		case MID_BEEPLOW:
			np2cfg.BEEP_VOL = 1;
			beep_setvol(1);
			update |= SYS_UPDATECFG;
			break;

		case MID_BEEPMID:
			np2cfg.BEEP_VOL = 2;
			beep_setvol(2);
			update |= SYS_UPDATECFG;
			break;

		case MID_BEEPHIGH:
			np2cfg.BEEP_VOL = 3;
			beep_setvol(3);
			update |= SYS_UPDATECFG;
			break;

		case MID_NOSOUND:
			np2cfg.SOUND_SW = 0x00;
			update |= SYS_UPDATECFG;
			break;

		case MID_PC9801_14:
			np2cfg.SOUND_SW = 0x01;
			update |= SYS_UPDATECFG;
			break;

		case MID_PC9801_26K:
			np2cfg.SOUND_SW = 0x02;
			update |= SYS_UPDATECFG;
			break;

		case MID_PC9801_86:
			np2cfg.SOUND_SW = 0x04;
			update |= SYS_UPDATECFG;
			break;

		case MID_PC9801_26_86:
			np2cfg.SOUND_SW = 0x06;
			update |= SYS_UPDATECFG;
			break;

		case MID_PC9801_86_CB:
			np2cfg.SOUND_SW = 0x14;
			update |= SYS_UPDATECFG;
			break;

		case MID_PC9801_118:
			np2cfg.SOUND_SW = 0x08;
			update |= SYS_UPDATECFG;
			break;

		case MID_SPEAKBOARD:
			np2cfg.SOUND_SW = 0x20;
			update |= SYS_UPDATECFG;
			break;

		case MID_SPARKBOARD:
			np2cfg.SOUND_SW = 0x40;
			update |= SYS_UPDATECFG;
			break;

		case MID_AMD98:
			np2cfg.SOUND_SW = 0x80;
			update |= SYS_UPDATECFG;
			break;

		case MID_JASTSND:
			np2oscfg.jastsnd ^= 1;
			update |= SYS_UPDATEOSCFG;
			break;

		case MID_SEEKSND:
			np2cfg.MOTOR ^= 1;
			update |= SYS_UPDATECFG;
			break;
#if 0
		case IDM_SNDOPT:
			winuienter();
			dialog_sndopt(hWnd);
			winuileave();
			break;
#endif
		case MID_MEM640:
			np2cfg.EXTMEM = 0;
			update |= SYS_UPDATECFG;
			break;

		case MID_MEM16:
			np2cfg.EXTMEM = 1;
			update |= SYS_UPDATECFG;
			break;

		case MID_MEM36:
			np2cfg.EXTMEM = 3;
			update |= SYS_UPDATECFG;
			break;

		case MID_MEM76:
			np2cfg.EXTMEM = 7;
			update |= SYS_UPDATECFG;
			break;
#if 0
		case IDM_MOUSE:
			mousemng_toggle(MOUSEPROC_SYSTEM);
			xmenu_setmouse(np2oscfg.MOUSE_SW ^ 1);
			update |= SYS_UPDATECFG;
			break;

		case IDM_SERIAL1:
			winuienter();
			dialog_serial(hWnd);
			winuileave();
			break;

		case IDM_MPUPC98:
			winuienter();
			DialogBox(hInst, MAKEINTRESOURCE(IDD_MPUPC98),
									hWnd, (DLGPROC)MidiDialogProc);
			winuileave();
			break;
#endif
		case MID_MIDIPANIC:
			rs232c_midipanic();
			mpu98ii_midipanic();
			pc9861k_midipanic();
			break;
#if 0
		case IDM_BMPSAVE:
			winuienter();
			dialog_writebmp(hWnd);
			winuileave();
			break;

		case IDM_S98LOGGING:
			winuienter();
			dialog_s98(hWnd);
			winuileave();
			break;

		case IDM_DISPCLOCK:
			xmenu_setdispclk(np2oscfg.DISPCLK ^ 1);
			update |= SYS_UPDATECFG;
			break;

		case IDM_DISPFRAME:
			xmenu_setdispclk(np2oscfg.DISPCLK ^ 2);
			update |= SYS_UPDATECFG;
			break;

		case IDM_CALENDAR:
			winuienter();
			DialogBox(hInst, MAKEINTRESOURCE(IDD_CALENDAR),
									hWnd, (DLGPROC)ClndDialogProc);
			winuileave();
			break;

		case IDM_ALTENTER:
			xmenu_setshortcut(np2oscfg.shortcut ^ 1);
			update |= SYS_UPDATECFG;
			break;

		case IDM_ALTF4:
			xmenu_setshortcut(np2oscfg.shortcut ^ 2);
			update |= SYS_UPDATECFG;
			break;
#endif
		case MID_JOYX:
			np2cfg.BTN_MODE ^= 1;
			update |= SYS_UPDATECFG;
			break;

		case MID_RAPID:
			np2cfg.BTN_RAPID ^= 1;
			update |= SYS_UPDATECFG;
			break;

		case MID_MSRAPID:
			np2cfg.MOUSERAPID ^= 1;
			update |= SYS_UPDATECFG;
			break;

		case MID_ABOUT:
			menudlg_create(DLGABOUT_WIDTH, DLGABOUT_HEIGHT,
													mstr_about, dlgabout_cmd);
			break;

		// --- Quick Save 処理 ---
		case MID_QUICKSAVE_1: case MID_QUICKSAVE_2: case MID_QUICKSAVE_3:
		case MID_QUICKSAVE_4: case MID_QUICKSAVE_5: case MID_QUICKSAVE_6:
		case MID_QUICKSAVE_7: case MID_QUICKSAVE_8: case MID_QUICKSAVE_9:
		case MID_QUICKSAVE_10: 
			quicksave_do_save_with_dialog(id - MID_QUICKSAVE_1, NULL);
			break;

		// --- Quick Load 処理 ---
		case MID_QUICKLOAD_1: case MID_QUICKLOAD_2: case MID_QUICKLOAD_3:
		case MID_QUICKLOAD_4: case MID_QUICKLOAD_5: case MID_QUICKLOAD_6:
		case MID_QUICKLOAD_7: case MID_QUICKLOAD_8: case MID_QUICKLOAD_9:
		case MID_QUICKLOAD_10:
			if (quicksave_do_load_with_dialog(id - MID_QUICKLOAD_1, NULL)) {
				update |= SYS_UPDATECFG | SYS_UPDATEOSCFG;

				/* 1. PC-98側のキー押下状態を解放 */
				keystat_allrelease();

				/* 2. ローマ字変換途中のバッファをクリア */
				romaji_init();

				/* 3. マウスのドラッグ蓄積値をリセット */
				mousemng_initialize();

				/* 4. 復元された ROMAJI_SW / KANA_SW に合わせてキーマップとカナ状態を再同期 */
				winkbd_set_romajimode((np2oscfg.ROMAJI_SW & 1));

				/* 5. 復元された MUTE_SW に合わせて音量を同期 */
				if (np2oscfg.MUTE_SW) {
					waveOutSetVolume(NULL, 0);
				} else if (mute_before_vol != 0) {
					waveOutSetVolume(NULL, mute_before_vol);
				}
			}
			break;
			
#if defined(MENU_TASKMINIMIZE)
		case SID_MINIMIZE:
			taskmng_minimize();
			break;
#endif
		case MID_EXIT:
		case SID_CLOSE:
			taskmng_exit();
			break;
	}
	sysmng_update(update);
}


// ----

BOOL sysmenu_create(void) {

	if (menubase_create() != SUCCESS) {
		goto smcre_err;
	}
#if defined(SUPPORT_BRAINSTATUS)
	history_init();
#endif	// defined(SUPPORT_BRAINSTATUS)
	menuicon_regist(MICON_NP2, &np2icon);
	if (menusys_create(s_main, sys_cmd, MICON_NP2, str_np2)) {
		goto smcre_err;
	}

	// Mute
	waveOutGetVolume(NULL, &mute_before_vol);	// Mute前のボリューム値を退避
	if (np2oscfg.MUTE_SW) {
		waveOutSetVolume(NULL, 0);					// ボリュームを0にする
	}

	winkbd_set_romajimode((np2oscfg.ROMAJI_SW & 1));

#if defined(SUPPORT_SOFTKBD)
	menusys_setstyle(MENUSTYLE_BOTTOM);
#endif
	return(SUCCESS);

smcre_err:
	return(FAILURE);
}

void sysmenu_destroy(void) {

	menubase_close();
	menubase_destroy();
	menusys_destroy();
}

BOOL sysmenu_menuopen(UINT menutype, int x, int y) {

	BYTE	b;

	menusys_setcheck(MID_MUTE, (np2oscfg.MUTE_SW & 1));
	menusys_setcheck(MID_ROMAJI, (np2oscfg.ROMAJI_SW & 1));
#if defined(SUPPORT_BRAINSTATUS)
	{
		int		k;
		int		i;
		MENUID	base;

		for (k = 0; k < HISTORY_KINDS; k++) {
			base = (MENUID)((k == HISTORY_FDD1) ? MID_FDD1HIST_1
					: (k == HISTORY_FDD2) ? MID_FDD2HIST_1
					: (k == HISTORY_SASI1) ? MID_SASI1HIST_1
					: MID_SASI2HIST_1);
			for (i = 0; i < HISTORY_MAX; i++) {
				if (i < history_count(k)) {
					menusys_settext((MENUID)(base + i),
							file_getname(history_get(k, i)));
					menusys_sethide((MENUID)(base + i), 0);
				}
				else {
					menusys_sethide((MENUID)(base + i), 1);
				}
			}
		}
	}
#endif	// defined(SUPPORT_BRAINSTATUS)

	menusys_setcheck(MID_DISPSYNC, (np2cfg.DISPSYNC & 1));
	menusys_setcheck(MID_RASTER, (np2cfg.RASTER & 1));
	menusys_setcheck(MID_NOWAIT, (np2oscfg.NOWAIT & 1));
	b = np2oscfg.DRAW_SKIP;
	menusys_setcheck(MID_AUTOFPS, (b == 0));
	menusys_setcheck(MID_60FPS, (b == 1));
	menusys_setcheck(MID_30FPS, (b == 2));
	menusys_setcheck(MID_20FPS, (b == 3));
	menusys_setcheck(MID_15FPS, (b == 4));
#if defined(WIN32_PLATFORM_PSPC)
	b = np2oscfg.bindcur;
	menusys_setcheck(MID_CURDEF, (b == 0));
	menusys_setcheck(MID_CUR1, (b == 1));
	menusys_setcheck(MID_CUR2, (b == 2));
	b = np2oscfg.bindbtn;
	menusys_setcheck(MID_BTNDEF, (b == 0));
	menusys_setcheck(MID_BTN1, (b == 1));
	menusys_setcheck(MID_BTN2, (b == 2));
#endif

	/* マウス機能ON/OFFのグレーアウトを解除し、ON/OFF状態をチェックに反映 */
	menusys_setenable(MID_MOUSE, TRUE);
	menusys_setcheck(MID_MOUSE, (np2oscfg.MOUSE_SW & 1));
	
	b = np2cfg.KEY_MODE;
	menusys_setcheck(MID_KEY, (b == 0));
	menusys_setcheck(MID_JOY1, (b == 1));
	menusys_setcheck(MID_JOY2, (b == 2));
	menusys_setcheck(MID_MOUSEKEY, (b == 3));
#if defined(SUPPORT_BRAINSTATUS)
	menusys_setcheck(MID_CKCURSOR, (np2oscfg.CURSOR_SW != 0));
	menusys_setcheck(MID_CKTENKEY, (np2oscfg.CURSOR_SW == 0));
#endif
	b = np2cfg.XSHIFT;
	menusys_setcheck(MID_XSHIFT, (b & 1));
	menusys_setcheck(MID_XCTRL, (b & 2));
	menusys_setcheck(MID_XGRPH, (b & 4));
	b = np2oscfg.F12KEY;
	menusys_setcheck(MID_F12MOUSE, (b == 0));
	menusys_setcheck(MID_F12COPY, (b == 1));
	menusys_setcheck(MID_F12STOP, (b == 2));
	menusys_setcheck(MID_F12EQU, (b == 3));
	menusys_setcheck(MID_F12COMMA, (b == 4));
	b = np2cfg.BEEP_VOL & 3;
	menusys_setcheck(MID_BEEPOFF, (b == 0));
	menusys_setcheck(MID_BEEPLOW, (b == 1));
	menusys_setcheck(MID_BEEPMID, (b == 2));
	menusys_setcheck(MID_BEEPHIGH, (b == 3));
	b = np2cfg.SOUND_SW;
	menusys_setcheck(MID_NOSOUND, (b == 0x00));
	menusys_setcheck(MID_PC9801_14, (b == 0x01));
	menusys_setcheck(MID_PC9801_26K, (b == 0x02));
	menusys_setcheck(MID_PC9801_86, (b == 0x04));
	menusys_setcheck(MID_PC9801_26_86, (b == 0x06));
	menusys_setcheck(MID_PC9801_86_CB, (b == 0x14));
	menusys_setcheck(MID_PC9801_118, (b == 0x08));
	menusys_setcheck(MID_SPEAKBOARD, (b == 0x20));
	menusys_setcheck(MID_SPARKBOARD, (b == 0x40));
	menusys_setcheck(MID_AMD98, (b == 0x80));
	menusys_setcheck(MID_JASTSND, (np2oscfg.jastsnd & 1));
	menusys_setcheck(MID_SEEKSND, (np2cfg.MOTOR & 1));
	b = np2cfg.EXTMEM;
	menusys_setcheck(MID_MEM640, (b == 0));
	menusys_setcheck(MID_MEM16, (b == 1));
	menusys_setcheck(MID_MEM36, (b == 3));
	menusys_setcheck(MID_MEM76, (b == 7));
	menusys_setcheck(MID_JOYX, (np2cfg.BTN_MODE & 1));
	menusys_setcheck(MID_RAPID, (np2cfg.BTN_RAPID & 1));
	menusys_setcheck(MID_MSRAPID, (np2cfg.MOUSERAPID & 1));
	return(menusys_open(x, y));
}

// Switch between normal keyboard and mouse key mode
//   type = 0 : Normal
//   type = 3 : Mouse key
void keymode_change(int type) {
	if (type == 0 || type == 3) {
		np2cfg.KEY_MODE = type;
		keystat_resetjoykey();
	}
}
