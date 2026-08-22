#include	"compiler.h"
#include	"np2.h"
#include	"mousemng.h"

#define LONG_PRESS_TIME_MS      400   /* 400ms長押しで右クリック */
#define DRAG_THRESHOLD          4     /* タップとみなす最大移動量(ドット) */
#define MAX_PULSE_PER_FRAME     120   /* 8bitオーバーフロー防止の安全値 */

static SINT16 accum_dx = 0;
static SINT16 accum_dy = 0;
static SINT16 last_x = 0;
static SINT16 last_y = 0;
static SINT16 start_x = 0;
static SINT16 start_y = 0;

static BYTE mouse_btn = 0;
static DWORD touch_start_time = 0;
static BOOL is_touching = FALSE;
static BOOL has_moved = FALSE;
static BOOL is_rclick_fired = FALSE;
static int click_release_counter = 0;

void mousemng_initialize(void) {

	accum_dx = 0;
	accum_dy = 0;
	last_x = 0;
	last_y = 0;
	start_x = 0;
	start_y = 0;
	mouse_btn = 0;
	is_touching = FALSE;
	has_moved = FALSE;
	is_rclick_fired = FALSE;
	click_release_counter = 0;
}

void mousemng_term(void) {
}

/* PC-98コア (mouseif.c) から毎フレーム呼ばれる */
BYTE mousemng_getstat(SINT16 *x, SINT16 *y, int clear) {

	/* 蓄積された移動量を 8bit制限(±120) 以内に収めて出力 */
	SINT16 out_x = accum_dx;
	SINT16 out_y = accum_dy;

	if (out_x > MAX_PULSE_PER_FRAME)  out_x = MAX_PULSE_PER_FRAME;
	if (out_x < -MAX_PULSE_PER_FRAME) out_x = -MAX_PULSE_PER_FRAME;

	if (out_y > MAX_PULSE_PER_FRAME)  out_y = MAX_PULSE_PER_FRAME;
	if (out_y < -MAX_PULSE_PER_FRAME) out_y = -MAX_PULSE_PER_FRAME;

	*x = out_x;
	*y = out_y;

	if (clear) {
		accum_dx -= out_x;
		accum_dy -= out_y;
	}

	/* 長押し判定（こすっていない状態で一定時間経過） */
	if (is_touching && !has_moved && !is_rclick_fired) {
		if ((GetTickCount() - touch_start_time) >= LONG_PRESS_TIME_MS) {
			mouse_btn |= MOUSE_RIGHTBUTTON;
			is_rclick_fired = TRUE;
		}
	}

	/* PC-98のActive-Low論理 (0xA0) に変換 */
	BYTE btn = 0xa0;
	if (mouse_btn & MOUSE_LEFTBUTTON) {
		btn &= ~0x80; /* 左クリック押下 */
	}
	if (mouse_btn & MOUSE_RIGHTBUTTON) {
		btn &= ~0x20; /* 右クリック押下 */
	}

	/* タップ（左クリック）の自動解放処理 */
	if (click_release_counter > 0) {
		click_release_counter--;
		if (click_release_counter == 0) {
			mouse_btn &= ~MOUSE_LEFTBUTTON;
		}
	}

	return btn;
}

/* 画面タッチ開始 */
void mousemng_touchdown(SINT16 target_x, SINT16 target_y) {

	start_x = target_x;
	start_y = target_y;
	last_x = target_x;
	last_y = target_y;

	touch_start_time = GetTickCount();
	is_touching = TRUE;
	has_moved = FALSE;
	is_rclick_fired = FALSE;
}

/* 画面をこすった（ドラッグ移動） */
void mousemng_touchmove(SINT16 target_x, SINT16 target_y) {

	if (!is_touching) return;

	SINT16 dx = target_x - last_x;
	SINT16 dy = target_y - last_y;

	last_x = target_x;
	last_y = target_y;

	/* 開始位置から一定以上動いたら「ドラッグ操作」と判定 */
	if (!has_moved) {
		if ((abs(target_x - start_x) > DRAG_THRESHOLD) ||
			(abs(target_y - start_y) > DRAG_THRESHOLD)) {
			has_moved = TRUE;
		}
	}

	/* 移動量を蓄積（カーソルを動かす） */
	accum_dx += dx;
	accum_dy += dy;
}

/* 画面から指を離した */
void mousemng_touchup(void) {

	if (!is_touching) return;

	if (is_rclick_fired) {
		/* 長押し完了後の離脱：右クリックを解放 */
		mouse_btn &= ~MOUSE_RIGHTBUTTON;
	}
	else if (!has_moved) {
		/* こすらずに短押しで離した：その場で左クリック発行 (2フレーム保持) */
		DWORD duration = GetTickCount() - touch_start_time;
		if (duration < LONG_PRESS_TIME_MS) {
			mouse_btn |= MOUSE_LEFTBUTTON;
			click_release_counter = 2;
		}
	}

	is_touching = FALSE;
	is_rclick_fired = FALSE;
	has_moved = FALSE;
}