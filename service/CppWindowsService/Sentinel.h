#pragma once

//#include "Sentinel.h"

#include <Windows.h>

// C RunTime Header Files
#include <stdlib.h>
#include <malloc.h>
#include <memory.h>
#include <tchar.h>


// TODO: reference additional headers your program requires here
#include <ShellAPI.h>
#include <strsafe.h>
#include <sys/stat.h>

#include <wincrypt.h>

////////////////////////////////////////////////////////////////////////////////////////////////////////
// DeviceIoControl stuff

#include <winioctl.h>
#include <stdio.h>
#include <Setupapi.h>
#include <assert.h>
#include <vector>

///////////////////////////////////////////////////////////////////////////////////////////////////////
// Process info stuff

#include <psapi.h>

///////////////////////////////////////////////////////////////////////////////////////////////////////
// WinHTTP

#include <Winhttp.h>

///////////////////////////////////////////////////////////////////////////////////////////////////////

//#include <atlbase.h>

///////////////////////////////////////////////////////////////////////////////////////////////////////

#include <WtsApi32.h>
//#include <assert.h>
#include <UserEnv.h>

#pragma comment (lib, "WtsApi32.lib")
#pragma comment (lib, "UserEnv.lib")

///////////////////////////////////////////////////////////////////////////////////////////////////////

#include <initguid.h>

#include <dbt.h>

#include <wiaintfc.h>

//DEFINE_GUID(GUID_DEVINTERFACE_IMAGEB, 0x6BDD1FC6, 0x810F, 0x11D0, 0xBE, 0xC7, 0x08, 0x00, 0x2B, 0xE2, 0x09, 0x2F);

///////////////////////////////////////////////////////////////////////////////////////////////////////

//KSCATEGORY_VIDEO interface class GUID: {6994ad05-93ef-11d0-a3cc-00a0c9223196}
static const GUID KSCATEGORY_VIDEO_INTERFACE_CLASS_GUID = { 0x6994ad05, 0x93ef, 0x11d0, { 0xa3, 0xcc, 0x00, 0xa0, 0xc9, 0x22, 0x31, 0x96 } };

//Generic webcam interface class GUID: {E5323777-F976-4F5B-9B55-B94699C46E44}
static const GUID GENERIC_WEBCAM_INTERFACE_CLASS_GUID = { 0xE5323777, 0xF976, 0x4F5B, { 0x9b, 0x55, 0xb9, 0x46, 0x99, 0xc4, 0x6e, 0x44 } };

#define IOCTL_WLFILTER_BUFFERED_IO_SEND_LISTS             CTL_CODE(FILE_DEVICE_UNKNOWN, 0x0950,    METHOD_BUFFERED, FILE_READ_DATA | FILE_WRITE_DATA)
#define IOCTL_WLFILTER_BUFFERED_IO_TOKEN                  CTL_CODE(FILE_DEVICE_UNKNOWN, 0x0951,    METHOD_BUFFERED, FILE_READ_DATA | FILE_WRITE_DATA)
//pass user response with new token
#define IOCTL_WLFILTER_BUFFERED_IO_CANCEL_ALL             CTL_CODE(FILE_DEVICE_UNKNOWN, 0x0952,    METHOD_BUFFERED, FILE_READ_DATA | FILE_WRITE_DATA)
#define IOCTL_WLFILTER_BUFFERED_IO_ALLOW_ALL              CTL_CODE(FILE_DEVICE_UNKNOWN, 0x0953,    METHOD_BUFFERED, FILE_READ_DATA | FILE_WRITE_DATA)
#define IOCTL_WLFILTER_BUFFERED_IO_SET_QUARANTINE_MODE    CTL_CODE(FILE_DEVICE_UNKNOWN, 0x0954,    METHOD_BUFFERED, FILE_READ_DATA | FILE_WRITE_DATA)

//////////////////////////////////////////////////////////////////////////////////////////////////////

BOOL CheckPassword(LPSTR);

BOOL CheckPasswordFile(void);

void CreatePasswordFile(LPSTR);

BOOL ResetPassword(LPSTR, LPSTR);

BOOL DisablePassword(LPSTR);

///////////////////////////////////////////

BOOL CheckDriverStatus(void);

void StartDriverUnconditional(void);

void StopDriverUnconditional(void);

BOOL StartDriver(LPSTR);

BOOL StopDriver(LPSTR);

///////////////////////////////////////////

BOOL sendIOCTL(UINT, FILE*);

//BOOL readByteStream(WCHAR*);

//BOOL writeByteStream(WCHAR*);

BOOL getDataExchangePath(WCHAR*);

BOOL getUserName(WCHAR*);

BOOL getProcessName(DWORD, WCHAR*, UINT);

BOOL getUserName2(WCHAR*);

BOOL getListsFilePath(void);

BOOL getURPathFilePath(void);

BOOL readUTF8FileToWString(WCHAR*);

BOOL writeWStringToUTF8File(WCHAR*);

///////////////////////////////////////////////////////

PBYTE getSystemID();
char* getByteToHex();

//////////////////////////////////////////////////////

BOOL getHTTPS(WCHAR*, WCHAR*, WCHAR*);
BOOL getHTTPSText(WCHAR*, WCHAR*);
BOOL getHTTP(WCHAR*, WCHAR*, WCHAR*);
BOOL getHTTPText(WCHAR*, WCHAR*);
BOOL getLocalHTTPText(WCHAR*, WCHAR*);

//////////////////////////////////////////////////////

BOOL regCheckCreateAppKey(void);

//BOOL regIsPasswordSet(void);
//void regSetPassword(LPSTR);
//BOOL regCheckPassword(LPSTR);
//BOOL regUnsetPassword(LPSTR);
//BOOL regResetPassword(LPSTR, LPSTR);

BOOL regGetAppPath(PWCHAR);

PWCHAR AppPathCat(PWCHAR);

PWCHAR AppPathCat2(PWCHAR);

//////////////////////////////////////////////////////

BOOL CreateNewGUID(PWCHAR);
BOOL readGenerateGUID(void);

/////////////////////////////////////////////////////

BOOL login(void);
BOOL userLogin(void);
BOOL userLogin2(void);

////////////////////////////////////////////////////

BOOL RegisterDevice(PWCHAR);
BOOL BuildList(void);

////////////////////////////////////////////////////

BOOL saveListToRegistry(void);
BOOL getListFromRegistry(void);

////////////////////////////////////////////////////

void addWLPath(void);
void removeWLPath(void);

void addBLPath(void);
void removeBLPath(void);

////////////////////////////////////////////////////

BOOL FindKillProcess(WCHAR*);

//void ImpersonateActiveUserAndRun(WCHAR*, WCHAR*);

////////////////////////////////////////////////////

void ShellExecuteSynched(LPWSTR, LPWSTR, LPWSTR, LPWSTR, int, DWORD);
void ShellExecuteAsynched(LPWSTR, LPWSTR, LPWSTR, LPWSTR, int);

////////////////////////////////////////////////////

BOOL checkFileExists(PWCHAR);
BOOL checkFileExists2(PWCHAR);

