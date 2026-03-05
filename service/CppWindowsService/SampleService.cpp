
// WINSOCK SERVER INCLUDES & STUFF ///////////////////////////////
#undef UNICODE

#define WIN32_LEAN_AND_MEAN

#include <windows.h>
#include <winsock2.h>
#include <ws2tcpip.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>

// Need to link with Ws2_32.lib
#pragma comment (lib, "Ws2_32.lib")
// #pragma comment (lib, "Mswsock.lib")

#define DEFAULT_BUFLEN 512
#define DEFAULT_PORT "27015"
///////////////////////////////////////////////////////////////////

const unsigned int BUFSIZE    = 1024;
const unsigned int BUFSIZE2   = 8192;
const unsigned int BUFSIZE3   = 128;
const unsigned int LISTS_SIZE = 65536;

// WINSOCK SERVER GLOBALS /////////////////////////////////////////
WSADATA wsaData;
int iResult = 0;

SOCKET ListenSocket = INVALID_SOCKET;
SOCKET ClientSocket = INVALID_SOCKET;

struct addrinfo *result = NULL;
struct addrinfo hints;

int iSendResult = 0;

char recvbuf[DEFAULT_BUFLEN];
char* crecvbuf = recvbuf;

char NL[2];

char lnbuf[DEFAULT_BUFLEN];

char* nlpos = lnbuf;

int  recvbuflen = DEFAULT_BUFLEN;

char sendbuf[DEFAULT_BUFLEN];
int  sendbuflen = DEFAULT_BUFLEN;

char SystemIdToSend[8192];

//////////////////////////////////////////////////////////////////////////////////////

#define SERVICE_NAME   L"WebCamSentinelService"

SERVICE_STATUS_HANDLE m_hServiceStatus = NULL;

//HDEVNOTIFY            m_hDevNotify     = NULL;

//////////////////////////////////////////////////////////////////////////////////////

// DEBUG FILES ///////////////////////////////////////////////////////////////////////
FILE* debugFile  = NULL; //socket thread
FILE* debugFile2 = NULL; //token thread
FILE* debugFile3 = NULL; //token thread sendIOCTL() and files debugging
FILE* debugFile4 = NULL; //quarantine debugging
FILE* debugFile5 = NULL; //WinHTTP logging
FILE* debugFile6 = NULL; //Registry logging
//////////////////////////////////////////////////////////////////////////////////////

//////////////////////////////////////////////////////////////////////////////////////

HANDLE ghUserResponseEvent;

BOOL AwaitingUserResponse = false;

BOOL UserResponse         = false;

BOOL QuarantineMode       = false;

//WCHAR ReturnedPath[1024];

// A string, sent here by the thin client over the socket, that looks like this one:
// L"--WL   Skype.exe,φώτιος.exe   --BL   googletalkplugin.exe  "
//WCHAR ListsString[16384];
WCHAR ListsString[LISTS_SIZE];

///////////////////////////////////////////////////////////////////

//extern DWORD hashLenBuffer;

extern LPSTR pszOutBuffer;

extern HKEY AppKey;

extern WCHAR AppPath[2048];

///////////////////////////////////////////////////////////////////

extern BOOL IS_LOGGED_IN;

extern BOOL NO_WEB_CALLS;

///////////////////////////////////////////////////////////////////

extern WCHAR cb2_guid[BUFSIZE2];

extern WCHAR computer_name[BUFSIZE3];

///////////////////////////////////////////////////////////////////

BOOL ClientConnected = FALSE;

///////////////////////////////////////////////////////////////////

extern char USERNAME[128];
extern char PASSWORD[128];

///////////////////////////////////////////////////////////////////

DWORD TokenThreadID = -1;
HANDLE TokenThreadHandle = NULL;
BOOL TokenThreadRestart = FALSE;

///////////////////////////////////////////////////////////////////

#pragma region Includes
#include "Sentinel.h"
#include "SampleService.h"
#include "ThreadPool.h"
#pragma endregion

//////////////////////////////////////////////////////////////////////////////////////////////////////////

char* memmem(char* buf, int buflen, char* buf2, int buflen2)
{
	int flag = 1;

	//fprintf(debugFile, "memmem called\n");

	for (int i = 0; i < buflen - buflen2; i++)
	{
		for (int j = 0; j < buflen2; j++)
		{
			fprintf(debugFile, "%d - %d\n", buf[i+j], buf2[j]);

			if (buf[i+j] != buf2[j])
			{
				flag = 0;
				break;
			}
		}

		if (flag)
		{
			fprintf(debugFile, "NL found at position %d\n", i);
			return buf + i;
		}
	}

	return NULL;
}


int recvln(int srecvbuflen)
{
	int i = 0;

	do
	{
		//i += recv(ClientSocket, crecvbuf + i, srecvbuflen - i, 0);
		i += recv(ClientSocket, recvbuf, 1, 0);
		if (!i) break;
		lnbuf[i-1] = *recvbuf;
		lnbuf[i] = '\0';
		//fprintf(debugFile, "i is: %d", i);
		//fprintf(debugFile, "recv returned and *recvbuf is %c\n", *recvbuf);
	}
	//while ( !(nlpos = memmem(lnbuf, recvbuflen, NL, 2)) );
	while ( i != 0 && !(nlpos = strstr(lnbuf, "\x0D\x0A")) );

	*nlpos = '\0'; 

	//fprintf(debugFile, "recvln returning with i: %d and nlpos - recvbuf = %d\n", i, (int)(nlpos - lnbuf));

	return i;
}

//////////////////////////////////////////////////////////////////////////////////////////////////////////////


CSampleService::CSampleService(PWSTR pszServiceName, 
                               BOOL fCanStop, 
                               BOOL fCanShutdown, 
                               BOOL fCanPauseContinue)
: CServiceBase(pszServiceName, fCanStop, fCanShutdown, fCanPauseContinue)
{
    m_fStopping = FALSE;

    // Create a manual-reset event that is not signaled at first to indicate 
    // the stopped signal of the service.
    m_hStoppedEvent = CreateEvent(NULL, TRUE, FALSE, NULL);
    if (m_hStoppedEvent == NULL)
    {
        throw GetLastError();
    }
}


CSampleService::~CSampleService(void)
{
    if (m_hStoppedEvent)
    {
        CloseHandle(m_hStoppedEvent);
        m_hStoppedEvent = NULL;
    }
}


void ImpersonateActiveUserAndRun(WCHAR* path, WCHAR* args)
{
	DWORD session_id = -1;
	DWORD session_count = 0;

	WTS_SESSION_INFOA *pSession = NULL;

	//session_id = WTSGetActiveConsoleSessionId();

	if (!WTSEnumerateSessions(WTS_CURRENT_SERVER_HANDLE, 0, 1, &pSession, &session_count))
	{
		FILE* f = fopen("C:\\proxy_error_0.txt", "w");
		fprintf(f, "Could not enumerate sessions!\n");
		fflush(f);
		fclose(f);
		return;
	}
	else
	{
		FILE* f = fopen("C:\\proxy_sessions.txt", "w");
		fprintf(f, "Enumerated %d sessions!\n", session_count);
		fflush(f);
		fclose(f);
	}

	for (int i = 0; i < session_count; i++)
	{
		session_id = pSession[i].SessionId;

		FILE* f = fopen("C:\\proxy_sessions_processed.txt", "a");
		fprintf(f, "Will process session_id = %d\n", session_id);
		fflush(f);
		fclose(f);


		///////////////////////////////////////////////////////////////////////////////////
		// Check that session is connected and is not remote
		WTS_CONNECTSTATE_CLASS wts_connect_state = WTSDisconnected;
		WTS_CONNECTSTATE_CLASS* ptr_wts_connect_state = NULL;

		DWORD bytes_returned = 0;
		if (::WTSQuerySessionInformation(
			WTS_CURRENT_SERVER_HANDLE,
			session_id,
			WTSConnectState,
			reinterpret_cast<LPSTR*>(&ptr_wts_connect_state),
			&bytes_returned))
		{
			//ASSERT(bytes_returned == sizeof(*ptr_wts_connect_state));
			wts_connect_state = *ptr_wts_connect_state;
			::WTSFreeMemory(ptr_wts_connect_state);
			//return (WTSActive == wts_connect_state);
			if (wts_connect_state != WTSActive) continue; //Session is not active so we do not want it
		}
		else
		{
			FILE* f = fopen("C:\\proxy_error_1.txt", "w");
			fprintf(f, "WTSQuerySessionInformation error!\n");
			fflush(f);
			fclose(f);
			continue;
		}


		if (::WTSQuerySessionInformation(
			WTS_CURRENT_SERVER_HANDLE,
			session_id,
			WTSIsRemoteSession,
			NULL,
			NULL))
		{
			FILE* f = fopen("C:\\proxy_error_1b.txt", "w");
			fprintf(f, "Session is not local!\n");
			fflush(f);
			fclose(f);

			continue; //Session is remote so we don't want it
		}

		/////////////////////////////////////////////////////////////////////////////////////

		HANDLE hImpersonationToken;

		if (!WTSQueryUserToken(session_id, &hImpersonationToken))
		{
			FILE* f = fopen("C:\\proxy_error_2.txt", "w");
			fprintf(f, "Could not query user token!\n");
			fflush(f);
			fclose(f);
			continue;
		}


		//Get real token from impersonation token
		DWORD neededSize1 = 0;
		HANDLE *realToken = new HANDLE;
		if (GetTokenInformation(hImpersonationToken, (::TOKEN_INFORMATION_CLASS) TokenLinkedToken, realToken, sizeof(HANDLE), &neededSize1))
		{
			CloseHandle(hImpersonationToken);
			hImpersonationToken = *realToken;
		}
		else
		{
			FILE* f = fopen("C:\\proxy_error_3.txt", "w");
			fprintf(f, "Could not get token information!\n");
			fflush(f);
			fclose(f);
			continue;
		}


		HANDLE hUserToken;

		//DuplicateTokenEx(hTokenNew, MAXIMUM_ALLOWED, NULL, SecurityIdentification, TokenPrimary, &hTokenDup);
		if (!DuplicateTokenEx(hImpersonationToken,
			//0,
			//MAXIMUM_ALLOWED,
			TOKEN_ASSIGN_PRIMARY | TOKEN_ALL_ACCESS | MAXIMUM_ALLOWED,
			NULL,
			SecurityImpersonation,
			TokenPrimary,
			&hUserToken))
		{
			FILE* f = fopen("C:\\proxy_error_4.txt", "w");
			fprintf(f, "Could not duplicate token!\n");
			fflush(f);
			fclose(f);
			continue;
		}

		//CloseHandle(hImpersonationToken);


		/*
		////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
		// Extract user name from user token (this version NOT working!)
		// This just prints out the token user name for information purposes.
		// The user name is not actually needed or used in the present logic
		// THIS DOES NOT SEEM TO WORK WELL WHEN USED IN A SERVICE - USE WTSQuerySessionInformation() INSTEAD

		DWORD neededSize2 = 0;
		//TOKEN_USER tu;

		if (GetTokenInformation(hImpersonationToken, (::TOKEN_INFORMATION_CLASS) TokenUser, NULL, neededSize2, &neededSize2))
		{

		}
		else
		{
		FILE* f = fopen("C:\\proxy_error_4.3.txt", "w");
		fprintf(f, "Could not get token user name size with error %d!\n", GetLastError());
		fflush(f);
		fclose(f);
		}


		PTOKEN_USER pTU = (PTOKEN_USER)GlobalAlloc(GPTR, neededSize2);

		if (GetTokenInformation(hImpersonationToken, (::TOKEN_INFORMATION_CLASS) TokenUser, pTU, neededSize2, &neededSize2))
		{
		//HANDLE hToken;
		PTOKEN_GROUPS pGroupInfo;
		SID_NAME_USE SidType;
		char lpName[MAX_NAME];
		char lpDomain[MAX_NAME];
		//PSID pSID = NULL;
		//SID_IDENTIFIER_AUTHORITY SIDAuth = SECURITY_NT_AUTHORITY;

		DWORD dwSize = MAX_NAME;

		if (!LookupAccountSid(NULL, pTU->User.Sid, lpName, &dwSize, lpDomain, &dwSize, &SidType))
		{
		DWORD dwResult = GetLastError();

		if (dwResult == ERROR_NONE_MAPPED)
		strcpy_s(lpName, dwSize, "NONE_MAPPED");
		else
		{
		FILE* f = fopen("C:\\proxy_user_error.txt", "a");
		fprintf(f, "LookupAccountSid Error %u\n", GetLastError());
		fflush(f);
		fclose(f);
		}

		FILE* f2 = fopen("C:\\proxy_user.txt", "a");
		fprintf(f2, "Impersonated user is: %s\n", lpName);
		fflush(f2);
		fclose(f2);
		}

		GlobalFree(pTU);
		}
		else
		{
		GlobalFree(pTU);

		FILE* f = fopen("C:\\proxy_error_4.5.txt", "w");
		fprintf(f, "Could not get token user name with error %d!\n", GetLastError());
		fflush(f);
		fclose(f);
		}

		////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
		*/


		//////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
		// Get user name of this process
		//LPTSTR pUserName = NULL;
		WCHAR* pUserName;
		DWORD user_name_len = 0;

		if (WTSQuerySessionInformationW(WTS_CURRENT_SERVER_HANDLE, session_id, WTSUserName, &pUserName, &user_name_len))
		{
			FILE* f = fopen("C:\\proxy_user_name.txt", "a");
			fprintf(f, "User name is: %S\n", pUserName);
			fflush(f);
			fclose(f);
		}

		//Free memory                         
		if (pUserName) WTSFreeMemory(pUserName);

		//////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////


		FILE* f3 = fopen("C:\\proxy_impersonations.txt", "a");
		fprintf(f3, "Will attempt to impersonate user for session_id = %d!\n", session_id);
		fflush(f3);
		fclose(f3);

		//hUserToken = hImpersonationToken;
		ImpersonateLoggedOnUser(hUserToken);
		//ImpersonateLoggedOnUser(hImpersonationToken);


		FILE* f4 = fopen("C:\\proxy_run.txt", "a");
		fprintf(f4, "Will attempt to run proxy setter with impersonation for session_id = %d!\n", session_id);
		fflush(f4);
		fclose(f4);

		/////////////////////////////////////////////////////////////////////////////////////////////////////////////
		//Call ProxySetter here
		//ShellExecuteAsynched(L"runas", path, args, AppPath, SW_HIDE);

		/*
		LPVOID *lpEnvironment = NULL;

		if (!CreateEnvironmentBlock(lpEnvironment, hUserToken, FALSE))
		{
		FILE* f = fopen("C:\\proxy_error_5.txt", "w");
		fprintf(f, "Could not create environment block!\n");
		fflush(f);
		fclose(f);
		continue;
		}

		STARTUPINFOW si;
		PROCESS_INFORMATION pi;

		ZeroMemory(&si, sizeof(si));
		si.cb = sizeof(si);
		si.lpDesktop = L"winsta0\\default";

		ZeroMemory(&pi, sizeof(pi));

		// Start the child process.
		if (!CreateProcessAsUserW(
		hUserToken,            // client's access token
		NULL,              // file to execute
		AppPathCat(L"ProxySetter.exe"),     // command line
		NULL,              // pointer to process SECURITY_ATTRIBUTES
		NULL,              // pointer to thread SECURITY_ATTRIBUTES
		FALSE,             // handles are not inheritable
		//NORMAL_PRIORITY_CLASS | CREATE_NEW_CONSOLE,   // creation flags
		//NORMAL_PRIORITY_CLASS | CREATE_NEW_CONSOLE | CREATE_UNICODE_ENVIRONMENT,   // creation flags
		NORMAL_PRIORITY_CLASS | CREATE_UNICODE_ENVIRONMENT,   // creation flags
		//NULL,              // pointer to new environment block
		lpEnvironment,
		AppPath,              // name of current directory
		&si,               // pointer to STARTUPINFO structure
		&pi                // receives information about new process
		))
		{
		FILE* f = fopen("C:\\SetProxy.txt", "w");
		fprintf(f, "Could not run SetProxy.exe!\n");
		fflush(f);
		fclose(f);
		}
		else
		{
		FILE* f = fopen("C:\\SetProxy.txt", "w");
		fprintf(f, "Successfully run SetProxy.exe!\n");
		fflush(f);
		fclose(f);
		}
		*/

		STARTUPINFOW StartupInfo;
		GetStartupInfoW(&StartupInfo);
		StartupInfo.cb = sizeof(STARTUPINFOW);
		//StartupInfo.lpDesktop = "winsta0\\default";

		PROCESS_INFORMATION processInfo;

		SECURITY_ATTRIBUTES Security1;
		Security1.nLength = sizeof SECURITY_ATTRIBUTES;

		SECURITY_ATTRIBUTES Security2;
		Security2.nLength = sizeof SECURITY_ATTRIBUTES;

		void* lpEnvironment = NULL;

		// Get all necessary environment variables of logged in user
		// to pass them to the process
		BOOL resultEnv = CreateEnvironmentBlock(&lpEnvironment, hUserToken, FALSE);
		if (!resultEnv)
		{
			DWORD dw = GetLastError();
			FILE* f = fopen("C:\\ProxyError.txt", "a");
			fprintf(f, "Could not create env block. Last error: %d!\n", dw);
			fflush(f);
			fclose(f);
			continue;
		}

		WCHAR PP[1024]; //path and parameters
		ZeroMemory(PP, 1024 * sizeof WCHAR);
		wcscpy(PP, path);
		if (args)
		{
			wcscat(PP, L" ");
			wcscat(PP, args);
		}

		// Start the process on behalf of the current user 
		BOOL result = CreateProcessAsUserW(hUserToken,
			NULL,
			//AppPathCat(L"ProxySetter.exe"),
			//"C:\\ProgramData\\OTP\\ProxySetter.exe set",
			PP,
			//&Security1,
			//&Security2,
			NULL,
			NULL,
			FALSE,
			//CREATE_NO_WINDOW | NORMAL_PRIORITY_CLASS | CREATE_UNICODE_ENVIRONMENT | CREATE_NEW_CONSOLE | DETACHED_PROCESS,
			//NORMAL_PRIORITY_CLASS | CREATE_UNICODE_ENVIRONMENT | CREATE_NEW_CONSOLE, // | DETACHED_PROCESS,
			NORMAL_PRIORITY_CLASS | CREATE_NEW_CONSOLE,
			//lpEnvironment,
			NULL,
			//"C:\\ProgramData\\OTP",
			NULL,
			&StartupInfo,
			&processInfo);

		if (!result)
		{
			DWORD dw = GetLastError();
			FILE* f = fopen("C:\\ProxyError.txt", "a");
			fprintf(f, "Could not create process as user. Last error: %d!\n", dw);
			fflush(f);
			fclose(f);
		}
		else
		{
			DWORD dw = GetLastError();
			FILE* f = fopen("C:\\ProxySuccess.txt", "a");
			fprintf(f, "Successfully created process as user. Last error: %d!\n", dw);
			fflush(f);
			fclose(f);
			//Sleep(20000);
		}

		DestroyEnvironmentBlock(lpEnvironment);

		/////////////////////////////////////////////////////////////////////////////////////////////////////////////

		CloseHandle(hImpersonationToken);
		CloseHandle(hUserToken);
		CloseHandle(realToken);

		RevertToSelf();
	}

	WTSFreeMemory(pSession);
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

//GUID_DEVINTERFACE_IMAGE {6BDD1FC6-810F-11D0-BEC7-08002BE2092F}
//DEFINE_GUID(GUID_CLASS_STORAGE_VOLUME, 0x53F5630DL, 0xB6BF, 0x11D0, 0x94, 0xF2, 0x00, 0xA0, 0xC9, 0x1E, 0xFB, 0x8B);
//DEFINE_GUID(GUID_DEVINTERFACE_IMAGE, 0x6BDD1FC6, 0x810F, 0x11D0, 0xBE, 0xC7, 0x08, 0x00, 0x2B, 0xE2, 0x09, 0x2F);

/*
unsigned long __stdcall DeviceEventNotify(DWORD evtype, PVOID evdata)
{
	FILE* f = fopen("C:\\device_events.txt", "a");

	switch (evtype)
	{
	case DBT_DEVICEREMOVECOMPLETE:
		OutputDebugString("Device Removal");

		fprintf(f, "Device Removal\n");
		fflush(f);

		break;

	case DBT_DEVICEARRIVAL:
		OutputDebugString("Device Arrival");

		fprintf(f, "Device Arrival\n");
		fflush(f);

		ShellExecuteAsynched(L"runas", AppPathCat(L"\\restart-service.bat"), NULL, AppPath, SW_HIDE);

		break;
	}

	fclose(f);

	return 0;
}


DWORD WINAPI HandlerEx(DWORD dwOpcode, DWORD evtype, LPVOID evdata, LPVOID Context)
{
	FILE* f = fopen("C:\\device_events.txt", "a");
	fprintf(f, "HandlerEx called!\n");
	fflush(f);
	fclose(f);

	switch (dwOpcode)
	{
	case SERVICE_CONTROL_STOP:
		UnregisterDeviceNotification(m_hDevNotify);
		break;
	case SERVICE_CONTROL_PAUSE:
		break;
	case SERVICE_CONTROL_CONTINUE:
		break;
	case SERVICE_CONTROL_INTERROGATE:
		break;
	case SERVICE_CONTROL_SHUTDOWN:
		break;
	case SERVICE_CONTROL_DEVICEEVENT:
		OutputDebugString("SERVICE_CONTROL_DEVICEEVENT");

		f = fopen("C:\\device_events.txt", "a");
		fprintf(f, "SERVICE_CONTROL_DEVICEEVENT received!\n");
		fflush(f);
		fclose(f);

		DeviceEventNotify(evtype, evdata);
		break;
	default:
		;
	}

	return NO_ERROR;
}
*/

//
//   FUNCTION: CSampleService::OnStart(DWORD, LPWSTR *)
//
//   PURPOSE: The function is executed when a Start command is sent to the 
//   service by the SCM or when the operating system starts (for a service 
//   that starts automatically). It specifies actions to take when the 
//   service starts. In this code sample, OnStart logs a service-start 
//   message to the Application log, and queues the main service function for 
//   execution in a thread pool worker thread.
//
//   PARAMETERS:
//   * dwArgc   - number of command line arguments
//   * lpszArgv - array of command line arguments
//
//   NOTE: A service application is designed to be long running. Therefore, 
//   it usually polls or monitors something in the system. The monitoring is 
//   set up in the OnStart method. However, OnStart does not actually do the 
//   monitoring. The OnStart method must return to the operating system after 
//   the service's operation has begun. It must not loop forever or block. To 
//   set up a simple monitoring mechanism, one general solution is to create 
//   a timer in OnStart. The timer would then raise events in your code 
//   periodically, at which time your service could do its monitoring. The 
//   other solution is to spawn a new thread to perform the main service 
//   functions, which is demonstrated in this code sample.
//
void CSampleService::OnStart(DWORD dwArgc, LPWSTR *lpszArgv)
{
    // Log a service start message to the Application log.
    WriteEventLogEntry(L"CppWindowsService in OnStart", EVENTLOG_INFORMATION_TYPE);

	FILE* f = fopen("C:\\notifications.txt", "w");
	fprintf(f, "Service starting...\n");
	fflush(f);
	fclose(f);

	//C:\\ProgramData\\WebCamSentinel\\logs\\

	// Open debug files
	debugFile = _wfopen(AppPathCat(L"C:\\winsock-debug.txt"), L"w");
	//debugFile  = _wfopen(AppPathCat(L"\\logs\\winsock-debug.txt"), L"w");
	
	debugFile2 = _wfopen(AppPathCat(L"C:\\deviceio-debug.txt"), L"w");
	//debugFile2 = _wfopen(AppPathCat(L"\\logs\\deviceio-debug.txt"), L"w");
	
	debugFile3 = _wfopen(AppPathCat(L"C:\\files-debug.txt"), L"wt, ccs=UNICODE");
	//debugFile3 = _wfopen(AppPathCat(L"\\logs\\files-debug.txt"), L"wt, ccs=UNICODE");
	//debugFile3 = _wfopen(L"C:\\Program Files\\WebCamSentinel\\files-debug.txt", L"wt, ccs=UNICODE");
	
	debugFile4 = _wfopen(AppPathCat(L"C:\\quarantine-debug.txt"), L"wt, ccs=UNICODE");
	//debugFile4 = _wfopen(AppPathCat(L"\\logs\\quarantine-debug.txt"), L"wt, ccs=UNICODE");
	
	debugFile5 = _wfopen(AppPathCat(L"C:\\winhttp-debug.txt"), L"w");
	//debugFile5 = _wfopen(AppPathCat(L"\\winhttp-debug.txt"), L"wt, ccs=UTF-8");
	//debugFile5 = _wfopen(AppPathCat(L"\\logs\\winhttp-debug.txt"), L"w");
	
	debugFile6 = _wfopen(AppPathCat(L"C:\\registry-debug.txt"), L"w");
	//debugFile6 = _wfopen(AppPathCat(L"\\logs\\registry-debug.txt"), L"w");

	
	if (!regGetAppPath(AppPath))
	{
		fprintf(debugFile6, "Could not get the AppPath from registry!\n");
		fprintf(debugFile6, "SERVICE WILL STOP!!\n");
		fflush(debugFile6);

		CSampleService::Stop();
	}
	else
	{
		//fwprintf(debugFile3, L"%s\n", AppPathCat(L"\\logs\\winsock-debug.txt"));
		fprintf(debugFile6, "%s\n", "Got AppPath from registry!\n");
		fflush(debugFile6);
	}

	
	if (!readGenerateGUID())
	{
		//CSampleService::Stop();
		NO_WEB_CALLS = TRUE;
		fprintf(debugFile6, "Could not create or open CAMBLOCKER2 key in registry!\n");
		fflush(debugFile6);
	}
	else
	{
		fprintf(debugFile6, "%s\n", "Successfully created or opened CAMBLOCKER2 key in registry!\n");
		fflush(debugFile6);
	}

	DWORD cn_len = BUFSIZE3;

	if (!GetComputerNameW(computer_name, &cn_len))
	{
		//If NetBIOS computer name can't be retieved use CB2 GUID of this computer if is available from previous call
		if (!NO_WEB_CALLS) wcscpy(computer_name, cb2_guid);
		fprintf(debugFile6, "%s\n", "Could not get computer name - set cvomputer name to GUID!\n");
		fflush(debugFile6);
	}
	else
	{
		fprintf(debugFile6, "%s\n", "Successfully got computer name!\n");
		fflush(debugFile6);
	}


	if (!NO_WEB_CALLS)
	{
		if (!RegisterDevice(cb2_guid))
		{
			NO_WEB_CALLS = TRUE;
			fprintf(debugFile6, "%s\n", "Could not register device!\n");
			fflush(debugFile6);
		}
		else
		{
			fprintf(debugFile6, "%s\n", "Successfully registered device!\n");
			fflush(debugFile6);
		}
	}


	if (!NO_WEB_CALLS)
	{
		if (!BuildList())
		{
			NO_WEB_CALLS = TRUE;
			fprintf(debugFile6, "%s\n", "Could not build list of apps from the web service!\n");
			fflush(debugFile6);
		}
		else
		{
			fprintf(debugFile6, "%s\n", "Successfully built app list from the web service!\n");
			fflush(debugFile6);
		}
	}
	else
	{
		if (!getListFromRegistry())
		{
			fprintf(debugFile6, "%s\n", "Could not get list of apps from registry - service will terminate!\n");
			fflush(debugFile6);
			CSampleService::Stop();
		}
		else
		{
			fprintf(debugFile6, "%s\n", "Successfully got list of apps from registry!\n");
			fflush(debugFile6);
		}
	}
	

	////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

	/*
	//m_hServiceStatus = RegisterServiceCtrlHandlerEx(m_szServiceName, (LPHANDLER_FUNCTION_EX)_Handler, 0);
	m_hServiceStatus = RegisterServiceCtrlHandlerExW(SERVICE_NAME, (LPHANDLER_FUNCTION_EX)HandlerEx, 0);

	if (m_hServiceStatus == NULL)
	{
		//return;
		FILE* f = fopen("C:\\device_events.txt", "a");
		fprintf(f, "m_hServiceStatus = NULL\n");
		fflush(f);
		fclose(f);
	}
	else
	{
	
		//Register for USB events here
		DEV_BROADCAST_DEVICEINTERFACE NotificationFilter;
		
		ZeroMemory(&NotificationFilter, sizeof(NotificationFilter));
		NotificationFilter.dbcc_size = sizeof(DEV_BROADCAST_DEVICEINTERFACE);
		NotificationFilter.dbcc_devicetype = DBT_DEVTYP_DEVICEINTERFACE;

		//memcpy( &(NotificationFilter.dbcc_classguid), &(GUID_DEVINTERFACE_CDROM), sizeof(struct _GUID));
		memcpy(&(NotificationFilter.dbcc_classguid), &(GUID_DEVINTERFACE_IMAGE), sizeof(struct _GUID));

		m_hDevNotify = RegisterDeviceNotification(m_hServiceStatus, &NotificationFilter, DEVICE_NOTIFY_SERVICE_HANDLE | DEVICE_NOTIFY_ALL_INTERFACE_CLASSES);
		//m_hDevNotify = RegisterDeviceNotification(m_hServiceStatus, &NotificationFilter, DEVICE_NOTIFY_SERVICE_HANDLE);

		FILE* f = fopen("C:\\device_events.txt", "a");
		fprintf(f, "Registered service for notifications!\n");
		fflush(f);
		fclose(f);
	}
	*/
	////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

	FindKillProcess(L"WCSDialog.exe");
	Sleep(3000);

	ImpersonateActiveUserAndRun(L"C:\\ProgramData\\WebCamSentinel\\WCSDialog.exe", NULL);
	Sleep(3000);

	////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

    // Start service threads
    CThreadPool::QueueUserWorkItem(&CSampleService::ServiceWorkerThread, this);
	CThreadPool::QueueUserWorkItem(&CSampleService::ServiceSocketThread, this);
	CThreadPool::QueueUserWorkItem(&CSampleService::ServiceTokenThread,  this);
}


//
//   FUNCTION: CSampleService::ServiceWorkerThread(void)
//
//   PURPOSE: The method performs the main function of the service. It runs 
//   on a thread pool worker thread.
//
void CSampleService::ServiceWorkerThread(void)
{
    // Periodically check if the service is stopping.
    while (!m_fStopping)
    {
        // Perform main service function here...

        ::Sleep(2000);  // Simulate some lengthy operations.
    }

    // Signal the stopped event.
    SetEvent(m_hStoppedEvent);
}

void CSampleService::ServiceTokenThread(void)
{
	FILE* f = fopen("C:\\tokenthread.txt", "a");
	fprintf(f, "Token thread start!\n");
	fflush(f);
	fclose(f);

	TokenThreadRestart = FALSE;
	TokenThreadID = GetCurrentThreadId();
	TokenThreadHandle = GetCurrentThread();

	CHAR devpaths[99][1024];
	UINT  dpcount = 0;
	//char argument[1024];

	// Open debug file
	//debugFile2 = fwopen(AppPathCat(L"\\deviceio-debug.txt"), "w");

	///////////////////////////////////////////////////////////////

    // Create a manual-reset event object. This thread waits on this
    // object to be signaled by the socket thread when it receives
	// the user response

    ghUserResponseEvent = CreateEvent( 
										NULL,                      // default security attributes
										TRUE,                      // manual-reset event
										FALSE,                     // initial state is nonsignaled
										TEXT("UserResponseEvent")  // object name
									 ); 

    if (ghUserResponseEvent == NULL)
    { 
        fprintf(debugFile2, "CreateEvent failed (%d)\n", GetLastError());
        return;
    }

	//////////////////////////////////////////////////////////////
	//Initialize driver

	sendIOCTL(5, debugFile4); //set quarantine to FALSE/OFF (in case it is on)

	Sleep(2000);

	//We do not need file reading any more
	//if ( readUTF8FileToWString(ListsString) ) //init lists (WL & BL) from thin client file
	sendIOCTL(0, debugFile4);

	//////////////////////////////////////////////////////////////

	//printf("Starting...\n");
	
	HDEVINFO hDevInfo = SetupDiGetClassDevs( &KSCATEGORY_VIDEO_INTERFACE_CLASS_GUID, NULL, NULL, DIGCF_DEVICEINTERFACE | DIGCF_PRESENT);
	
	HDEVINFO hDevInfo2 = SetupDiGetClassDevs( &GENERIC_WEBCAM_INTERFACE_CLASS_GUID, NULL, NULL, DIGCF_DEVICEINTERFACE | DIGCF_PRESENT);
	
    if(hDevInfo == INVALID_HANDLE_VALUE && hDevInfo2 == INVALID_HANDLE_VALUE)
    {
		fprintf(debugFile2, "Could not get any HDEVINFO\n");
        //ShowError(TEXT("_tmain"));
		return;
    }

	if (hDevInfo != INVALID_HANDLE_VALUE)
	{
		//printf("Got HDEVINFO!\n");

		std::vector<SP_INTERFACE_DEVICE_DATA> interfaces;

		for (DWORD i = 0; true; ++i)
		{
			SP_DEVINFO_DATA devInfo;
			devInfo.cbSize = sizeof(SP_DEVINFO_DATA);

			BOOL succ = SetupDiEnumDeviceInfo(hDevInfo, i, &devInfo);

			if (GetLastError() == ERROR_NO_MORE_ITEMS)
			{
				//printf("1: SetupDiEnumDeviceInfo(): No more items at %d\n", i);
				break;
			}

			if (!succ) continue;

			SP_INTERFACE_DEVICE_DATA ifInfo;
			ifInfo.cbSize = sizeof(SP_INTERFACE_DEVICE_DATA);

			//if (TRUE != SetupDiEnumDeviceInterfaces(hDevInfo, &devInfo,  &(WLFILTER_INTERFACE_GUID), 0, &ifInfo))
			if (TRUE != SetupDiEnumDeviceInterfaces(hDevInfo, &devInfo,  &(KSCATEGORY_VIDEO_INTERFACE_CLASS_GUID), 0, &ifInfo))
			{
				if (GetLastError() != ERROR_NO_MORE_ITEMS)
				{
					//printf("2: SetupDiEnumDeviceInterfaces(): No more items at %d\n", i);
					break;
				}
			}

			interfaces.push_back(ifInfo);

			//printf("Pushed an interface in!\n");

			//_tprintf(L"GUID Data: %lx %lx %lx %lx\n", ifInfo.InterfaceClassGuid.Data1, ifInfo.InterfaceClassGuid.Data2,
													 // ifInfo.InterfaceClassGuid.Data3, ifInfo.InterfaceClassGuid.Data4 );
		}

		std::vector<SP_INTERFACE_DEVICE_DETAIL_DATA*> devicePaths;
    
		for (size_t i = 0; i < interfaces.size(); ++i)
		{
			DWORD requiredSize = 0;

			SetupDiGetDeviceInterfaceDetail(hDevInfo, &(interfaces.at(i)), NULL, NULL, &requiredSize, NULL);
			SP_INTERFACE_DEVICE_DETAIL_DATA* data = (SP_INTERFACE_DEVICE_DETAIL_DATA*) malloc(requiredSize);

			assert(data);

			data->cbSize = sizeof(SP_INTERFACE_DEVICE_DETAIL_DATA);

			if (!SetupDiGetDeviceInterfaceDetail(hDevInfo, &(interfaces.at(i)), data, requiredSize, NULL, NULL))
			{
				//printf("Could not get device interface detail!\n");
				continue;
			}

			devicePaths.push_back(data);

			//printf("Pushed an interface detail in!\n");

			//_tprintf(L"Found device path is: %s\n", data->DevicePath);
			strcpy(devpaths[dpcount++], data->DevicePath);
		}

	}

	///////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
	
	if (hDevInfo != INVALID_HANDLE_VALUE)
	{
		//printf("Starting 2...\n");

		std::vector<SP_INTERFACE_DEVICE_DATA> interfaces2;

		for (DWORD i = 0; true; ++i)
		{
			SP_DEVINFO_DATA devInfo;
			devInfo.cbSize = sizeof(SP_DEVINFO_DATA);

			BOOL succ = SetupDiEnumDeviceInfo(hDevInfo2, i, &devInfo);

			if (GetLastError() == ERROR_NO_MORE_ITEMS)
			{
				//printf("1: SetupDiEnumDeviceInfo(): No more items at %d\n", i);
				break;
			}

			if (!succ) continue;

			SP_INTERFACE_DEVICE_DATA ifInfo;
			ifInfo.cbSize = sizeof(SP_INTERFACE_DEVICE_DATA);

			if (TRUE != SetupDiEnumDeviceInterfaces(hDevInfo2, &devInfo,  &(GENERIC_WEBCAM_INTERFACE_CLASS_GUID), 0, &ifInfo))
			{
				if (GetLastError() != ERROR_NO_MORE_ITEMS)
				{
					//printf("2: SetupDiEnumDeviceInterfaces(): No more items at %d\n", i);
					break;
				}
			}

			interfaces2.push_back(ifInfo);

			//printf("Pushed an interface in!\n");

			//_tprintf(L"GUID Data: %lx %lx %lx %lx\n", ifInfo.InterfaceClassGuid.Data1, ifInfo.InterfaceClassGuid.Data2,
													  //ifInfo.InterfaceClassGuid.Data3, ifInfo.InterfaceClassGuid.Data4 );
		}

		std::vector<SP_INTERFACE_DEVICE_DETAIL_DATA*> devicePaths2;
    
		for (size_t i = 0; i < interfaces2.size(); ++i)
		{
			DWORD requiredSize = 0;

			SetupDiGetDeviceInterfaceDetail(hDevInfo2, &(interfaces2.at(i)), NULL, NULL, &requiredSize, NULL);
			SP_INTERFACE_DEVICE_DETAIL_DATA* data = (SP_INTERFACE_DEVICE_DETAIL_DATA*) malloc(requiredSize);

			assert(data);

			data->cbSize = sizeof(SP_INTERFACE_DEVICE_DETAIL_DATA);

			if (!SetupDiGetDeviceInterfaceDetail(hDevInfo2, &(interfaces2.at(i)), data, requiredSize, NULL, NULL))
			{
				//printf("Could not get device interface detail!\n");
				continue;
			}

			devicePaths2.push_back(data);

			//printf("Pushed an interface detail in!\n");

			//_tprintf(L"Found device path is: %s\n", data->DevicePath);
			//_tcscpy(devpaths[dpcount++], data->DevicePath);
			strcpy(devpaths[dpcount++], data->DevicePath);
		}

	}

	fflush(debugFile2);

	/////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

    //HANDLE hFile;
    DWORD dwReturn;
	HANDLE hDevice = INVALID_HANDLE_VALUE;  // handle to the device to be accessed
	DWORD bytesReturned = 0;
    
	WCHAR outBuffer[1024];
	//outBuffer[0] = L'\0';
	ZeroMemory(outBuffer, 1024 * sizeof WCHAR);

	WCHAR inBuffer[1024];
	//inBuffer[0] = L'\0';
	ZeroMemory(inBuffer, 1024 * sizeof WCHAR);

	//printf("dpcount is: %d\n", dpcount);
	

	for (UINT i = 0; i < dpcount; i++)
	{
		hDevice = CreateFileA(devpaths[i],                        // device to open
							  //GENERIC_READ | GENERIC_WRITE,     // access type
							  FILE_SHARE_READ | FILE_SHARE_WRITE, // access type
							  0,                                  // share mode (0 is exclusive)
							  NULL,                               // default security attributes
							  OPEN_EXISTING,                      // disposition
							  0,                                  // file attributes 
							  NULL);                              // do not copy file attributes

		if (hDevice != INVALID_HANDLE_VALUE)
		{
			i = dpcount;

			BOOL dicRet = FALSE;

			while (!m_fStopping && !QuarantineMode) //driver interaction loop, breaks when service is stopping 
			{
				fprintf(debugFile2, "Awaiting driver notifications...\n");
				fflush(debugFile2);

				FILE* f = fopen("C:\\notifications.txt", "w");
				fprintf(f, "Awaiting driver notifications...\n");
				fflush(f);

				dicRet = DeviceIoControl(	
											hDevice,                                   // device to be queried
											IOCTL_WLFILTER_BUFFERED_IO_TOKEN,          // operation to perform
											inBuffer,                                  // input buffer
											1024 * sizeof(WCHAR),                      // size of input buffer
											outBuffer,                                 // output buffer
											1024 * sizeof(WCHAR),                      // size of output buffer
											&bytesReturned,                            // # bytes returned
											(LPOVERLAPPED) NULL                        // synchronous I/O
							             );

				fprintf(debugFile2, "DeviceIoControl returned!\n");
				fprintf(f, "DeviceIoControl returned!\n");
				fflush(f);

			ProcessIO:

				// Check if proper response request was returned
				//if (dicRet && bytesReturned > 0 && wcslen(outBuffer))
				if (!dicRet)
				{
					fprintf(f, "Non user-request token received: DeviceIoControl failed, was cancelled or has no payload!\n");
					fprintf(f, "dicRet = %d, bytesReturned = %d, wcslen(outBuffer) = %d\n", dicRet, bytesReturned, wcslen(outBuffer));
					fflush(f);
					
					ResetEvent(ghUserResponseEvent);

					AwaitingUserResponse = FALSE;

					//wcscpy(inBuffer, L"ALLOW?");

					//QuarantineMode = TRUE;

					fprintf(debugFile2, "Non user-request token received: DeviceIoControl failed, was cancelled or has no payload!\n");
					fprintf(debugFile2, "dicRet = %d, bytesReturned = %d, wcslen(outBuffer) = %d\n", dicRet, bytesReturned, wcslen(outBuffer));
				}
				
				else if (bytesReturned > 0 && ClientConnected)
				{
					//ResetEvent(ghUserResponseEvent);

					//AwaitingUserResponse = FALSE;

					//wcscpy(inBuffer, L"ALLOW?");

					
					//wcscpy(ReturnedPath, outBuffer);
					//writeByteStream(outBuffer);
					writeWStringToUTF8File(outBuffer);
				
				WaitForUserResponse:

					AwaitingUserResponse = TRUE;

					fprintf(f, "Will wait for user response...\n");
					fflush(f);

					dwReturn = WaitForSingleObject(
													ghUserResponseEvent,    // handle to event we're waiting for
													//INFINITE              // wait forever - could block our system if the client crashed
													30000                   // wait for 30 seconds
												  );

					if (dwReturn == WAIT_OBJECT_0) // if we get a response relay it to the driver
					{
						fprintf(f, "Got response from user: %d\n", UserResponse);
						fflush(f);

						ResetEvent(ghUserResponseEvent);

						AwaitingUserResponse = FALSE;

						switch (UserResponse)
						{
							case FALSE:
								wcscpy(inBuffer, L"BLOCK?");
								break;
							case TRUE:
								wcscpy(inBuffer, L"ALLOW?");
								break;
							default:
								wcscpy(inBuffer, L"ALLOW?"); //probably client malfunction, so allow
						}
						
					}
					else // if we get a timeout just allow the request as we may have a client malfunction
					{
						fprintf(f, "Timeout or other error while waiting for user response!\n");
						fflush(f);
					
						ResetEvent(ghUserResponseEvent);

						AwaitingUserResponse = FALSE;

						wcscpy(inBuffer, L"ALLOW?");
					}

					//wcscat(inBuffer, outBuffer);
					//outBuffer[0] = L'\0';
					
				}
				
				else if (!ClientConnected)
				{
					//MessageBox(NULL, "It seems CamBlocker GUI client is not running.\nWill allow camera access request!", "Info", MB_OK);
					fprintf(f, "It seems CamBlocker GUI client is not running.Will allow camera access request!\n");
					fflush(f);

					/////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
					//Kill and relaunch GUI with user impersonation here

					FindKillProcess(L"WCSDialog.exe");
					Sleep(3000);

					ImpersonateActiveUserAndRun(L"C:\\ProgramData\\WebCamSentinel\\WCSDialog.exe", NULL);
					Sleep(3000);

					goto ProcessIO;
					/////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

					//ResetEvent(ghUserResponseEvent);

					//AwaitingUserResponse = FALSE;

					//wcscpy(inBuffer, L"ALLOW?");
				}
				
				
				else //Unknown type of error, just allow the request
				{
					ResetEvent(ghUserResponseEvent);

					AwaitingUserResponse = FALSE;

					//Sleep(2000);

					wcscpy(inBuffer, L"ALLOW?");
					//wcscpy(inBuffer, L"BLOCK?");
				}
				
				wcscat(inBuffer, outBuffer);
				outBuffer[0] = L'\0';

				fflush(debugFile2);
				fflush(f);
				fclose(f);
			}

			CloseHandle(hDevice);
		}
		else
		{
			//ShowError(TEXT("_tmain"));
			fprintf(debugFile2, "Could not find device!\n");
			continue;
		}

	}
	

	if (QuarantineMode) fprintf(debugFile2, "Quarantine mode detected!\n");

	fprintf(debugFile2, "Token thread terminated!\n");
	
	fflush(debugFile2);

	//fclose(debugFile2);
}

void CSampleService::ServiceSocketThread(void)
{
	BOOL bRes  = FALSE;
	CHAR* sRes = NULL;

	while(!m_fStopping)
	{
		fprintf(debugFile, "--------------------------------------------------------------------------\n");
		fflush(debugFile);

		ClientConnected = FALSE;

		// Initialize Winsock
		iResult = WSAStartup(MAKEWORD(2,2), &wsaData);
		if (iResult != 0) {
			fprintf(debugFile, "WSAStartup failed with error: %d\n", iResult);
			fflush(debugFile);
			return;
		}

		ZeroMemory(&hints, sizeof(hints));
		hints.ai_family = AF_INET;
		hints.ai_socktype = SOCK_STREAM;
		hints.ai_protocol = IPPROTO_TCP;
		hints.ai_flags = AI_PASSIVE;

		// Resolve the server address and port
		iResult = getaddrinfo(NULL, DEFAULT_PORT, &hints, &result);
		if ( iResult != 0 ) {
			fprintf(debugFile, "getaddrinfo failed with error: %d\n", iResult);
			fflush(debugFile);
			goto cleanup3;
		}

		// Create a SOCKET for connecting to server
		ListenSocket = socket(result->ai_family, result->ai_socktype, result->ai_protocol);
		if (ListenSocket == INVALID_SOCKET) {
			fprintf(debugFile, "socket failed with error: %ld\n", WSAGetLastError());
			fflush(debugFile);
			freeaddrinfo(result);
			goto cleanup2;
		}

		// Setup the TCP listening socket
		iResult = bind( ListenSocket, result->ai_addr, (int)result->ai_addrlen);
		if (iResult == SOCKET_ERROR) {
			fprintf(debugFile, "bind failed with error: %d\n", WSAGetLastError());
			fflush(debugFile);
			freeaddrinfo(result);
			goto cleanup2;
		}

		freeaddrinfo(result);

		iResult = listen(ListenSocket, SOMAXCONN);
		if (iResult == SOCKET_ERROR) {
			fprintf(debugFile, "listen failed with error: %d\n", WSAGetLastError());
			fflush(debugFile);
			goto cleanup2;
		}

		// Accept a client socket
		ClientSocket = accept(ListenSocket, NULL, NULL);
		if (ClientSocket == INVALID_SOCKET) {
			fprintf(debugFile, "accept failed with error: %d\n", WSAGetLastError());
			fflush(debugFile);
			goto cleanup2;
		}

		while (!m_fStopping)
		{
			ClientConnected = TRUE;

			//fprintf(debugFile, "client connected!\n");
			//fflush(debugFile);

			Sleep(500);

			if (!IS_LOGGED_IN)
			{
				if ( checkFileExists2(AppPathCat(L"\\up.txt")) ) //if temp file exists
				{
					char buf[2048];
					ZeroMemory(buf, 2048);

					//open file
					FILE* f = _wfopen(AppPathCat(L"\\up.txt"), L"r");

					//Read first line from file
					fgets(buf, 2048, f);

					//close file
					fclose(f);

					//Delete file
					_wremove(AppPathCat(L"\\up.txt"));


					//Parse file's first line and save USERNAME & PASSWORD in global vars
					char* pos = strchr(buf, ':');
					if (pos)
					{
						*pos = '\0';
						pos++;

						ZeroMemory(USERNAME, 128);
						ZeroMemory(PASSWORD, 128);

						strcpy(USERNAME, buf);
						strcpy(PASSWORD, pos);

						if (userLogin2())
						{
							IS_LOGGED_IN = TRUE;
						}
						else
						{
							IS_LOGGED_IN = FALSE;
						}
					}
					else
					{
						IS_LOGGED_IN = FALSE;
					}
				}
				else
				{
					iSendResult = send(ClientSocket, "DOLOGIN\x0D\x0A", strlen("DOLOGIN\x0D\x0A"), 0);
					if (iSendResult == SOCKET_ERROR || iSendResult <= 0)
					{
						//closesocket(ClientSocket);
						break;
					}

					fprintf(debugFile, "sent DOLOGIN to client!\n");
					fflush(debugFile);

					iResult = recvln(recvbuflen - (int)(crecvbuf - recvbuf));
					if (iResult > 0)
					{
						if (!memcmp("U:", lnbuf, strlen("U:")))
						{
							//Parse UP response here and save USERNAME & PASSWORD in global vars
							char* pos1 = strchr(lnbuf, ':') + 1;
							char* pos2 = strchr(pos1, ',');
							*pos2 = '\0';
							pos2 += strlen(",P:");

							ZeroMemory(USERNAME, 128);
							ZeroMemory(PASSWORD, 128);

							strcpy(USERNAME, pos1);
							strcpy(PASSWORD, pos2);

							if (userLogin2())
							{
								IS_LOGGED_IN = TRUE;
							}
							else
							{
								IS_LOGGED_IN = FALSE;
							}
						}
					}
					else
					{
						break; //socket error
					}
				}
			}
			else if (AwaitingUserResponse)
			{
				iSendResult = send(ClientSocket, "AUR\x0D\x0A", strlen("AUR\x0D\x0A"), 0);
				if (iSendResult == SOCKET_ERROR || iSendResult <= 0)
				{
					//closesocket(ClientSocket);
					break;
				}

				fprintf(debugFile, "sent AUR to client!\n");
				fflush(debugFile);
				
				iResult = recvln(recvbuflen - (int)(crecvbuf - recvbuf));
				if (iResult > 0)
				{
					if (!memcmp("ALLOW", lnbuf, strlen("ALLOW")))
					{
						fprintf(debugFile, "Received ALLOW\n");
						fflush(debugFile);

						UserResponse = TRUE;
					}
					else
					{
						fprintf(debugFile, "Received BLOCK\n");
						fflush(debugFile);

						UserResponse = FALSE;
					}

					SetEvent(ghUserResponseEvent);
				}
				else
				{
					UserResponse = FALSE;
					SetEvent(ghUserResponseEvent);
					
					break; //socket error
				}

			}
			else
			{
				iSendResult = send(ClientSocket, "NOAUR\x0D\x0A", strlen("NOAUR\x0D\x0A"), 0);
				if (iSendResult == SOCKET_ERROR || iSendResult <= 0)
				{
					//closesocket(ClientSocket);
					break;
				}

				//Receive other commands here
				iResult = recvln(recvbuflen - (int)(crecvbuf - recvbuf));
				if (iResult > 0)
				{
					if (!memcmp("SQM", lnbuf, strlen("SQM")))
					{
						sRes = lnbuf + strlen("SQM") + 1;

						if (!memcmp("TRUE", sRes, 4))
						{
							bRes = sendIOCTL(4, debugFile3);

							if (bRes)
							{
								QuarantineMode = true;

								//Start the quarantine driver here
								StartDriverUnconditional();

								iSendResult = send(ClientSocket, "OK\x0D\x0A", strlen("OK\x0D\x0A"), 0);
							}
							else
								iSendResult = send(ClientSocket, "ERROR SENDING QUARANTINE=TRUE IOCTL\x0D\x0A", strlen("ERROR SENDING QUARANTINE=TRUE IOCTL\x0D\x0A"), 0);
						}
						else if (!memcmp("FALSE", sRes, 5))
						{
							//bRes = sendIOCTL(5);
							//Sleep(2000);

							//Stop the quarantine driver here
							StopDriverUnconditional();

							QuarantineMode = false;

							CThreadPool::QueueUserWorkItem(&CSampleService::ServiceTokenThread, this);

							if (bRes)
								iSendResult = send(ClientSocket, "OK\x0D\x0A", strlen("OK\x0D\x0A"), 0);
							else
								iSendResult = send(ClientSocket, "ERROR SENDING QUARANTINE=FALSE IOCTL\x0D\x0A", strlen("ERROR SENDING QUARANTINE=FALSE IOCTL\x0D\x0A"), 0);
						}
						else
							iSendResult = send(ClientSocket, "WRONG COMMAND ARGUMENT VALUE\x0D\x0A", strlen("WRONG COMMAND ARGUMENT VALUE\x0D\x0A"), 0);
					}
						
				}
				else
				{
					break; //socket error
				}

			}
		}

		ClientConnected = FALSE;

		/*
		do
		{
			iResult = recvln(recvbuflen - (int)(crecvbuf - recvbuf));

			if (iResult > 0)
			{
				fprintf(debugFile, "Bytes received: %d\n", iResult);
				fflush(debugFile);

				fprintf(debugFile, "Command line received: %s\n", lnbuf);
				fflush(debugFile);

				///////////////////////////////////////////////////////////////
				if ( !memcmp("get_https", lnbuf, 9) )
				{
					//getHTTPS(L"www.microsoft.com", L"/");

					iSendResult = send(ClientSocket, "OK\x0D\x0A", strlen("OK\x0D\x0A"), 0);
				}
				else if ( !memcmp("get_system_id", lnbuf, 13) )
				{
					getSystemID();

					char* hsid = getByteToHex();
					
					memcpy(SystemIdToSend, hsid, strlen(hsid));
					memcpy(SystemIdToSend + strlen(hsid), "\x0D\x0A", 2);
					*(SystemIdToSend + strlen(hsid) + 2) = '\0';

					iSendResult = send(ClientSocket, SystemIdToSend, strlen(hsid) + 2, 0); 
				}
				else if ( !memcmp("send_lists", lnbuf, 10) )
				{

					//bRes = readByteStream(ListsString);
					//bRes = readUTF8FileToWString(ListsString); // We do not need to read file any more
					bRes = TRUE; 

					if (!bRes)
						iSendResult = send(ClientSocket, "ERROR READING BYTE STREAM\x0D\x0A", strlen("ERROR READING BYTE STREAM\x0D\x0A"), 0);
					else
					{
						bRes = sendIOCTL(0, debugFile3);

						if (bRes)
							iSendResult = send(ClientSocket, "OK\x0D\x0A", strlen("OK\x0D\x0A"), 0);
						else
							iSendResult = send(ClientSocket, "ERROR SENDING LISTS IOCTL\x0D\x0A", strlen("ERROR SENDING LISTS IOCTL\x0D\x0A"), 0);
					}
				}
				else if ( !memcmp("cancel_all", lnbuf, 10) )
				{
					bRes = sendIOCTL(2, debugFile3);

					if (bRes)
						iSendResult = send(ClientSocket, "OK\x0D\x0A", strlen("OK\x0D\x0A"), 0);
					else
						iSendResult = send(ClientSocket, "ERROR SENDING CANCEL_ALL IOCTL\x0D\x0A", strlen("ERROR SENDING CANCEL_ALL IOCTL\x0D\x0A"), 0);
				}
				else if ( !memcmp("allow_all", lnbuf, 9) )
				{
					bRes = sendIOCTL(3, debugFile3);

					if (bRes)
						iSendResult = send(ClientSocket, "OK\x0D\x0A", strlen("OK\x0D\x0A"), 0);
					else
						iSendResult = send(ClientSocket, "ERROR SENDING ALLOW_ALL IOCTL\x0D\x0A", strlen("ERROR SENDING ALLOW_ALL IOCTL\x0D\x0A"), 0);
				}
				else if ( !memcmp("check_response_request", lnbuf, 22) )
				{
					fprintf(debugFile, "check_response_request received!\n");
					fflush(debugFile);

					if (AwaitingUserResponse)
					{
						iSendResult = send(ClientSocket, "YES\x0D\x0A", strlen("YES\x0D\x0A"), 0);
						fprintf(debugFile, "check_response_request reply sent was YES\n");
						fflush(debugFile);
					}
					else
					{
						iSendResult = send(ClientSocket, "NO\x0D\x0A", strlen("NO\x0D\x0A"), 0);
						fprintf(debugFile, "check_response_request reply sent was NO\n");
						fflush(debugFile);
					}

				}
				else if ( !memcmp("set_user_response", lnbuf, 17) )
				{
					sRes = lnbuf + 18;

					if ( !memcmp("ALLOW", sRes, 5) )
						UserResponse = true;
					else
						UserResponse = false;

					SetEvent(ghUserResponseEvent);

					iSendResult = send(ClientSocket, "OK\x0D\x0A", strlen("OK\x0D\x0A"), 0);
				}
				else if ( !memcmp("set_quarantine_mode", lnbuf, 19) )
				{
					sRes = lnbuf + 20;

					if ( !memcmp("TRUE", sRes, 4) )
					{
						QuarantineMode = true;

						bRes = sendIOCTL(4, debugFile3);

						if (bRes)
							iSendResult = send(ClientSocket, "OK\x0D\x0A", strlen("OK\x0D\x0A"), 0);
						else
							iSendResult = send(ClientSocket, "ERROR SENDING QUARANTINE=TRUE IOCTL\x0D\x0A", strlen("ERROR SENDING QUARANTINE=TRUE IOCTL\x0D\x0A"), 0);
					}
					else if ( !memcmp("FALSE", sRes, 5) )
					{
						QuarantineMode = false;

						//bRes = sendIOCTL(5);

						//Sleep(2000);

						CThreadPool::QueueUserWorkItem(&CSampleService::ServiceTokenThread,  this);

						if (bRes)
							iSendResult = send(ClientSocket, "OK\x0D\x0A", strlen("OK\x0D\x0A"), 0);
						else
							iSendResult = send(ClientSocket, "ERROR SENDING QUARANTINE=FALSE IOCTL\x0D\x0A", strlen("ERROR SENDING QUARANTINE=FALSE IOCTL\x0D\x0A"), 0);
					}
					else
						iSendResult = send(ClientSocket, "WRONG COMMAND ARGUMENT VALUE\x0D\x0A", strlen("WRONG COMMAND ARGUMENT VALUE\x0D\x0A"), 0);
				}
				else if ( !memcmp("check_status", lnbuf, 12) )
				{
					fprintf(debugFile, "check_status received!\n");
					fflush(debugFile);

					if (CheckDriverStatus())
					{
						fprintf(debugFile, "check_status reply will be ON!\n");
						fflush(debugFile);
						strcpy(sendbuf, "ON\x0D\x0A");
					}
					else
					{
						fprintf(debugFile, "check_status reply will be OFF!\n");
						fflush(debugFile);
						strcpy(sendbuf, "OFF\x0D\x0A");
					}

					iSendResult = send(ClientSocket, sendbuf, strlen(sendbuf), 0);
				}
				else if ( !memcmp("start_driver", lnbuf, 12) )
				{
					if (strlen(lnbuf) > 12)
						bRes = StartDriver(lnbuf + 13);
					else
						bRes = StartDriver("");

					if (bRes)
						iSendResult = send(ClientSocket, "OK\x0D\x0A", strlen("OK\x0D\x0A"), 0);
					else
						iSendResult = send(ClientSocket, "WRONG PASSWORD\x0D\x0A", strlen("WRONG PASSWORD\x0D\x0A"), 0);
				}
				else if ( !memcmp("stop_driver", lnbuf, 11) )
				{
					if (strlen(lnbuf) > 11)
						bRes = StopDriver(lnbuf + 12);
					else
						bRes = StopDriver("");

					if (bRes)
						iSendResult = send(ClientSocket, "OK\x0D\x0A", strlen("OK\x0D\x0A"), 0);
					else
						iSendResult = send(ClientSocket, "WRONG PASSWORD\x0D\x0A", strlen("WRONG PASSWORD\x0D\x0A"), 0);
				}
				*/

				/*
				else if ( !memcmp("check_password_file", lnbuf, 19) )
				{
					//if ( CheckPasswordFile() )
					if ( regIsPasswordSet() )
						strcpy(sendbuf, "ON\x0D\x0A");
					else
						strcpy(sendbuf, "OFF\x0D\x0A");

					iSendResult = send(ClientSocket, sendbuf, strlen(sendbuf), 0);
				}
				else if ( !memcmp("check_password", lnbuf, 14) )
				{
					if (strlen(lnbuf) > 14)
					{
						if ( regIsPasswordSet() )
							bRes = regCheckPassword(lnbuf + 15);
						else
							bRes = FALSE;
					}
					else
						bRes = FALSE;

					if (bRes)
						iSendResult = send(ClientSocket, "OK\x0D\x0A", strlen("OK\x0D\x0A"), 0);
					else
						iSendResult = send(ClientSocket, "WRONG PASSWORD\x0D\x0A", strlen("WRONG PASSWORD\x0D\x0A"), 0);
				}
				else if ( strlen(lnbuf) > 20 && !memcmp("create_password_file", lnbuf, 20))
				{
					//////////////////////////////////////////
					//fprintf(debugFile, "\n");
					
					//for (int i = 0; i < iResult; i++)
					//{
					//	putc( *(recvbuf+i), debugFile );
					//}
					
					//fprintf(debugFile, "\n\n");
					//////////////////////////////////////////

					//fprintf(debugFile, "Will create passwd file with pass: %s", recvbuf + 21);

					//CreatePasswordFile(lnbuf + 21);
					regSetPassword(lnbuf + 21);

					iSendResult = send(ClientSocket, "OK\x0D\x0A", strlen("OK\x0D\x0A"), 0);
				}
				else if ( strlen(lnbuf) > 14 && !memcmp("reset_password", lnbuf, 14) )
				{
					char* pos = NULL;

					if (pos = strchr(lnbuf + 15, '\x20'))
					{
						//tokenize rest of string here
						char* oldpass = lnbuf + 15;

						*pos = '\0';

						char* newpass = pos + 1;

						//if (ResetPassword(oldpass, newpass))
						if ( regResetPassword(oldpass, newpass) )
							iSendResult = send(ClientSocket, "OK\x0D\x0A", strlen("OK\x0D\x0A"), 0);
						else
							iSendResult = send(ClientSocket, "ERROR OR WRONG PASSWORD\x0D\x0A", strlen("ERROR OR WRONG PASSWORD\x0D\x0A"), 0);
					}
					else
						iSendResult = send(ClientSocket, "TWO STRINGS REQUIRED\x0D\x0A", strlen("TWO STRINGS REQUIRED\x0D\x0A"), 0);
				}
				else if ( !memcmp("disable_password", lnbuf, 16) )
				{
					//bRes = DisablePassword(lnbuf + 17);
					bRes = regUnsetPassword(lnbuf + 17);

					if (bRes)
						iSendResult = send(ClientSocket, "OK\x0D\x0A", strlen("OK\x0D\x0A"), 0);
					else
						iSendResult = send(ClientSocket, "WRONG PASSWORD\x0D\x0A", strlen("WRONG PASSWORD\x0D\x0A"), 0);
				}
				else
					iSendResult = send(ClientSocket, "UNKNOWN COMMAND\x0D\x0A", strlen("UNKNOWN COMMAND\x0D\x0A"), 0);

				// Process any send() errors here
				if (iSendResult == SOCKET_ERROR)
				{
					fprintf(debugFile, "send failed with error: %d\n", WSAGetLastError());
					break;
				}
				else
					fprintf(debugFile, "Bytes sent: %d\n", iSendResult);

				*/

            /*
			}
			else if (iResult == 0)
			{
				fprintf(debugFile, "Connection closing...\n");
				fflush(debugFile);
				break;
			}
			else
			{
				fprintf(debugFile, "recv failed with error: %d\n", WSAGetLastError());
				fflush(debugFile);
				break;
			}

			fflush(debugFile);
			fflush(debugFile3);
		}
		while (iResult > 0);
		*/

		//fflush(debugFile);
		//fflush(debugFile3);

		// Cleanup winsock server stuff here
		cleanup:
		iResult = shutdown(ClientSocket, SD_SEND);
		if (iResult == SOCKET_ERROR) {
			fprintf(debugFile, "shutdown failed with error: %d\n", WSAGetLastError());
			fflush(debugFile);
		}

		closesocket(ClientSocket);

		cleanup2:
		closesocket(ListenSocket);

		cleanup3:
		WSACleanup();

		//fflush(debugFile);
		//fflush(debugFile3);
	}
	
	// Cleanup winsock server stuff here
	iResult = shutdown(ClientSocket, SD_SEND);
	if (iResult == SOCKET_ERROR) {
		fprintf(debugFile, "shutdown failed with error: %d\n", WSAGetLastError());
		fflush(debugFile);
	}

	closesocket(ClientSocket);
	closesocket(ListenSocket);

	WSACleanup();

	fflush(debugFile);
	fflush(debugFile3);
}


//
//   FUNCTION: CSampleService::OnStop(void)
//
//   PURPOSE: The function is executed when a Stop command is sent to the 
//   service by SCM. It specifies actions to take when a service stops 
//   running. In this code sample, OnStop logs a service-stop message to the 
//   Application log, and waits for the finish of the main service function.
//
//   COMMENTS:
//   Be sure to periodically call ReportServiceStatus() with 
//   SERVICE_STOP_PENDING if the procedure is going to take long time. 
//
void CSampleService::OnStop()
{
    // Log a service stop message to the Application log.
    WriteEventLogEntry(L"CppWindowsService in OnStop", EVENTLOG_INFORMATION_TYPE);

    // Indicate that the service is stopping and wait for the finish of the 
    // main service function (ServiceWorkerThread).
	m_fStopping = TRUE;

    if (WaitForSingleObject(m_hStoppedEvent, INFINITE) != WAIT_OBJECT_0)
    {
        throw GetLastError();
    }

	RegCloseKey(AppKey);

	fclose(debugFile);
	fclose(debugFile2);
	fclose(debugFile3);
	fclose(debugFile4);
	fclose(debugFile5);
	fclose(debugFile6);
}
