/**
 * @file	history.cpp
 * @brief	FDD / HDD file history (Brain build)
 *
 * Keeps the last HISTORY_MAX files chosen in the file selector,
 * separately for FDD1, FDD2, SASI1 and SASI2. The history is
 * stored in "np2.hst" next to the executable and is written
 * immediately whenever it changes (the NP2 config file cannot
 * be used for this, because a disk selection alone does not
 * raise the flag that makes it be saved).
 *
 * File format: OEMCHAR text lines. A line "#<n>" starts the
 * section of kind <n>; the following lines are its file paths,
 * most recent first.
 */

#include	"compiler.h"
#include	"history.h"
#include	"np2.h"
#include	"dosio.h"


static	OEMCHAR	history[HISTORY_KINDS][HISTORY_MAX][MAX_PATH];
static	int		historycnt[HISTORY_KINDS];
static	int		history_loaded = 0;


static void history_getfilepath(OEMCHAR *path, int size) {

	file_cpyname(path, modulefile, size);
	file_cutname(path);
	file_catname(path, OEMTEXT("np2.hst"), size);
}

static void history_save(void) {

	OEMCHAR	path[MAX_PATH];
	OEMCHAR	line[16];
	FILEH	h;
	int		k;
	int		i;

	history_getfilepath(path, NELEMENTS(path));
	h = file_create(path);
	if (h == FILEH_INVALID) {
		return;
	}
	for (k = 0; k < HISTORY_KINDS; k++) {
		OEMSPRINTF(line, OEMTEXT("#%d\r\n"), k);
		file_write(h, line, OEMSTRLEN(line) * sizeof(OEMCHAR));
		for (i = 0; i < historycnt[k]; i++) {
			file_write(h, history[k][i],
						OEMSTRLEN(history[k][i]) * sizeof(OEMCHAR));
			file_write(h, OEMTEXT("\r\n"), 2 * sizeof(OEMCHAR));
		}
	}
	file_close(h);
}

void history_init(void) {

	OEMCHAR	path[MAX_PATH];
	static OEMCHAR	buf[HISTORY_KINDS * HISTORY_MAX * (MAX_PATH + 2) + 16];
	FILEH	h;
	UINT	size;
	UINT	pos;
	UINT	start;
	int		kind;
	int		i;

	if (history_loaded) {
		return;
	}
	history_loaded = 1;
	for (i = 0; i < HISTORY_KINDS; i++) {
		historycnt[i] = 0;
	}
	history_getfilepath(path, NELEMENTS(path));
	h = file_open_rb(path);
	if (h == FILEH_INVALID) {
		return;
	}
	size = file_getsize(h);
	if (size > (sizeof(buf) - sizeof(OEMCHAR))) {
		size = sizeof(buf) - sizeof(OEMCHAR);
	}
	size = file_read(h, buf, size);
	file_close(h);
	buf[size / sizeof(OEMCHAR)] = '\0';

	kind = -1;
	pos = 0;
	while (buf[pos]) {
		start = pos;
		while ((buf[pos]) && (buf[pos] != '\r') && (buf[pos] != '\n')) {
			pos++;
		}
		if (pos > start) {
			if (buf[start] == '#') {
				kind = buf[start + 1] - '0';
				if ((kind < 0) || (kind >= HISTORY_KINDS)) {
					kind = -1;
				}
			}
			else if ((kind >= 0) && (historycnt[kind] < HISTORY_MAX)) {
				OEMCHAR		*dst;
				UINT		len;

				dst = history[kind][historycnt[kind]];
				len = pos - start;
				if (len > (MAX_PATH - 1)) {
					len = MAX_PATH - 1;
				}
				for (i = 0; i < (int)len; i++) {
					dst[i] = buf[start + i];
				}
				dst[len] = '\0';
				historycnt[kind]++;
			}
		}
		while ((buf[pos] == '\r') || (buf[pos] == '\n')) {
			pos++;
		}
	}
}

int history_count(int kind) {

	if ((kind < 0) || (kind >= HISTORY_KINDS)) {
		return(0);
	}
	return(historycnt[kind]);
}

const OEMCHAR *history_get(int kind, int idx) {

	if ((kind < 0) || (kind >= HISTORY_KINDS)) {
		return(NULL);
	}
	if ((idx < 0) || (idx >= historycnt[kind])) {
		return(NULL);
	}
	return(history[kind][idx]);
}

void history_record(int kind, const OEMCHAR *path) {

	int		pos;
	int		i;
	int		n;

	if ((kind < 0) || (kind >= HISTORY_KINDS)) {
		return;
	}
	if ((path == NULL) || (path[0] == '\0')) {
		return;
	}
	history_init();
	pos = -1;
	for (i = 0; i < historycnt[kind]; i++) {
		if (file_cmpname(history[kind][i], path) == 0) {
			pos = i;
			break;
		}
	}
	if (pos == 0) {
		return;
	}
	if (pos > 0) {
		for (i = pos; i < (historycnt[kind] - 1); i++) {
			file_cpyname(history[kind][i], history[kind][i + 1],
												MAX_PATH);
		}
		historycnt[kind]--;
	}
	n = historycnt[kind];
	if (n >= HISTORY_MAX) {
		n = HISTORY_MAX - 1;
	}
	for (i = n; i > 0; i--) {
		file_cpyname(history[kind][i], history[kind][i - 1], MAX_PATH);
	}
	file_cpyname(history[kind][0], path, MAX_PATH);
	if (historycnt[kind] < HISTORY_MAX) {
		historycnt[kind]++;
	}
	history_save();
}

void history_remove(int kind, int idx) {

	int		i;

	if ((kind < 0) || (kind >= HISTORY_KINDS)) {
		return;
	}
	if ((idx < 0) || (idx >= historycnt[kind])) {
		return;
	}
	for (i = idx; i < (historycnt[kind] - 1); i++) {
		file_cpyname(history[kind][i], history[kind][i + 1], MAX_PATH);
	}
	historycnt[kind]--;
	history_save();
}
