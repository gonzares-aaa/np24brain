#ifndef _MOUSEMNG_H_
#define _MOUSEMNG_H_

#ifdef __cplusplus
extern "C" {
#endif

enum {
	MOUSE_LEFTBUTTON	= 0x01,
	MOUSE_RIGHTBUTTON	= 0x02
};

void mousemng_initialize(void);
void mousemng_term(void);
BYTE mousemng_getstat(SINT16 *x, SINT16 *y, int clear);
void mousemng_touchdown(SINT16 target_x, SINT16 target_y);
void mousemng_touchmove(SINT16 target_x, SINT16 target_y);
void mousemng_touchup(void);

#ifdef __cplusplus
}
#endif

#endif