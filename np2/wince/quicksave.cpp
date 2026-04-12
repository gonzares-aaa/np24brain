#include "compiler.h"
#include "dosio.h"
#include "statsave.h"
#include "quicksave.h"

// np2.cpp で定義されている実行ファイルパスを参照
extern OEMCHAR modulefile[MAX_PATH];

static void quicksave_getpath(OEMCHAR *path, int slot) {
    OEMCHAR filename[MAX_PATH];
    
    file_cpyname(path, modulefile, MAX_PATH);
    file_cutname(path); // 実行ファイル名を除去してディレクトリのみにする
    
    // np2用にファイル名を生成 (例: np2stat.001)
    OEMSPRINTF(filename, OEMTEXT("np2stat.%03d"), slot + 1);
    
    file_catname(path, filename, MAX_PATH);
}

int quicksave_save(int slot) {
    OEMCHAR path[MAX_PATH];
    if (slot < 0 || slot >= QUICKSAVE_SLOTS) return STATFLAG_FAILURE;
    
    quicksave_getpath(path, slot);
    return statsave_save(path); // np2既存の保存関数 [cite: 5]
}

int quicksave_load(int slot) {
    OEMCHAR path[MAX_PATH];
    if (slot < 0 || slot >= QUICKSAVE_SLOTS) return STATFLAG_FAILURE;
    
    quicksave_getpath(path, slot);
    // ファイルの存在確認は file_attr (dosio) を使うとスマートです
    if (file_attr(path) == -1) return STATFLAG_FAILURE;
    
    return statsave_load(path); // np2既存の読込関数 [cite: 5]
}