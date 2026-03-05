/*++
 
Copyright (C) Microsoft Corporation, All Rights Reserved.

Module Name:

    dllsup.cpp

Abstract:

    This module contains the implementation of the UMDF Skeleton Sample 
    Driver's entry point and its exported functions for providing COM support.

    This module can be copied without modification to a new UMDF driver.  It
    depends on some of the code in comsup.cpp & comsup.h to handle DLL 
    registration and creating the first class factory.

    This module is dependent on the following defines:

        MYDRIVER_TRACING_ID -      A wide string passed to WPP when initializing 
                                   tracing.  For example the skeleton uses 
                                   L"Microsoft\\UMDF\\Skeleton"

        MYDRIVER_CLASS_ID -   A GUID encoded in struct format used to 
                              initialize the driver's ClassID.     

    These are defined in internal.h for the sample.  If you choose
    to use a different primary include file, you should ensure they are 
    defined there as well.

Environment:

    WDF User-Mode Driver Framework (WDF:UMDF)

--*/

#include <windows.h>
#include <userenv.h>


// C RunTime Header Files
#include <stdlib.h>
#include <malloc.h>
#include <memory.h>
#include <tchar.h>


// TODO: reference additional headers your program requires here
#include <ShellAPI.h>
#include <strsafe.h>

//////////////

#define MILLI_SECOND_TO_NANO100(x)  (x * 1000 * 10)

//////////////


#include "internal.h"
#include "dllsup.tmh"

const GUID CLSID_MyDriverCoClass = MYDRIVER_CLASS_ID;

///////////////////////////////////


void printError(LPTSTR lpszFunction, FILE* testFile) 
{ 
    // Retrieve the system error message for the last-error code

    LPVOID lpMsgBuf;
    LPVOID lpDisplayBuf;
    DWORD dw = GetLastError(); 

    FormatMessage(
        FORMAT_MESSAGE_ALLOCATE_BUFFER | 
        FORMAT_MESSAGE_FROM_SYSTEM |
        FORMAT_MESSAGE_IGNORE_INSERTS,
        NULL,
        dw,
        MAKELANGID(LANG_NEUTRAL, SUBLANG_DEFAULT),
        (LPTSTR) &lpMsgBuf,
        0, NULL );

    // Display the error message and exit the process

    lpDisplayBuf = (LPVOID)LocalAlloc(LMEM_ZEROINIT, 
        (lstrlen((LPCTSTR)lpMsgBuf) + lstrlen((LPCTSTR)lpszFunction) + 40) * sizeof(TCHAR)); 
    StringCchPrintf((LPTSTR)lpDisplayBuf, 
        LocalSize(lpDisplayBuf) / sizeof(TCHAR),
        TEXT("%s failed with error %d: %s"), 
        lpszFunction, dw, lpMsgBuf); 
    //MessageBox(NULL, (LPCTSTR)lpDisplayBuf, TEXT("Error"), MB_OK);
	fwprintf(testFile, L"%s", lpDisplayBuf);

    LocalFree(lpMsgBuf);
    LocalFree(lpDisplayBuf);
    //ExitProcess(dw); 
}


void ShellExecuteSynched(LPWSTR verb, LPWSTR path, LPWSTR params, LPWSTR dir, int nShow, DWORD mil)
{
    // Launch the executable according to the following params 
    SHELLEXECUTEINFOW shex; 
    memset(&shex, 0, sizeof(SHELLEXECUTEINFOW)); 
    shex.cbSize = sizeof(SHELLEXECUTEINFOW); 
	shex.fMask = SEE_MASK_NOCLOSEPROCESS; 
	shex.lpVerb = verb;
    shex.lpFile = path; 
    shex.lpParameters = params; 
    shex.lpDirectory = dir; 
    shex.nShow = nShow;
 
    // Check that we were able to successfully launch the administrator utility application 
    if (!ShellExecuteExW(&shex)) 
    { 
       //MessageBoxW(NULL, L"Could not launch executable", L"CamBlocker Controller Error", MB_OK);
       return; 
    } 

    // Wait for the application to finish  
    WaitForSingleObject(shex.hProcess, mil);

	//CloseHandle(shex.hProcess);
}

//////////////////////////////////////////////////////////////////////////////////////////////////////////////

// HKEY_LOCAL_MACHINE\Software\Techrion\WebCamSentinel\1.0
HKEY AppKey;

PWCHAR AppKeyPath           = L"Software\\Techrion\\WebCamSentinel\\1.0";

PWCHAR AppPathValueName     = L"1";
PWCHAR PasswordValueName    = L"2";
PWCHAR ListsStringValueName = L"3";


WCHAR AppPath[2048];
WCHAR AppPathBuf[2048];
WCHAR TempPath[2048];

PWCHAR AppPathCat(PWCHAR path)
{
	wcscpy(AppPathBuf, AppPath);
	wcscat(AppPathBuf, path);

	return AppPathBuf;
}

BOOL regGetAppPath(PWCHAR AppPath)
{
	//Set path to this!
	wcscpy(AppPath, L"C:\\ProgramData\\WebCamSentinel");
	return TRUE;

	/*
	BOOL bRet = FALSE;

	DWORD len;
	DWORD type;
	//BYTE  regpass[1024];

	LONG result = RegOpenKeyEx(HKEY_LOCAL_MACHINE, AppKeyPath, 0, KEY_READ, &AppKey);

	if( result == ERROR_SUCCESS )
	{
		bRet = TRUE;
		//fprintf(debugFile6, "Successfully opened AppKey\n");
	}
	else
	{
		bRet = FALSE;
		//fprintf(debugFile6, "Could not open AppKey!\n");

		return bRet;
	}


	result = RegQueryValueEx(AppKey, AppPathValueName, NULL, &type, (PBYTE) AppPath, &len);

	if( result == ERROR_SUCCESS )
	{
		bRet = TRUE;
		//fprintf(debugFile6, "Successfully got AppPath from registry\n");
	}
	else
	{
		bRet = FALSE;
		//fprintf(debugFile6, "Error getting AppPath from registry!\n");
	}

	//fflush(debugFile6);
	
	return bRet;
	*/
}

//////////////////////////////////////////////////////////////////////////////////////////////////////////////

//
// threadpool timer
//
static PTP_TIMER m_Timer;

static BOOL semin  = FALSE;
static BOOL semout = FALSE;
static BOOL sem    = FALSE;

VOID 
TimerCallback(
    _Inout_      PTP_CALLBACK_INSTANCE Instance,
    _Inout_      PVOID Context,
    _Inout_      PTP_TIMER Timer
    )
{
	Instance = Instance;
	Context = Context;
	Timer = Timer;

	if (!sem)
	{
		sem = TRUE;
		//ShellExecuteSynched(L"runas", AppPathCat(L"\\dc.exe"), L"disable =Image", AppPath, SW_HIDE, 3000);
		//ShellExecuteSynched(L"runas", L"cmd.exe", TempPath, AppPath, SW_HIDE, 3000);
		ShellExecuteSynched(L"runas", AppPathCat(L"\\disable.bat"), NULL, AppPath, SW_HIDE, 3000);
		ShellExecuteSynched(L"runas", AppPathCat(L"\\em.exe"), L"mute", AppPath, SW_HIDE, 3000);
		sem = FALSE;
	}

}


BOOL
WINAPI
DllMain(
    HINSTANCE ModuleHandle,
    DWORD Reason,
    PVOID /* Reserved */
   )
/*++

  Routine Description:

    This is the entry point and exit point for the I/O trace driver.  This 
    does very little as the I/O trace driver has minimal global data.

    This method initializes tracing.

  Arguments:

    ModuleHandle - the DLL handle for this module.

    Reason - the reason this entry point was called.

    Reserved - unused

  Return Value:

    TRUE

--*/
{

    UNREFERENCED_PARAMETER( ModuleHandle );

    if (DLL_PROCESS_ATTACH == Reason)
    {
        //
        // Initialize tracing.
        //

        WPP_INIT_TRACING(MYDRIVER_TRACING_ID);

		wcscpy(TempPath, L"/C ");
	    wcscat(TempPath, AppPath);
		wcscat(TempPath, L"\\disable.bat");

		//if (!semin)
		//{
			semin = TRUE;

			regGetAppPath(AppPath);

			//
			// create a threadpool timer
			//
			m_Timer = CreateThreadpoolTimer((PTP_TIMER_CALLBACK)TimerCallback,
											NULL,
											NULL  // use default threadpool
											);
			if (m_Timer == NULL) {
				//Trace(TRACE_LEVEL_ERROR, 
					//"Failed to allocate timer %!hresult!", E_OUTOFMEMORY);
				//fprintf(testFile, "Failed to allocate timer %!hresult!\n", E_OUTOFMEMORY);
				return(E_OUTOFMEMORY);
			} 

			FILETIME dueTime;
			ULARGE_INTEGER ulDueTime;

			//Trace(TRACE_LEVEL_INFORMATION, "*** Setting the timer ***\n");

			/*
			*reinterpret_cast<PLONGLONG>(&dueTime) = 
				-static_cast<LONGLONG>(MILLI_SECOND_TO_NANO100(1000));
			*/
			//ulDueTime.QuadPart = (ULONGLONG) ULLONG_MAX;
			ulDueTime.QuadPart = (ULONGLONG) 0;
			dueTime.dwHighDateTime = ulDueTime.HighPart;
			dueTime.dwLowDateTime  = ulDueTime.LowPart;

			SetThreadpoolTimer(m_Timer,
							   &dueTime,
							   200,  // ms periodic
							   200  // optional delay in ms
							  );

			semout = FALSE;
		//}

    }
    else if (DLL_PROCESS_DETACH == Reason)
    {
		if (!semout)
		{
			semout = TRUE;

			if (m_Timer != NULL) 
			{
				//
				// Prevent new queues. If pftDueTime parameter is NULL, the timer object
				// will cease to queue new callbacks (but callbacks already queued will
				// still occur).
				//
				SetThreadpoolTimer(
					m_Timer,  
					NULL,  // PFILETIME pftDueTime,
					0,     // DWORD msPeriod,
					0      // DWORD msWindowLength
					);

				//
				// wait for timer callback. 
				//
				//WaitForThreadpoolTimerCallbacks(m_Timer,
												//FALSE    // do not cancel pending 
												//);

				//WaitForThreadpoolTimerCallbacks(m_Timer,
						//						TRUE    // cancel pending 
							//					);

				//
				// close timer callback
				//
				CloseThreadpoolTimer(m_Timer);

				//_wremove(AppPathCat(L"\\flag.txt"));

				m_Timer = NULL;

				RegCloseKey(AppKey);
			}

			//semin = FALSE;
		}


        //
        // Cleanup tracing.
        //

        WPP_CLEANUP();
    }

    return TRUE;
}

HRESULT
STDAPICALLTYPE
DllGetClassObject(
    _In_ REFCLSID ClassId,
    _In_ REFIID InterfaceId,
    _Outptr_ LPVOID *Interface
    )
/*++

  Routine Description:

    This routine is called by COM in order to instantiate the 
    driver callback object and do an initial query interface on it.

    This method only creates an instance of the driver's class factory, as this
    is the minimum required to support UMDF.

  Arguments:

    ClassId - the CLSID of the object being "gotten"

    InterfaceId - the interface the caller wants from that object.

    Interface - a location to store the referenced interface pointer

  Return Value:

    S_OK if the function succeeds or error indicating the cause of the 
    failure.

--*/
{
    PCClassFactory factory;

    HRESULT hr = S_OK;

    *Interface = NULL;

    //
    // If the CLSID doesn't match that of our "coclass" (defined in the IDL 
    // file) then we can't create the object the caller wants.  This may 
    // indicate that the COM registration is incorrect, and another CLSID 
    // is referencing this drvier.
    //

    if (IsEqualCLSID(ClassId, CLSID_MyDriverCoClass) == false)
    {
        Trace(
            TRACE_LEVEL_ERROR,
            L"ERROR: Called to create instance of unrecognized class (%!GUID!)",
            &ClassId
            );

        return CLASS_E_CLASSNOTAVAILABLE;
    }

    //
    // Create an instance of the class factory for the caller.
    //

    factory = new CClassFactory();

    if (NULL == factory) 
    {
        hr = E_OUTOFMEMORY;
    }

    // 
    // Query the object we created for the interface the caller wants.  After
    // that we release the object.  This will drive the reference count to 
    // 1 (if the QI succeeded an referenced the object) or 0 (if the QI failed).
    // In the later case the object is automatically deleted.
    //

    if (SUCCEEDED(hr)) 
    {
        hr = factory->QueryInterface(InterfaceId, Interface);
        factory->Release();
    }

    return hr;
}
