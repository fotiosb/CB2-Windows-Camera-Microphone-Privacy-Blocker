// CB2GUI.cpp : Defines the entry point for the application.
//

#include "stdafx.h"
#include "CB2GUI.h"

#define MAX_LOADSTRING 100
#define	WM_USER_SHELLICON WM_USER + 1

// Global Variables:
HINSTANCE hInst;	// current instance
NOTIFYICONDATA nidApp;
HMENU hPopMenu;
TCHAR szTitle[MAX_LOADSTRING];					// The title bar text
TCHAR szWindowClass[MAX_LOADSTRING];			// the main window class name
TCHAR szApplicationToolTip[MAX_LOADSTRING];	    // the main window class name
BOOL bDisable = TRUE;							// keep application state

// Forward declarations of functions included in this code module:
ATOM				MyRegisterClass(HINSTANCE hInstance);
BOOL				InitInstance(HINSTANCE, int);
LRESULT CALLBACK	WndProc(HWND, UINT, WPARAM, LPARAM);
INT_PTR CALLBACK	About(HWND, UINT, WPARAM, LPARAM);

// WINSOCK SERVER GLOBALS /////////////////////////////////////////
#define DEFAULT_BUFLEN 512
#define DEFAULT_PORT 27015
#define BUFSIZE_RESPONSE 10240
#define BUFSIZE_RECEIVE  260000

WSADATA wsaData;
int iResult = 0;

SOCKET ListenSocket = INVALID_SOCKET;
//SOCKET Client_Socket[99999]; // = INVALID_SOCKET;

struct addrinfo *result = NULL;
struct addrinfo hints;

int iSendResult = 0;

char recvbuf[DEFAULT_BUFLEN];
int  recvbuflen = DEFAULT_BUFLEN;
char* crecvbuf = recvbuf;

char response[BUFSIZE_RESPONSE];

char NL[2];

char lnbuf[DEFAULT_BUFLEN];

char* nlpos = lnbuf;

char sendbuf[DEFAULT_BUFLEN];
int  sendbuflen = DEFAULT_BUFLEN;

char SystemIdToSend[8192];
WCHAR wSystemIdToSend[8192];

char  appid[128];

char  version[16];
char  release[16];

WCHAR wversion[16];
WCHAR wrelease[16];

HANDLE hTimer = NULL;

//LARGE_INTEGER lpPerformanceCount;

DWORD now = 0;
DWORD before = 0;

//LONGLONG now = 0;
//LONGLONG before = 0;

char LastResponse[1024];
//////////////////////////////////////////////////////////////////////////////////////

HWND MainWindow = NULL;
HINSTANCE ThisInstance = NULL;

//////////////////////////////////////////////////////////////////////////////////////

WCHAR AppDataPath[4096];
WCHAR ExportFilePath[4096];
WCHAR AccessingAppPath[4096];
WCHAR AccessingApp[1024];

//////////////////////////////////////////////////////////////////////////////////////

BOOL SetQuarantine   = FALSE;
BOOL UnsetQuarantine = FALSE;

//////////////////////////////////////////////////////////////////////////////////////

char USERNAME[128];
char PASSWORD[128];

//////////////////////////////////////////////////////////////////////////////////////

BOOL getAccessingApp()
{
	ZeroMemory(AppDataPath, 4096 * sizeof WCHAR);
	ZeroMemory(ExportFilePath, 4096 * sizeof WCHAR);
	ZeroMemory(AccessingAppPath, 4096 * sizeof WCHAR);
	ZeroMemory(AccessingApp, 1024 * sizeof WCHAR);

	if (!SUCCEEDED(SHGetFolderPathW(NULL, CSIDL_APPDATA, NULL, SHGFP_TYPE_DEFAULT, AppDataPath)))
	{
		//MessageBox(NULL, L"SHGetFolderPathW: could not get file exchange path", L"Error", MB_OK);
		return FALSE;
	}
	else
	{
		//Parse and add executable name to dialog
	}

	wcscpy(ExportFilePath, AppDataPath);
	//wcscat(ExportFilePath, L"\\WCSDialog\\Local Store\\wcss_path.txt");
	wcscat(ExportFilePath, L"\\wcss_path.txt");

	//MessageBox(NULL, ExportFilePath, L"ExportFilePath", MB_OK);
	//return TRUE;

	
	FILE* f = _wfopen(ExportFilePath, L"rt, ccs=UTF-8");
	WCHAR wc = L'\0';
	int i = 0;
	while ((wc = fgetwc(f)) != WEOF) AccessingAppPath[i++] = wc;
	fclose(f);
	
	//MessageBox(NULL, AccessingAppPath, L"AccessingAppPath", MB_OK);

	WCHAR* pwc = wcsrchr(AccessingAppPath, L'\\');

	wcscpy(AccessingApp, pwc + 1);
	
	//MessageBox(NULL, AccessingApp, L"AccessingApp", MB_OK);

	return TRUE;
}

//////////////////////////////////////////////////////////////////////////////////////
//HWND hEdit = NULL;

static HFONT s_hFont;

int ton = 15;

WCHAR tonString[5];

BOOL CALLBACK UserResponseProc( HWND hwndDlg,
							    UINT message,
							    WPARAM wParam,
							    LPARAM lParam )
{
	//MessageBox(NULL, L"UserResponseProc", L"Info", MB_OK);
	BOOL dres = FALSE;

	switch (message)
	{
	//case WM_SHOWWINDOW:
	//case WM_PAINT:
	//case WM_SETFOCUS:
	//case WM_ENABLE:

	case WM_TIMER:

		ton--;

		if (ton == 0)
		{
			KillTimer(hwndDlg, 1);
			SendMessage(GetDlgItem(hwndDlg, IDCANCEL), WM_LBUTTONDOWN, 0, 0);
			SendMessage(GetDlgItem(hwndDlg, IDCANCEL), WM_LBUTTONUP, 0, 0);
			//EndDialog(hwndDlg, wParam);
			return TRUE;
		}

		ZeroMemory(tonString, 5 * sizeof WCHAR);
		wsprintf(tonString, L"%02d", ton);

		if (!SetDlgItemText(hwndDlg, IDC_STATIC8, tonString))
		{
			DWORD err = GetLastError();
			char error[8];
			sprintf(error, "%d", err);
			//MessageBoxA(NULL, error, "Last Error", MB_OK);
		}

		return TRUE;

	case WM_CREATE:
		
		s_hFont = CreateFont(	42,
								0,
								0,
								0,
								FW_BOLD,
								0,
								0,
								0,
								DEFAULT_CHARSET,
								OUT_DEFAULT_PRECIS,
								CLIP_DEFAULT_PRECIS,
								DEFAULT_QUALITY,
								DEFAULT_PITCH | FF_DONTCARE,
								L"Arial"                       );
		

		SendMessage(GetDlgItem(hwndDlg, IDC_STATIC5), WM_SETFONT, (WPARAM)s_hFont, (LPARAM)MAKELONG(TRUE, 0));

		
		

		break;

	case WM_INITDIALOG:

		//MessageBox(NULL, L"WM_INITDIALOG", L"Info", MB_OK);

		dres = getAccessingApp();

		//if (!getAccessingApp())
		//{
			//MessageBox(NULL, L"Error", L"getAccessingApp() returned FALSE!", MB_OK);
		//}
		//else
		//{
			
			SendMessage(GetDlgItem(hwndDlg, IDC_STATIC5), WM_SETFONT, (WPARAM)s_hFont, (LPARAM)MAKELONG(TRUE, 0));

			//HWND txt = GetDlgItem(hwndDlg, IDC_STATIC3);
			//SetWindowTextW(GetDlgItem(hwndDlg, IDC_STATIC3), L"lala");

			if (dres)
			{
				if (!SetDlgItemText(hwndDlg, IDC_STATIC5, AccessingApp))
				{
					DWORD err = GetLastError();
					char error[8];
					sprintf(error, "%d", err);
					//MessageBoxA(NULL, error, "Last Error", MB_OK);
				}
			}

			//SendDlgItemMessageW(hwndDlg, IDC_COMBO2, CB_SETMINVISIBLE, (WPARAM)2, 0);

			//SendDlgItemMessage(hWnd, nComboBoxID, CB_ADDSTRING, 0, (LPARAM)(LPCTSTR)strText);
			SendDlgItemMessageW(hwndDlg, IDC_COMBO2, CB_ADDSTRING, 0, (LPARAM)L"Whitelist");
			SendDlgItemMessageW(hwndDlg, IDC_COMBO2, CB_ADDSTRING, 0, (LPARAM)L"Blacklist");
			//SendDlgItemMessageW(hwndDlg, IDC_COMBO2, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(_T("Test")));


			
		//}
		//ShowWindow(hwndDlg, SW_SHOW);

		/////////////////////////////////////////////////////////

		ton = 15;
		SetTimer(hwndDlg, 1, 1000, NULL);

		//return TRUE;
		break;
	
	case WM_COMMAND:
		//MessageBox(NULL, L"UserResponseProc WM_COMMAND", L"Info", MB_OK);

		if (wParam == IDOK || wParam == IDCANCEL)
		{
			EndDialog(hwndDlg, wParam);

			return TRUE;
		}
	}

	return FALSE;
}

//////////////////////////////////////////////////////////////////////////////////////

BOOL CALLBACK LoginProc(HWND hwndDlg,
						UINT message,
						WPARAM wParam,
						LPARAM lParam)
{
	switch (message)
	{
	case WM_COMMAND:
		if (wParam == IDOK || wParam == IDCANCEL)
		{
			ZeroMemory(USERNAME, 128);
			ZeroMemory(PASSWORD, 128);
			GetDlgItemTextA(hwndDlg, IDC_USERNAME, USERNAME, 127);
			GetDlgItemTextA(hwndDlg, IDC_PASSWORD, PASSWORD, 127);

			EndDialog(hwndDlg, wParam);

			return TRUE;
		}
	}

	return FALSE;
}

//////////////////////////////////////////////////////////////////////////////////////

LONGLONG myGetTime()
{
	//FILETIME, a struct which stores the 64 - bit number of 100 - nanosecond intervals since midnight Jan 1, 1601.
	//At least at the time of Windows NT 3.1, 3.51, and 4.01, the GetSystemTimeAsFileTime() API was the fastest user - mode API able to retrieve the current time.
	//It also offers the advantage(compared with GetSystemTime()->SystemTimeToFileTime()) of being a single API call, that under normal circumstances cannot fail.

	FILETIME ft_now;
	
	GetSystemTimeAsFileTime(&ft_now);

	LONGLONG ll_now = (LONGLONG)ft_now.dwLowDateTime + ((LONGLONG)(ft_now.dwHighDateTime) << 32LL);

	return ll_now / 10000;
}

void connectToServer(void* aSocket)
{
beginsocket:
	//FILE * cf = fopen("C:\\cSocket.txt", "w");

	ZeroMemory(recvbuf, recvbuflen);
	ZeroMemory(response, BUFSIZE_RESPONSE);
	ZeroMemory(LastResponse, 1024);

	//WaitForSingleObject(hIOMutex, INFINITE);
	//WaitForSingleObject(hIOMutex, 10000);

	//////////////////////////////////////////////////////////

	//----------------------
	// Declare and initialize variables.
	WSADATA wsaData;
	int iResult;

	SOCKET ConnectSocket = INVALID_SOCKET;
	struct sockaddr_in clientService;

	//char *sendbuf = "this is a test";
	//char recvbuf[DEFAULT_BUFLEN];
	//int recvbuflen = DEFAULT_BUFLEN;

	//----------------------
	// Initialize Winsock
	iResult = WSAStartup(MAKEWORD(2, 2), &wsaData);
	if (iResult != NO_ERROR) {
		Sleep(3000);
		goto beginsocket;
	}

	//----------------------
	// Create a SOCKET for connecting to server
	ConnectSocket = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
	if (ConnectSocket == INVALID_SOCKET) {
		WSACleanup();
		Sleep(3000);
		goto beginsocket;
	}

	//----------------------
	// The sockaddr_in structure specifies the address family,
	// IP address, and port of the server to be connected to.
	clientService.sin_family = AF_INET;
	clientService.sin_addr.s_addr = inet_addr("127.0.0.1");
	clientService.sin_port = htons(DEFAULT_PORT);

	//----------------------
	// Connect to server.
	iResult = connect(ConnectSocket, (SOCKADDR*)&clientService, sizeof(clientService));
	if (iResult == SOCKET_ERROR) {
		//fprintf(cf, "Could not connect to server!\n");
		//fflush(cf);
		closesocket(ConnectSocket);
		WSACleanup();
		Sleep(3000);
		goto beginsocket;
	}

	//MessageBox(NULL, L"Connected to Server!", L"Info", MB_OK);

	//fprintf(cf, "Connected to server!\n");
	//fflush(cf);

	// Send an initial buffer
	//iResult = send(ConnectSocket, sendbuf, (int)strlen(sendbuf), 0);
	//if (iResult == SOCKET_ERROR) {
	//	closesocket(ConnectSocket);
	//	WSACleanup();
	//	Sleep(3000);
	//	goto beginsocket;
	//}

	//printf("Bytes Sent: %ld\n", iResult);

	// shutdown the connection since no more data will be sent
	//iResult = shutdown(ConnectSocket, SD_SEND);
	//if (iResult == SOCKET_ERROR) {
	//	closesocket(ConnectSocket);
	//	WSACleanup();
	//  Sleep(3000);
	//  goto beginsocket;
	//}

	//////////////////////////////////////////////////////////////////////////////////////////////

	do
	{
		ZeroMemory(recvbuf, recvbuflen);
		//ZeroMemory(response, BUFSIZE_RESPONSE);

		//iResult = recvln(recvbuflen - (int)(crecvbuf - recvbuf));
		iResult = recv((SOCKET)ConnectSocket, recvbuf, recvbuflen, 0);

		char* pos = NULL;
		char* pos2 = NULL;

		if (iResult > 0)
		{
			//fprintf(cf, "Received %d bytes: %s\n", iResult, recvbuf);
			//fflush(cf);

			///////////////////////////////////////////////////////////////////////////////////////////////////////////////

			if (!memcmp("AUR", recvbuf, strlen("AUR")))
			{
				//fprintf(cf, "Received AUR!\n");
				//fflush(cf);

				//MessageBox(NULL, L"AUR received!", L"Info", MB_OK);

				now = GetTickCount();
				//now = timeGetTime();
				//now = myGetTime();

				if (now - before < 3000 && strlen(LastResponse) > 0)
				{
					iSendResult = send((SOCKET)ConnectSocket, LastResponse, strlen(LastResponse), 0);
					if (iSendResult == SOCKET_ERROR || iSendResult <= 0)
					{
						//closesocket(ConnectSocket);
						break;
					}

					continue;
				}

				/////////////////////////////////////////////////////////////////////////////////////////////////

				INT_PTR res = NULL;

				//MessageBox(NULL, L"Will pop up user response dialog", L"Info", MB_OK);

				res = DialogBox(ThisInstance, MAKEINTRESOURCE(IDD_USERRESPONSE), NULL, (DLGPROC)UserResponseProc);
				//res = DialogBox(hInst, MAKEINTRESOURCE(IDD_USERRESPONSE), MainWindow, (DLGPROC)UserResponseProc);

				if (res != IDOK && res != IDCANCEL)
				{
					//MessageBox(NULL, L"Unknown Dialog return value!", L"Error", MB_OK);
				}

				if (res == IDOK)
				{
					//ALLOW
					//MessageBox(NULL, L"OK", L"Info", MB_OK);
					iSendResult = send((SOCKET)ConnectSocket, "ALLOW\x0D\x0A", strlen("ALLOW\x0D\x0A"), 0);
					if (iSendResult == SOCKET_ERROR || iSendResult <= 0)
					{
						//closesocket(ConnectSocket);
						break;
					}
					else
					{
						strcpy(LastResponse, "ALLOW\x0D\x0A");
						before = GetTickCount();
						//before = timeGetTime();
						//before = myGetTime();
					}
				}
				else
				{
					//BLOCK
					//MessageBox(NULL, L"Cancel", L"Info", MB_OK);
					iSendResult = send((SOCKET)ConnectSocket, "BLOCK\x0D\x0A", strlen("BLOCK\x0D\x0A"), 0);
					if (iSendResult == SOCKET_ERROR || iSendResult <= 0)
					{
						//closesocket(ConnectSocket);
						break;
					}
					else
					{
						strcpy(LastResponse, "BLOCK\x0D\x0A");
						before = GetTickCount();
						//before = timeGetTime();
						//before = myGetTime();
					}
				}

				/////////////////////////////////////////////////////////////////////////////////////////////////
				/*
				int msgboxID = MessageBox(NULL, L"Camera Access Attempt", L"Allow?", MB_OKCANCEL | MB_TOPMOST);

				if (msgboxID == IDOK)
				{
					iSendResult = send((SOCKET)ConnectSocket, "ALLOW\x0D\x0A", strlen("ALLOW\x0D\x0A"), 0);
					if (iSendResult == SOCKET_ERROR || iSendResult <= 0)
					{
						//closesocket(ConnectSocket);
						break;
					}
					else
					{
						strcpy(LastResponse, "ALLOW\x0D\x0A");
						before = GetTickCount();
					}
				}
				else
				{
					iSendResult = send((SOCKET)ConnectSocket, "BLOCK\x0D\x0A", strlen("BLOCK\x0D\x0A"), 0);
					if (iSendResult == SOCKET_ERROR || iSendResult <= 0)
					{
						//closesocket(ConnectSocket);
						break;
					}
					else
					{
						strcpy(LastResponse, "BLOCK\x0D\x0A");
						before = GetTickCount();
					}
				}
				
				//strcpy(response, "OK\x0D\x0A");
				//strcat(response, "");
				//////////////////////////////////////////////////////////////////////////////////////////////////

				//iSendResult = send((SOCKET)ConnectSocket, response, strlen(response), 0);
				*/
			}
			else if (!memcmp("DOLOGIN", recvbuf, strlen("DOLOGIN")))
			{
				INT_PTR res = NULL;

				//MessageBox(NULL, L"Will pop up login dialog", L"Info", MB_OK);

				res = DialogBox(ThisInstance, MAKEINTRESOURCE(IDD_LOGIN), NULL, (DLGPROC)LoginProc);

				if (res == IDOK)
				{
					char UP[2048];

					strcpy(UP, "U:");
					strcat(UP, USERNAME);
					strcat(UP, ",P:");
					strcat(UP, PASSWORD);
					strcat(UP, "\x0D\x0A");

					iSendResult = send((SOCKET)ConnectSocket, UP, strlen(UP), 0);
					if (iSendResult == SOCKET_ERROR || iSendResult <= 0)
					{
						//closesocket(ConnectSocket);
						break;
					}
				}
				else
				{
					iSendResult = send((SOCKET)ConnectSocket, "NOLOGIN", strlen("NOLOGIN"), 0);
					if (iSendResult == SOCKET_ERROR || iSendResult <= 0)
					{
						//closesocket(ConnectSocket);
						break;
					}
				}
			}
			else if (SetQuarantine)
			{
				iSendResult = send((SOCKET)ConnectSocket, "SQM TRUE\x0D\x0A", strlen("SQM TRUE\x0D\x0A"), 0);
				if (iSendResult == SOCKET_ERROR || iSendResult <= 0)
				{
					//closesocket(ConnectSocket);
					break;
				}
				else //preferrably read the OK or ERROR here
				{
					SetQuarantine = FALSE;
				}
			}
			else if (UnsetQuarantine)
			{
				iSendResult = send((SOCKET)ConnectSocket, "SQM FALSE\x0D\x0A", strlen("SQM FALSE\x0D\x0A"), 0);
				if (iSendResult == SOCKET_ERROR || iSendResult <= 0)
				{
					//closesocket(ConnectSocket);
					break;
				}
				else //preferrably read the OK or ERROR here
				{
					UnsetQuarantine = FALSE;
				}
			}
			else //just send "OK" in case of received "NOAUR" 
			{
				//fprintf(cf, "Did not rceive AUR!\n");
				//fflush(cf);
				//iSendResult = send((SOCKET)ConnectSocket, "UNKNOWN COMMAND\x0D\x0A", strlen("UNKNOWN COMMAND\x0D\x0A"), 0);

				iSendResult = send((SOCKET)ConnectSocket, "OK\x0D\x0A", strlen("OK\x0D\x0A"), 0);
				if (iSendResult == SOCKET_ERROR || iSendResult <= 0)
				{
					//closesocket(ConnectSocket);
					break;
				}
			}

			///////////////////////////////////////////////////////////////////////////////////////////////////////////////

			/*
			// Process any send() errors here
			if (iSendResult == SOCKET_ERROR)
			{
				//fprintf(debugFile, "send failed with error: %d\n", WSAGetLastError());
				//fflush(debugFile);
				break;
			}
			else
			{
				//fprintf(debugFile, "Bytes sent: %d\n", iSendResult);
				//fflush(debugFile);
				break;
			}
			*/
		}
		else if (iResult == 0)
		{
			//fprintf(cf, "Connection closing...\n");
			//fflush(cf);
			break;
		}
		else
		{
			//fprintf(cf, "recv failed with error: %d\n", WSAGetLastError());
			//fflush(cf);
			break;
		}


	} while (iResult > 0);

	// Cleanup winsock server stuff here
	//cleanup:
	iResult = shutdown((SOCKET)ConnectSocket, SD_SEND);

	if (iResult == SOCKET_ERROR)
	{
	}

	closesocket((SOCKET)ConnectSocket);

	//ReleaseMutex(hIOMutex);

	WSACleanup();
	Sleep(1000);

	//fflush(cf);
	//fclose(cf);

	goto beginsocket;
}

//////////////////////////////////////////////////////////////////////////////////////

int APIENTRY _tWinMain(HINSTANCE hInstance,
                       HINSTANCE hPrevInstance,
                       LPTSTR    lpCmdLine,
                       int       nCmdShow)
{
	ThisInstance = hInstance;

	UNREFERENCED_PARAMETER(hPrevInstance);
	UNREFERENCED_PARAMETER(lpCmdLine);

 	// TODO: Place code here.
	MSG msg;
	HACCEL hAccelTable;

	// Initialize global strings
	LoadString(hInstance, IDS_APP_TITLE, szTitle, MAX_LOADSTRING);
	LoadString(hInstance, IDC_CB2GUI, szWindowClass, MAX_LOADSTRING);
	
	MyRegisterClass(hInstance);

	// Perform application initialization:
	if (!InitInstance (hInstance, nCmdShow))
	{
		return FALSE;
	}

	/////////////////////////////////////////////////////////////////////////////

	if (!MainWindow)
	{
		//MessageBox(NULL, L"Could not open Dialog. MainWindow is NULL!", L"Error", MB_OK);
	}


	//////////////////////////////////////////////////////////////////////////////
	/*
	INT_PTR res = NULL;

	res = DialogBox(hInstance, MAKEINTRESOURCE(IDD_USERRESPONSE), MainWindow, (DLGPROC)UserResponseProc);

	if (res != IDOK && res != IDCANCEL)
	{
		MessageBox(NULL, L"Unknown Dialog return value!", L"Error", MB_OK);  
	}

	if (res == IDOK)
	{
		//ALLOW
		MessageBox(NULL, L"OK", L"Info", MB_OK);
	}
	else
	{
		//BLOCK
		MessageBox(NULL, L"Cancel", L"Info", MB_OK);
	}
	*/
	/////////////////////////////////////////////////////////////////////////////

	//_beginthread(ServeClient, 0, (void*)Client_Socket[0]);
	_beginthread(connectToServer, 0, NULL);

	/////////////////////////////////////////////////////////////////////////////

	hAccelTable = LoadAccelerators(hInstance, MAKEINTRESOURCE(IDC_CB2GUI));

	// Main message loop:
	while (GetMessage(&msg, NULL, 0, 0))
	{
		if (!TranslateAccelerator(msg.hwnd, hAccelTable, &msg))
		{
			TranslateMessage(&msg);
			DispatchMessage(&msg);
		}
	}

	return (int) msg.wParam;
}



//
//  FUNCTION: MyRegisterClass()
//
//  PURPOSE: Registers the window class.
//
//  COMMENTS:
//
//    This function and its usage are only necessary if you want this code
//    to be compatible with Win32 systems prior to the 'RegisterClassEx'
//    function that was added to Windows 95. It is important to call this function
//    so that the application will get 'well formed' small icons associated
//    with it.
//
ATOM MyRegisterClass(HINSTANCE hInstance)
{
	WNDCLASSEX wcex;

	wcex.cbSize = sizeof(WNDCLASSEX);

	wcex.style			= CS_HREDRAW | CS_VREDRAW;
	wcex.lpfnWndProc	= WndProc;
	wcex.cbClsExtra		= 0;
	wcex.cbWndExtra		= 0;
	wcex.hInstance		= hInstance;
	wcex.hIcon          = LoadIcon(hInstance, MAKEINTRESOURCE(IDI_CB2GUI));
	wcex.hCursor		= LoadCursor(NULL, IDC_ARROW);
	wcex.hbrBackground	= (HBRUSH)(COLOR_WINDOW+1);
	wcex.lpszMenuName   = MAKEINTRESOURCE(IDC_CB2GUI);
	wcex.lpszClassName	= szWindowClass;
	wcex.hIconSm		= LoadIcon(wcex.hInstance, MAKEINTRESOURCE(IDI_SMALL));

	return RegisterClassEx(&wcex);
}

//
//   FUNCTION: InitInstance(HINSTANCE, int)
//
//   PURPOSE: Saves instance handle and creates main window
//
//   COMMENTS:
//
//        In this function, we save the instance handle in a global variable and
//        create and display the main program window.
//
BOOL InitInstance(HINSTANCE hInstance, int nCmdShow)
{
   HWND hWnd;
   HICON hMainIcon;

   hInst = hInstance; // Store instance handle in our global variable

   hWnd = CreateWindow(szWindowClass, szTitle, WS_OVERLAPPEDWINDOW,
      CW_USEDEFAULT, 0, CW_USEDEFAULT, 0, NULL, NULL, hInstance, NULL);

   if (!hWnd)
   {
      return FALSE;
   }

   hMainIcon = LoadIcon(hInstance, (LPCTSTR)MAKEINTRESOURCE(IDI_CB2GUI));

   nidApp.cbSize = sizeof(NOTIFYICONDATA); // sizeof the struct in bytes 
   nidApp.hWnd = (HWND) hWnd;              //handle of the window which will process this app. messages 
   nidApp.uID = IDI_CB2GUI;           //ID of the icon that willl appear in the system tray 
   nidApp.uFlags = NIF_ICON | NIF_MESSAGE | NIF_TIP; //ORing of all the flags 
   nidApp.hIcon = hMainIcon; // handle of the Icon to be displayed, obtained from LoadIcon 
   nidApp.uCallbackMessage = WM_USER_SHELLICON; 
   LoadString(hInstance, IDS_APPTOOLTIP,nidApp.szTip,MAX_LOADSTRING);

   Shell_NotifyIcon(NIM_ADD, &nidApp);

   return TRUE;
}

void Init()
{
	// user defined message that will be sent as the notification message to the Window Procedure 
}

//
//  FUNCTION: WndProc(HWND, UINT, WPARAM, LPARAM)
//
//  PURPOSE:  Processes messages for the main window.
//
//  WM_COMMAND	- process the application menu
//  WM_PAINT	- Paint the main window
//  WM_DESTROY	- post a quit message and return
//
//
LRESULT CALLBACK WndProc(HWND hWnd, UINT message, WPARAM wParam, LPARAM lParam)
{
	MainWindow = hWnd;

	int wmId, wmEvent;
    POINT lpClickPoint;

	switch (message)
	{

	case WM_USER_SHELLICON: 
		// systray msg callback 
		switch(LOWORD(lParam)) 
		{   
			case WM_RBUTTONDOWN: 
				UINT uFlag = MF_BYPOSITION|MF_STRING;
				GetCursorPos(&lpClickPoint);
				hPopMenu = CreatePopupMenu();
				InsertMenu(hPopMenu,0xFFFFFFFF,MF_BYPOSITION|MF_STRING,IDM_ABOUT,_T("About"));
				
				if ( bDisable == TRUE )
				{
					uFlag |= MF_GRAYED;
				}
				
				//InsertMenu(hPopMenu,0xFFFFFFFF,uFlag,IDM_TEST2,_T("Test 2")); // Test 2
				//InsertMenu(hPopMenu,0xFFFFFFFF,uFlag,IDM_TEST1,_T("Test 1")); // Test 1				
				//InsertMenu(hPopMenu,0xFFFFFFFF,MF_SEPARATOR,IDM_SEP,_T("SEP"));

				if ( bDisable == TRUE )
				{
					InsertMenu(hPopMenu,0xFFFFFFFF,MF_BYPOSITION|MF_STRING,IDM_ENABLE,_T("Enable Quarantine"));									
				}
				else 
				{
					InsertMenu(hPopMenu,0xFFFFFFFF,MF_BYPOSITION|MF_STRING,IDM_DISABLE,_T("Disable Quarantine"));				
				}
				
				
				//InsertMenu(hPopMenu,0xFFFFFFFF,MF_SEPARATOR,IDM_SEP,_T("SEP"));				
				//InsertMenu(hPopMenu,0xFFFFFFFF,MF_BYPOSITION|MF_STRING,IDM_EXIT,_T("Exit"));
									
				SetForegroundWindow(hWnd);
				TrackPopupMenu(hPopMenu,TPM_LEFTALIGN|TPM_LEFTBUTTON|TPM_BOTTOMALIGN,lpClickPoint.x, lpClickPoint.y,0,hWnd,NULL);
				return TRUE; 

		}
		break;
	case WM_COMMAND:
		wmId    = LOWORD(wParam);
		wmEvent = HIWORD(wParam);
		// Parse the menu selections:
		switch (wmId)
		{
			case IDM_ABOUT:
				DialogBox(hInst, MAKEINTRESOURCE(IDD_ABOUTBOX), hWnd, About);
				//DialogBox(hInst, MAKEINTRESOURCE(IDD_USERRESPONSE), NULL, (DLGPROC)UserResponseProc);
				//DialogBox(hInst, MAKEINTRESOURCE(IDD_USERRESPONSE), hWnd, About);
				break;
			case IDM_TEST1:
				MessageBox(NULL,_T("This is a test for menu Test 1"),_T("Test 1"),MB_OK);
				break;
			case IDM_TEST2:
				MessageBox(NULL,_T("This is a test for menu Test 2"),_T("Test 2"),MB_OK);
				break;
			case IDM_DISABLE:
				bDisable = TRUE;
				UnsetQuarantine = TRUE;
				break;
			case IDM_ENABLE:
				bDisable = FALSE;
				SetQuarantine = TRUE;
				break;
			case IDM_EXIT:
				Shell_NotifyIcon(NIM_DELETE,&nidApp);
				DestroyWindow(hWnd);
				break;
			default:
				return DefWindowProc(hWnd, message, wParam, lParam);
		}
		break;
		/*
	case WM_PAINT:
		hdc = BeginPaint(hWnd, &ps);
		// TODO: Add any drawing code here...
		EndPaint(hWnd, &ps);
		break;*/
	case WM_DESTROY:
		PostQuitMessage(0);
		break;
	default:
		return DefWindowProc(hWnd, message, wParam, lParam);
	}
	return 0;
}

// Message handler for about box.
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
