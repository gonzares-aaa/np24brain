#include "compiler.h"
#include <windows.h>
#include <tchar.h>
#include "dosio.h"
#include "statsave.h"
#include "quicksave.h"

extern OEMCHAR modulefile[MAX_PATH];

static void quicksave_getpath(OEMCHAR *path, int slot) {
    OEMCHAR filename[MAX_PATH];
    
    file_cpyname(path, modulefile, MAX_PATH);
    file_cutname(path);
    
    OEMSPRINTF(filename, OEMTEXT("np2stat.%03d"), slot + 1);
    file_catname(path, filename, MAX_PATH);
}

int quicksave_save(int slot) {
    OEMCHAR path[MAX_PATH];
    if (slot < 0 || slot >= QUICKSAVE_SLOTS) return STATFLAG_FAILURE;
    quicksave_getpath(path, slot);
    return statsave_save(path);
}

int quicksave_load(int slot) {
    OEMCHAR path[MAX_PATH];
    if (slot < 0 || slot >= QUICKSAVE_SLOTS) return STATFLAG_FAILURE;
    quicksave_getpath(path, slot);
    if (file_attr(path) == -1) return STATFLAG_FAILURE;
    return statsave_load(path); 
}

int quicksave_is_available(int slot) {
    OEMCHAR path[MAX_PATH];
    if (slot < 0 || slot >= QUICKSAVE_SLOTS) return 0;
    quicksave_getpath(path, slot);
    if (file_attr(path) != -1) return 1;
    return 0;
}

// 型エラー回避のため、自前でファイル名だけを抽出する処理
static const OEMCHAR* get_filename_only(const OEMCHAR* path) {
    if (!path || !path[0]) return OEMTEXT("(None)");
    const OEMCHAR* p = path;
    const OEMCHAR* last = path;
    while (*p) {
        if (*p == '\\' || *p == '/') last = p + 1;
        p++;
    }
    return last;
}

bool quicksave_do_save_with_dialog(int slot, HWND hWnd) {
    if (quicksave_is_available(slot)) {
        OEMCHAR filename[MAX_PATH];
        quicksave_getpath(filename, slot); 
        
        QS_METAINFO meta;
        TCHAR msg[1024];
        if (statsave_read_meta(filename, &meta) == STATFLAG_SUCCESS) {
            wsprintf(msg, _T("Overwrite Slot %d?\n[Existing Data]\n%04d/%02d/%02d %02d:%02d\nFDD1: %hs\nFDD2: %hs\nHDD: %hs"), 
                slot + 1, meta.year, meta.month, meta.day, meta.hour, meta.minute, 
                get_filename_only(meta.fdd0), get_filename_only(meta.fdd1), get_filename_only(meta.hdd));
        } else {
            wsprintf(msg, _T("Overwrite Slot %d?\n(Old format data exists)"), slot + 1);
        }
        
        if (MessageBox(hWnd, msg, _T("Confirm Overwrite"), MB_YESNO | MB_ICONQUESTION) != IDYES) return false;

//      MSG wmsg;
//      while (PeekMessage(&wmsg, NULL, 0, 0, PM_REMOVE)) {
//          TranslateMessage(&wmsg);
//          DispatchMessage(&wmsg);
//      }
    }

    if (quicksave_save(slot) != STATFLAG_SUCCESS) {
        MessageBox(hWnd, _T("Save failed."), _T("Error"), MB_OK | MB_ICONSTOP);
        return false;
    }
    return true;
}

bool quicksave_do_load_with_dialog(int slot, HWND hWnd) {
    if (!quicksave_is_available(slot)) {
        MessageBox(hWnd, _T("No save data in this slot."), _T("Information"), MB_OK | MB_ICONEXCLAMATION);
        return false;
    }

    OEMCHAR filename[MAX_PATH];
    quicksave_getpath(filename, slot); 

    QS_METAINFO meta;
    TCHAR msg[1024];
    if (statsave_read_meta(filename, &meta) == STATFLAG_SUCCESS) {
        wsprintf(msg, _T("Load Slot %d?\n\n%04d/%02d/%02d %02d:%02d\nFDD1: %hs\nFDD2: %hs\nHDD: %hs"), 
            slot + 1, meta.year, meta.month, meta.day, meta.hour, meta.minute, 
            get_filename_only(meta.fdd0), get_filename_only(meta.fdd1), get_filename_only(meta.hdd));
    } else {
        wsprintf(msg, _T("Load Slot %d?\n(Old format data)"), slot + 1);
    }

    if (MessageBox(hWnd, msg, _T("Confirm Load"), MB_YESNO | MB_ICONQUESTION) != IDYES) return false;

//  MSG wmsg;
//  while (PeekMessage(&wmsg, NULL, 0, 0, PM_REMOVE)) {
//      TranslateMessage(&wmsg);
//      DispatchMessage(&wmsg);
//  }

    if (quicksave_load(slot) != STATFLAG_SUCCESS) {
        MessageBox(hWnd, _T("Load failed."), _T("Error"), MB_OK | MB_ICONSTOP);
        return false;
    }
    return true;
}