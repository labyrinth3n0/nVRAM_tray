// GpuMemTray_NV.cpp : アプリケーションのエントリ ポイントを定義します。
//
#include <windows.h>
#include <string>

#include "framework.h"
#include "nVRAM_tray.h"

#define MAX_LOADSTRING 100
#define WM_MY_ICONTRAY WM_APP+777

///////////////////////////////////////////////////////////////////////////////
//NVAPI (インストール先フォルダを各自で指定すること)

#include "d:\nvapi\nvapi.h"

#ifdef _WIN64
#pragma comment(lib, "D:\\NvAPI\\amd64\\nvapi64.lib")
#else
#pragma comment(lib, "D:\\NvAPI\\x86\\nvapi.lib")
#endif

///////////////////////////////////////////////////////////////////////////////
void TRACE(const char* fmt, ...) {
#ifdef _DEBUG
    char buf[1024];
    va_list args;
    va_start(args, fmt);
    vsnprintf_s(buf, sizeof(buf), _TRUNCATE, fmt, args);
    va_end(args);
    OutputDebugStringA(buf);
#else
    (void)fmt;
#endif
}

///////////////////////////////////////////////////////////////////////////////
//NvAPI

int64_t gpu_vram_total=1;
int64_t gpu_vram_usage=0;

NvAPI_Status g_nvstat_init = NVAPI_ERROR;
NvPhysicalGpuHandle g_hGpu = NULL;

bool OpenNvGPU() 
{
	NV_PHYSICAL_GPUS gpus= {0};

	/////////////////////////
    // Initialize NVAPI.
    if ((g_nvstat_init = NvAPI_Initialize()) != NVAPI_OK ) return false;

	/////////////////////////
	//Find NVDIA GPUs
	gpus.version= NV_PHYSICAL_GPUS_VER1;
	if (NvAPI_SYS_GetPhysicalGPUs(&gpus) == NVAPI_NVIDIA_DEVICE_NOT_FOUND) return false;
	if (gpus.gpuHandleCount==0) return false;

	//とりあえず、デフォルトGPUのみ対応
	g_hGpu = gpus.gpuHandleData[0].hPhysicalGpu;

	return true;
}

void CloseNvGPU()
{
	if (g_nvstat_init == NVAPI_OK) {
		g_nvstat_init= NVAPI_ERROR;
		NvAPI_Unload();
	}
}

int GetMemoryUsageFromNvGPU()
{
	if (g_hGpu==0) return 0;

	//32bit環境では桁あふれで正常に動かないので必ずx64でビルドすること
    NV_GPU_MEMORY_INFO_EX info = { 0 };
    info.version = NV_GPU_MEMORY_INFO_EX_VER;
    NvAPI_GPU_GetMemoryInfoEx( g_hGpu, &info ); //1KB単位
	
	int usage= (DWORD)(((info.availableDedicatedVideoMemory-info.curAvailableDedicatedVideoMemory)*100)/ info.availableDedicatedVideoMemory);

	TRACE("%d : %d, %d, %d : %d%%\r\n ",
		info.version,
		info.availableDedicatedVideoMemory/1024/1024,
		info.curAvailableDedicatedVideoMemory/1024/1024,
		info.sharedSystemMemory/1024/1024, 
		usage
	);


	return usage;
}


/////////////////////////////////////////////////////////////////////////////////////////////

TCHAR g_txtFontName[]=L"MS Gothic";
DWORD g_dwTextColor= 0xFFFFFF;
DWORD g_dwFrameColor= 0xFF0000;
DWORD g_dwBackColor= 0x3F0000;
DWORD g_dwCoolzoneColor= 0x800000;
DWORD g_dwRedzoneColor= 0x000080;

wchar_t g_wcMessage[4] = {0};
int g_iVRAM_usage_rate=-1;

/////////////////////////////////////////////////////////////////////////////////////////////
// 
DWORD g_uidTaskbarCreated= 0;

HMENU g_hHenuRightClick=NULL;

HWND g_hMainWnd=NULL;
HDC g_hdcScreen=NULL;
HDC g_hdcMem=NULL;
HBITMAP g_hbmColor=NULL;
HBITMAP g_hbmMask=NULL;
int g_icon_cx=0;
int g_icon_cy=0;

HFONT g_hFont=NULL;
HBRUSH g_brText=NULL;
HBRUSH g_brBack=NULL;
HBRUSH g_brFrame=NULL;
HBRUSH g_brCool=NULL;
HBRUSH g_brRed=NULL;

HICON g_hIconTray=NULL;
bool g_bExistIconTray=false;

NOTIFYICONDATA g_nid = {0};

int g_iPrevNumber=-1;

int CreateGdiResource()
{
	g_icon_cx =32;//= GetSystemMetrics(SM_CXSMICON);
	g_icon_cy =32;//= GetSystemMetrics(SM_CYSMICON);

	TRACE("%d\r\n",GetSystemMetrics(SM_CXSMICON));
	

    g_hdcScreen = GetDC(g_hMainWnd);
    g_hdcMem = CreateCompatibleDC(g_hdcScreen);
    g_hbmColor = CreateCompatibleBitmap(g_hdcScreen, g_icon_cx, g_icon_cy);
    g_hbmMask = CreateBitmap(g_icon_cx, g_icon_cy, 1, 1, NULL);

	g_hFont = CreateFontW(
		g_icon_cy-2,
		(g_icon_cy-2)/2,		
		0, 0,
		550, 
		FALSE,
		FALSE,  
		FALSE,
		DEFAULT_CHARSET, OUT_DEFAULT_PRECIS,CLIP_DEFAULT_PRECIS,CLEARTYPE_QUALITY,
		DEFAULT_PITCH | FF_DONTCARE,
		L"MS Gothic"
	);

	g_brText = CreateSolidBrush(g_dwTextColor);
	g_brBack = CreateSolidBrush(g_dwBackColor);
	g_brFrame= CreateSolidBrush(g_dwFrameColor);
	g_brCool = CreateSolidBrush(g_dwCoolzoneColor);
	g_brRed  = CreateSolidBrush(g_dwRedzoneColor);


	return true;
}

void ReleaseGdiResource()
{
    // リソース解放
	if (g_hFont) { DeleteObject(g_hFont); }

	if (g_brText) { DeleteObject(g_brText); }
	if (g_brBack) { DeleteObject(g_brBack); }
	if (g_brFrame) { DeleteObject(g_brFrame); }
	if (g_brCool) { DeleteObject(g_brCool); }
	if (g_brRed) { DeleteObject(g_brRed); }

    if (g_hFont) DeleteObject(g_hFont); g_hFont=NULL;
    if (g_hbmColor) DeleteObject(g_hbmColor); g_hbmColor=NULL;
    if (g_hbmMask) DeleteObject(g_hbmMask); g_hbmMask=NULL;
    if (g_hdcMem) DeleteDC(g_hdcMem); g_hdcMem=NULL;
    if (g_hdcScreen) ReleaseDC(NULL, g_hdcScreen); g_hdcScreen=NULL;

	if (g_bExistIconTray) Shell_NotifyIcon(NIM_DELETE, &g_nid);
}

// アイコンを作成
HICON CreateNumberIcon(int number)
{
	if (number>99) number=99;

	if (number>=0)
		swprintf_s(g_wcMessage,sizeof(g_wcMessage)/2,L"%2d%%",number);
	else 
		swprintf_s(g_wcMessage,sizeof(g_wcMessage)/2,L"--");


	RECT rect;
    HBITMAP hbmOld = (HBITMAP)SelectObject(g_hdcMem, g_hbmColor);

    // 背景塗りつぶし
    rect = { 0, 0, g_icon_cx, g_icon_cy };
    FillRect(g_hdcMem, &rect, g_brBack);

	//ゲージ描画
	int rate;
	if (number!=0) rate= (g_icon_cx-2)*number/100; else rate=0;

	rect = {1,1,rate+1, g_icon_cy-1};
	if (number<=85)
		FillRect(g_hdcMem, &rect, g_brCool);
	else
		FillRect(g_hdcMem, &rect, g_brRed);

	//枠描画
	rect = {0,0,g_icon_cx,g_icon_cy};
	FrameRect(g_hdcMem, &rect, g_brFrame);

	//// 文字描画（白・太字）
	SetTextColor(g_hdcMem, RGB(255, 255, 255));
	SetBkMode(g_hdcMem, TRANSPARENT);
	SelectObject(g_hdcMem, g_hFont);

	//文字描画
	TextOutW(g_hdcMem, 1, 1, g_wcMessage, 2);

	SelectObject(g_hdcMem, hbmOld); // 元のビットマップに戻す

    // ICONINFOからHICON生成
    ICONINFO ii = { TRUE, 0, 0, g_hbmMask, g_hbmColor };
    HICON hIcon = CreateIconIndirect(&ii);

    return hIcon;
}

void AddTrayIcon(HWND hWnd)
{
    g_nid.cbSize = sizeof(NOTIFYICONDATA);
    g_nid.hWnd  = hWnd;
    g_nid.uID     = 1;
    g_nid.uFlags = NIF_ICON | NIF_MESSAGE | NIF_TIP ;
    // WM_NOTIFY は、コントロールにイベントが発生したときやコントロールが
    // データを要求しているとき親ウィンドウに送られます
    g_nid.uCallbackMessage = WM_MY_ICONTRAY;
    g_nid.hIcon = CreateNumberIcon(-1);
	swprintf_s( g_nid.szTip, L"VRAM --%%");

	// タスクトレイにアイコンを表示
    Shell_NotifyIcon(NIM_ADD, &g_nid);
	g_bExistIconTray= true;

}


void UpdateTrayIcon(int number)
{
	if (g_iPrevNumber==number) return;
	g_iPrevNumber = number;

	HICON hOldIcon = g_hIconTray;
	HICON hNewIcon = CreateNumberIcon(number);
	if (!hNewIcon) return;

	swprintf_s( g_nid.szTip, L"VRAM usage: %2d%%",number);

	g_nid.hIcon = hNewIcon;
    Shell_NotifyIcon(NIM_MODIFY, &g_nid);

	if (hOldIcon) DestroyIcon(hOldIcon); // 古いアイコンを破棄

}

/////////////////////////////////////////////////////////////////////////////////////////////
// グローバル変数:
HINSTANCE hInst;                                // 現在のインターフェイス

const wchar_t CLASS_NAME[] = L"CS_nVRAM_tray_WindowClass";
const wchar_t WINDOW_NAME[] = L"nVRAM_tray";

/////////////////////////////////////////////////////////////////////////////////////////////
// このコード モジュールに含まれる関数の宣言を転送します:
ATOM MyRegisterClass(HINSTANCE hInstance);
BOOL InitInstance(HINSTANCE, int);
LRESULT CALLBACK WndProc(HWND, UINT, WPARAM, LPARAM);
INT_PTR CALLBACK About(HWND, UINT, WPARAM, LPARAM);

int APIENTRY wWinMain(_In_ HINSTANCE hInstance,
                     _In_opt_ HINSTANCE hPrevInstance,
                     _In_ LPWSTR    lpCmdLine,
                     _In_ int       nCmdShow)
{
    UNREFERENCED_PARAMETER(hPrevInstance);
    UNREFERENCED_PARAMETER(lpCmdLine);


	/////////////////////////////////////////////////////
	// 多重起動回避
	HWND hOldWnd = FindWindowExW(0,0,CLASS_NAME,WINDOW_NAME);
	if (hOldWnd) {
		// すでに起動中のため終了
		MessageBox(NULL, L"nVRAM_trayは既に起動中です\n終了方法はタスクトレイアイコンを右クリックで[EXIT]\nまたはタスクマネージャーからプロセスを終了させます\n\nnVRAM_tray is already running.\nTo exit, right-click the task tray icon.\nAlternatively, terminate the process via Task Manager.", NULL, MB_OK);
		return false;
	}

    // グローバル文字列を初期化する
    MyRegisterClass(hInstance);

	/////////////////////////////////////////////////////
	// NvAPI初期化
	if (!OpenNvGPU()) {
		MessageBox(NULL,L"NvAPIの初期化に失敗しました",NULL,MB_OK);
	}
	g_iVRAM_usage_rate=-1;

	//GDIリソースを作成
    if (!CreateGdiResource()) return FALSE;

	//右クリック追加
	g_hHenuRightClick = LoadMenu(hInstance, MAKEINTRESOURCE(IDR_MENU_RC));

	//Exploreが再起動したときの処理
	g_uidTaskbarCreated= RegisterWindowMessage(_T("TaskbarCreated"));

	/////////////////////////////////////////////////////
    // アプリケーション初期化の実行:
    if (!InitInstance (hInstance, nCmdShow)) return FALSE;
	AddTrayIcon(g_hMainWnd);

	UpdateTrayIcon((int)GetMemoryUsageFromNvGPU());

    HACCEL hAccelTable = LoadAccelerators(hInstance, MAKEINTRESOURCE(IDC_GPUMEMTRAYNV));


	///////////////////////////////////////////////////////
	//タイマーセット
	BOOL suppress = FALSE;
	SetUserObjectInformationW(
		GetCurrentProcess(),
		UOI_TIMERPROC_EXCEPTION_SUPPRESSION,
		&suppress,
		sizeof(suppress)
	);

	SetTimer( g_hMainWnd, 1, 1000, NULL);

	///////////////////////////////////////////////////////
    // メイン メッセージ ループ:
    MSG msg;
    while (GetMessage(&msg, nullptr, 0, 0))
    {
        if (!TranslateAccelerator(msg.hwnd, hAccelTable, &msg))
        {
            TranslateMessage(&msg);
            DispatchMessage(&msg);
        }
    }

	///////////////////////////////////////////////////////
	//タイマー終了
	KillTimer( g_hMainWnd, 1 );

	//GDIリソースを解放
	ReleaseGdiResource();
	//NvAPI解放
	CloseNvGPU();

	if (g_hHenuRightClick) DestroyMenu(g_hHenuRightClick);


    return (int) msg.wParam;
}

/////////////////////////////////////////////////////////////////////////////////////////////
ATOM MyRegisterClass(HINSTANCE hInstance)
{
    WNDCLASSEXW wcex;

    wcex.cbSize = sizeof(WNDCLASSEX);

    wcex.style          = CS_HREDRAW | CS_VREDRAW;
    wcex.lpfnWndProc    = WndProc;
    wcex.cbClsExtra     = 0;
    wcex.cbWndExtra     = 0;
    wcex.hInstance      = hInstance;
    wcex.hIcon          = LoadIcon(hInstance, MAKEINTRESOURCE(IDI_GPUMEMTRAYNV));
    wcex.hCursor        = LoadCursor(nullptr, IDC_ARROW);
    wcex.hbrBackground  = (HBRUSH)(COLOR_WINDOW+1);
    wcex.lpszMenuName   = MAKEINTRESOURCEW(IDC_GPUMEMTRAYNV);
    wcex.lpszClassName  = CLASS_NAME;
    wcex.hIconSm        = LoadIcon(wcex.hInstance, MAKEINTRESOURCE(IDI_GPUMEMTRAYNV));

    return RegisterClassExW(&wcex);
}

/////////////////////////////////////////////////////////////////////////////////////////////
BOOL InitInstance(HINSTANCE hInstance, int nCmdShow)
{
   hInst = hInstance; // グローバル変数にインスタンス ハンドルを格納する

   HWND hWnd = CreateWindowW(CLASS_NAME, WINDOW_NAME, WS_OVERLAPPEDWINDOW, CW_USEDEFAULT, CW_USEDEFAULT, 256, 256, nullptr, nullptr, hInstance, nullptr);
   if (!hWnd) return FALSE;
   g_hMainWnd= hWnd;

   //ShowWindow(hWnd, nCmdShow);
   //UpdateWindow(hWnd);

   return TRUE;

}


/////////////////////////////////////////////////////////////////////////////////////////////
LRESULT CALLBACK WndProc(HWND hWnd, UINT message, WPARAM wParam, LPARAM lParam)
{
	//Exploreが再起動したときの処理
	if (g_uidTaskbarCreated && message == g_uidTaskbarCreated) {
		//トレイアイコンを再登録
		AddTrayIcon(g_hMainWnd);
		g_iPrevNumber=-1;
		UpdateTrayIcon((int)GetMemoryUsageFromNvGPU());
	}

	//通常のメッセージ処理
    switch (message)
    {
	case WM_TIMER:
		UpdateTrayIcon((int)GetMemoryUsageFromNvGPU());
		return 0;

	case WM_COMMAND:
    {
        int wmId = LOWORD(wParam);
        switch (wmId)
        {
        case IDM_ABOUT:
            DialogBox(hInst, MAKEINTRESOURCE(IDD_ABOUTBOX), hWnd, About);
            break;
        case IDM_EXIT:
            DestroyWindow(hWnd);
            break;
        default:
            return DefWindowProc(hWnd, message, wParam, lParam);
        }
    }
    break;
		
	case WM_MY_ICONTRAY:
		if (lParam == WM_LBUTTONDBLCLK) { 
			DialogBox(hInst, MAKEINTRESOURCE(IDD_ABOUTBOX), hWnd, About);
			//PostQuitMessage(0);
			break; 
		}
		if (lParam == WM_RBUTTONUP) { 
			if (g_hHenuRightClick) {
				// GetSubMenuは0でメニューの一番左のドロップダウンリストを取得する
				HMENU hTrayIconSubMenu = GetSubMenu(g_hHenuRightClick, 0);
				if (hTrayIconSubMenu)
				{
					// タスクトレイのアイコンを右クリックした時の座標を取得
					POINT po;
					GetCursorPos(&po);
					// メニューの表示
					TrackPopupMenu(hTrayIconSubMenu, TPM_LEFTALIGN | TPM_BOTTOMALIGN, po.x, po.y, 0, g_hMainWnd, NULL
					);
				}
			}
			break; 
		}
        break;

    case WM_DESTROY:
        PostQuitMessage(0);
        break;

    default:
        return DefWindowProc(hWnd, message, wParam, lParam);
    }
    return 0;
}

/////////////////////////////////////////////////////////////////////////////////////////////
// バージョン情報ボックスのメッセージ ハンドラー
INT_PTR CALLBACK About(HWND hDlg, UINT message, WPARAM wParam, LPARAM lParam)
{
    UNREFERENCED_PARAMETER(lParam);
    switch (message)
    {
    case WM_INITDIALOG:
        return (INT_PTR)TRUE;

    case WM_COMMAND:
        if (LOWORD(wParam) == IDOK || LOWORD(wParam) == IDCANCEL)
        {
            EndDialog(hDlg, LOWORD(wParam));

            return (INT_PTR)TRUE;
        }
        break;
    }
    return (INT_PTR)FALSE;
}
/////////////////////////////////////////////////////////////////////////////////////////////
