/*
 *   This file is part of Checkmate MP3 checker, a program to check MP3 files for errors
 *   
 *   Copyright (C)  2005  Sjoerd Langkemper
 *   
 *   Checkmate is free software; you can redistribute it and/or modify
 *   it under the terms of the GNU General Public License as published by
 *   the Free Software Foundation; either version 2 of the License, or
 *   (at your option) any later version.
 *
 *   This program is distributed in the hope that it will be useful,
 *   but WITHOUT ANY WARRANTY; without even the implied warranty of
 *   MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 *   GNU General Public License for more details.
 *   
 *   You should have received a copy of the GNU General Public License
 *   along with this program; if not, write to the Free Software
 *   Foundation, Inc., 59 Temple Place, Suite 330, Boston, MA  02111-1307  USA
 *
 *****************************************************************************
 *
 *   mp3chcker.c - main message loop
 * 
 */


#include "mp3checker.h"
#include <windows.h>
#include "resource.h"
#include <commctrl.h>
#include "rebar.h"

/* not defined in older SDKs, such as the one shipped with Visual C++ 6 */
#ifndef INVALID_FILE_ATTRIBUTES
#define INVALID_FILE_ATTRIBUTES ((DWORD)-1)
#endif

HWND hWndMain=NULL;	//Main window handle
HINSTANCE hInst;
HMENU headMenu;
HACCEL hAccel;
 
WNDCLASSEX * InitWndClassEx(WNDCLASSEX * wcx) {

	ZeroMemory(wcx, sizeof(WNDCLASSEX));

	wcx->cbSize			= sizeof(WNDCLASSEX);
	wcx->style			= CS_HREDRAW | CS_VREDRAW | CS_DBLCLKS;
	wcx->lpfnWndProc	= (WNDPROC)MainWndProc;
	wcx->cbClsExtra		= 0;
	wcx->cbWndExtra		= 0;
	wcx->hInstance		= hInst;
	wcx->hIcon			= NULL;
	wcx->hCursor		= LoadCursor(NULL, IDC_ARROW);
	wcx->hbrBackground	= (HBRUSH)(COLOR_WINDOW);
	wcx->lpszMenuName	= NULL;
	wcx->lpszClassName	= MP3CHECKER_CLASSNAME;
	wcx->hIconSm		= LoadIcon(hInst, MAKEINTRESOURCE(IDI_MP3CHECKER));

	return wcx;
}

HWND CreateMP3CheckerWindow() {
	headMenu=LoadMenu(hInst, MAKEINTRESOURCE(IDR_HEADMENU));
	return CreateWindowEx(WS_EX_CONTROLPARENT,
			MP3CHECKER_CLASSNAME,
			MP3CHECKER_TITLE,
			WS_OVERLAPPEDWINDOW,
			CW_USEDEFAULT,CW_USEDEFAULT,
			CW_USEDEFAULT,CW_USEDEFAULT,
			HWND_DESKTOP,
			headMenu,
			hInst,
			NULL);

}

BOOL Destroy() {
	/* loaded are:
		IDR_HEADMENU		DestroyMenu(headMenu);
		IDI_MP3CHECKER		shared icon, don't destroy
		IDC_ARROW			shared cursor, don't destroy
		InitWndClassEx		locally allocated, don't destroy
		RegisterClassEx()	automagically unregistered
		MP3Checker Window	automagically destroyed
		Listview			LV_Destroy();
		Rebar				Rebar_Destroy();
		hAccel				DestroyAcceleratorTable(hAccel);
	*/
	DestroyMenu(headMenu);
	LV_Destroy();
	Rebar_Destroy();
	DestroyAcceleratorTable(hAccel);
	return TRUE;
}

/*
 * Changes the current directory according to the given path. A directory is
 * opened directly; for a file the directory containing it is opened. Quotes
 * around the path (as added by Explorer) are removed.
 */
static void SetStartDirectory(const char * path) {
	char buf[MAX_PATH_UTF8];
	char * end;
	DWORD attr;

	if (path==NULL || path[0]=='\0') return;

	strncpy(buf, path, sizeof(buf)-1);
	buf[sizeof(buf)-1]='\0';

	/* remove surrounding quotes */
	if (buf[0]=='\"') memmove(buf, buf+1, strlen(buf));
	end=buf+strlen(buf);
	if (end>buf && end[-1]=='\"') end[-1]='\0';

	attr=GetFileAttributes(buf);
	if (attr!=INVALID_FILE_ATTRIBUTES && (attr & FILE_ATTRIBUTE_DIRECTORY)) {
		SetCurrentDirectory(buf);
		return;
	}

	/* not a directory: open the directory containing the file */
	end=strrchr(buf, '\\');
	if (end==NULL) end=strrchr(buf, '/');
	if (end!=NULL) {
		*end='\0';
		if (buf[0]!='\0') SetCurrentDirectory(buf);
	}
}

/* gets called when a file or folder is dropped onto the window */
static void OnDropFiles(HDROP hDrop) {
	char path[MAX_PATH_UTF8];

	if (DragQueryFile(hDrop, 0, path, sizeof(path))>0) {
		SetStartDirectory(path);
		LV_Refresh();
	}
	DragFinish(hDrop);
}

int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, LPSTR lpCmdLine, INT nCmdShow) {
	MSG msg;
	WNDCLASSEX wcx;

	hInst=hInstance;

	/* A folder (or file) given on the command line is opened on startup.
	 * This makes it possible to open a folder from Explorer by dragging it
	 * onto the executable or by using a shortcut. */
	SetStartDirectory(lpCmdLine);

	InitWndClassEx(&wcx);
	if (!RegisterClassEx(&wcx)) {
		ErrorBox(IDS_FREGISTERCLASS, MB_OK | MB_ICONEXCLAMATION);
		return 0;
	}

	hWndMain=CreateMP3CheckerWindow();
	if (!hWndMain) {
		ErrorBox(IDS_FCREATEWINDOW, MB_OK | MB_ICONEXCLAMATION);
		return 0;
	}

	DragAcceptFiles(hWndMain, TRUE);	/* accept folders dropped onto the window */

	LV_Create(hWndMain);				/* create listview */
	Rebar_Create(hWndMain);				/* create rebar control */

	ShowWindow(hWndMain, SW_SHOW);

	LV_Focus();							/* start with the file list focused */
	
	hAccel=LoadAccelerators(hInstance, MAKEINTRESOURCE(IDR_ACCELERATOR));

	while (GetMessage(&msg,NULL,0,0))
	{
		/* IsDialogMessage takes care of Tab and Shift+Tab navigation
		 * between the location box and the file list. */
		if (!TranslateAccelerator(hWndMain, hAccel, &msg) &&
				!IsDialogMessage(hWndMain, &msg)) {
			TranslateMessage(&msg);
			DispatchMessage(&msg);
		}
	}

	return msg.wParam;
}

/* message handler for the about dialog */
INT_PTR CALLBACK AboutProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {

	switch (msg)
	{
		case WM_DESTROY:
		case WM_COMMAND:
		case WM_LBUTTONUP:
		case WM_MBUTTONUP:
		case WM_RBUTTONUP:
			EndDialog(hwnd, wParam);
			return TRUE;
			break;
		default:
			return FALSE;
	}
	return FALSE;
}

BOOL DirectoryChange() {
	char * text;
	BOOL retval;
	text=Rebar_GetText();
	retval=SetCurrentDirectory(text);
	if (!retval) {
		ErrorBox(IDS_DIRNOTFOUND, MB_OK | MB_ICONWARNING);
	}
	Rebar_UpdateText();
	LV_Refresh();
	return retval;
}

/* gets called when something happened to the combo box */
LRESULT OnCombo(WPARAM wParam, LPARAM lParam) {
	switch (HIWORD(wParam)) {
		case CBN_SELENDOK:
			Rebar_Select();
			return TRUE;
		case CBN_CHAR:
			switch (lParam) {
				case VK_RETURN:
					DirectoryChange();
					break;
				case VK_ESCAPE:
					Rebar_UpdateText();
					break;
			}
			return TRUE;
	}
	return FALSE;
}


/* gets called whenever a WM_COMMAND message is received */
LRESULT OnCommand(WPARAM wParam,LPARAM lParam) {
	switch (LOWORD(wParam)) {
		case ID_FILE_DEFOPEN:
		case ID_POPUP_OPEN:
			LV_OpenSelected();
			break;
		case ID_FILE_SCAN:
		case ID_POPUP_SCAN:
			LV_ScanSelected();
			break;
		case ID_ACCEL_SCAN:
			return LV_ScanAll();
		case ID_FILE_DELETE:
		case ID_POPUP_DELETE:
			return LV_DeleteSelected();
			break;
		case ID_FILE_RENAME:
		case ID_ACCEL_RENAME:
		case ID_POPUP_RENAME:
			if (LV_GetSelectedCount()==1) {
				return LV_StartRename();
			} else {
				return FALSE;
			}
			break;
		case ID_FILE_PROPERTIES:
		case ID_ACCEL_PROPERTIES:
		case ID_POPUP_PROPERTIES:
			return LV_ShowProperties();
		case ID_ACCEL_SELECTALL:
			return LV_SelectAll();
		case ID_ACCEL_LOCATION:
			Rebar_FocusLocation();
			return TRUE;
		case ID_VIEW_FILELIST:
			return LV_Focus();
		case ID_FILE_EXIT:
			PostQuitMessage(0);
			break;
		case ID_VIEW_REFRESH:
		case ID_ACCEL_REFRESH:
			return LV_Refresh();
			break;
		case ID_HELP_ABOUT:
			DialogBox(hInst, MAKEINTRESOURCE(IDD_ABOUT), hWndMain, AboutProc);
			break;
		case ID_COMBO:
			return OnCombo(wParam, lParam);
			break;
		/* Enter and Escape are turned into IDOK and IDCANCEL by
		 * IsDialogMessage; map them to the location box and listview. */
		case IDOK:
			if (Rebar_HasFocus()) return DirectoryChange();
			return LV_ActivateSelected();
		case IDCANCEL:
			if (Rebar_HasFocus()) {
				Rebar_UpdateText();		/* undo edits, restore current directory */
			}
			return TRUE;
	
	}
	return FALSE;
}

MenuItemSetEnabled(HMENU hMenu, UINT uItem, BOOL enabled) {
	MENUITEMINFO info;
	info.cbSize=sizeof(MENUITEMINFO);
	info.fMask=MIIM_STATE;
	if (enabled) info.fState=MFS_ENABLED;
			else info.fState=MFS_DISABLED;
	return SetMenuItemInfo(hMenu, uItem, FALSE, &info);
}

/* gets called just before a menu is opened */
LRESULT OnInitMenu(WPARAM wParam,LPARAM lParam) {
	int selcount;
	
	selcount=LV_GetSelectedCount();
	MenuItemSetEnabled(headMenu, ID_FILE_DEFOPEN,		(selcount>0));
	MenuItemSetEnabled(headMenu, ID_FILE_SCAN,			(selcount>0));
	MenuItemSetEnabled(headMenu, ID_FILE_DELETE,		(selcount>0));
	MenuItemSetEnabled(headMenu, ID_FILE_RENAME,		(selcount==1));
	MenuItemSetEnabled(headMenu, ID_FILE_PROPERTIES,	(selcount==1));

	return TRUE;
}

/* gets called when a user is done editing a filename */
LRESULT OnEdit(LVITEM * info) {
	return LV_RenameFile(info->iItem, info->pszText);
}

BOOL OnDoubleClick(int iItem) {
	if (iItem==-1) return FALSE;
	LV_Activate(iItem);
	return TRUE;
}

BOOL PopupMenu(POINT ptLocation) {
	HMENU hMenu, popup;
	RECT rc;
	int res;
	int selcount=LV_GetSelectedCount();
	if (selcount==0) return FALSE;
	
	hMenu=LoadMenu(hInst, MAKEINTRESOURCE(IDR_FILEPOPUP));
	popup=GetSubMenu(hMenu, 0);

	MenuItemSetEnabled(popup, ID_POPUP_OPEN,		(selcount>0));
	MenuItemSetEnabled(popup, ID_POPUP_SCAN,		(selcount>0));
	MenuItemSetEnabled(popup, ID_POPUP_DELETE,		(selcount>0));
	MenuItemSetEnabled(popup, ID_POPUP_RENAME,		(selcount==1));
	MenuItemSetEnabled(popup, ID_POPUP_PROPERTIES,	(selcount==1));

	LV_GetRect(&rc);

	res=TrackPopupMenu(popup,
		0,
		rc.left+ptLocation.x,
		rc.top+ptLocation.y,
		0,
		hWndMain,
		0);

	DestroyMenu(hMenu);
	return res;
}

/* gets called whenever a WM_NOTIFY is received */
LRESULT OnNotify(WPARAM wParam,LPARAM lParam) {
	NMHDR * nm=(NMHDR *)lParam;

	switch (nm->code) {
		case LVN_ENDLABELEDIT:
			return OnEdit(&((NMLVDISPINFO *)lParam)->item);
			break;
		case NM_DBLCLK:
			/* user doubleclicked */
			OnDoubleClick(((NMITEMACTIVATE *)lParam)->iItem);
			return TRUE;
			break;
		case NM_RCLICK:
			/* user right-clicked */
			/* FIXME: send WM_CONTEXTMENU ? */
			return PopupMenu(((LPNMITEMACTIVATE)lParam)->ptAction);
		case LVN_COLUMNCLICK:
			/* user clicked on column; sort it */
			return LV_SortColumn(((LPNMLISTVIEW)lParam)->iSubItem);
		case LVN_KEYDOWN:
			return LV_OnKey((NMLVKEYDOWN *)lParam);
		default:
			return FALSE;
	}
}

LRESULT CALLBACK MainWndProc(HWND hwnd,UINT msg,WPARAM wParam,LPARAM lParam) {
	POINT pt;

	switch (msg)
	{
		case WM_DESTROY:
			Destroy();
			PostQuitMessage(0);
			break;
		case WM_SIZE:
			LV_Resize(LOWORD(lParam), HIWORD(lParam));
			Rebar_Resize(LOWORD(lParam), HIWORD(lParam));
			return 0;
			break;
		case WM_COMMAND:
			return OnCommand(wParam, lParam);
		case WM_NOTIFY:
			return OnNotify(wParam, lParam);
		case WM_DROPFILES:
			OnDropFiles((HDROP)wParam);
			return 0;
		case WM_INITMENU:
			return OnInitMenu(wParam, lParam);
		case WM_CONTEXTMENU:
			/* lParam==-1 if the user didn't click */
			if (lParam==-1) {
				LV_GetPopupMenuPosition(&pt);
				PopupMenu(pt);
			} else {
				pt.x=LOWORD(lParam);
				pt.y=HIWORD(lParam);
				PopupMenu(pt);
			}
		default:
			return DefWindowProc(hwnd,msg,wParam,lParam);
	}
	return 0;
}


int ErrorBox(int iError, UINT uType) {
	char text[1024];
	char caption[256];
	LoadString(hInst, iError, text, 1023);
	LoadString(hInst, iError+1, caption, 255);
//	sprintf(text, "%s\nError #%d.", text, GetLastError());

	return MessageBox(hWndMain, text, caption, uType);
}