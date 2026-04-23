#ifndef QUICKSAVE_H
#define QUICKSAVE_H

#include <windows.h>
#include "compiler.h"
#include "statsave.h"

#ifdef __cplusplus
extern "C" {
#endif

// クイックセーブ/ロード関数
int quicksave_save(int slot);
int quicksave_load(int slot);
int quicksave_is_available(int slot);

// UI呼び出し用（ダイアログ・残像消去付き）
bool quicksave_do_save_with_dialog(int slot, HWND hWnd);
bool quicksave_do_load_with_dialog(int slot, HWND hWnd);

#ifdef __cplusplus
}
#endif

#endif