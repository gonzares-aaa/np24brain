/**
 * @file	history.h
 * @brief	Interface of the FDD / HDD file history (Brain build)
 */

#pragma once

#ifdef __cplusplus
extern "C" {
#endif

enum {
	HISTORY_FDD1	= 0,
	HISTORY_FDD2	= 1,
	HISTORY_SASI1	= 2,
	HISTORY_SASI2	= 3,
	HISTORY_KINDS	= 4,
	HISTORY_MAX		= 5
};

void history_init(void);
void history_record(int kind, const OEMCHAR *path);
void history_remove(int kind, int idx);
int history_count(int kind);
const OEMCHAR *history_get(int kind, int idx);

#ifdef __cplusplus
}
#endif
