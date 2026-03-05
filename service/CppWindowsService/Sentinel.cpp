#include "Sentinel.h"

//////////////////////////////////////////////////////////////////////////////////////////////////////

PBYTE hashValueBuffer = NULL;
PBYTE oldPassHash     = NULL;
DWORD hashLenBuffer   = 0;

LARGE_INTEGER fileSize;                         // stores status results filesize

//////////////////////////////////////////////////////////////////////////////////////////////////////

//BOOL UserResponse = false;

//extern WCHAR* ReturnedPath;

const unsigned int LISTS_SIZE = 65536;
extern WCHAR ListsString[LISTS_SIZE];

//#define BUFSIZE 1024;
const unsigned int BUFSIZE  = 1024;
const unsigned int BUFSIZE2 = 8192;
const unsigned int BUFSIZE3 = 128;

WCHAR datax_path[BUFSIZE];
WCHAR ListsFilePath[BUFSIZE];
WCHAR URPath[BUFSIZE];

const unsigned int UNMSIZE = 1024;

WCHAR UserName[UNMSIZE];

extern FILE* debugFile;
extern FILE* debugFile3;
extern FILE* debugFile5;
extern FILE* debugFile6;

//////////////////////////////////////////////////////////////////////////////////////////////////////

BYTE SystemId[4096];
char HexSystemId[8192];

//////////////////////////////////////////////////////////////////////////////////////////////////////

LPSTR pszOutBuffer;

//////////////////////////////////////////////////////////////////////////////////////////////////////

char JSONResponse[2048];
char JSONResponseTrimmed[2048];

//////////////////////////////////////////////////////////////////////////////////////////////////////

HKEY GUIDKey;

WCHAR GUIDKeyPath[BUFSIZE2];

WCHAR cb2_guid[BUFSIZE2];

///////////////////////////////////////////////////////////////////////////////////////////////////////

HKEY LOGINKey;

WCHAR LOGINKeyPath[BUFSIZE2];

WCHAR user_email[BUFSIZE2];

WCHAR user_pass[BUFSIZE2];

WCHAR user_id[BUFSIZE3];

WCHAR user_token[BUFSIZE3];

WCHAR computer_name[BUFSIZE3];

///////////////////////////////////////////////////////////////////////////////////////////////////////

HANDLE hProcessLaunched = NULL;

//////////////////////////////////////////////////////////////////////////////////////////////////////

// HKEY_LOCAL_MACHINE\Software\Techrion\WebCamSentinel\1.0
HKEY AppKey;

PWCHAR AppKeyPath           = L"Software\\Techrion\\WebCamSentinel\\1.0";


PWCHAR AppPathValueName       = L"APP_PATH";
//PWCHAR AppPathValueName     = L"1";
//PWCHAR PasswordValueName    = L"2";
//PWCHAR ListsStringValueName = L"3";


WCHAR AppPath[2048];
WCHAR AppPathBuf[2048];

//////////////////////////////////////////////////////////////////////////////////////////////////////

BOOL IS_LOGGED_IN = FALSE;

BOOL NO_WEB_CALLS = FALSE;

//////////////////////////////////////////////////////////////////////////////////////////////////////

char USERNAME[128];
char PASSWORD[128];

//////////////////////////////////////////////////////////////////////////////////////////////////////

void ShowLastError(LPTSTR lpszFunction) 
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
	fwprintf(debugFile3, L"Last error was: %s\n", (LPCTSTR)lpDisplayBuf);

    LocalFree(lpMsgBuf);
    LocalFree(lpDisplayBuf);
}

void ByteToHex(PBYTE hash, DWORD hashlen, char* hex)
{
	DWORD j = 0;

	for (DWORD i = 0; i < hashlen; i++)
	{
		char cD1 = 'Z';
		char cD2 = 'Z';

		int iD1 = *(hash + i) / 16;
		switch (iD1)
		{
			case 15: cD1 = 'F'; break;
			case 14: cD1 = 'E'; break;
			case 13: cD1 = 'D'; break;
			case 12: cD1 = 'C'; break;
			case 11: cD1 = 'B'; break;
			case 10: cD1 = 'A'; break;
			case 9:  cD1 = '9'; break;
			case 8:  cD1 = '8'; break;
			case 7:  cD1 = '7'; break;
			case 6:  cD1 = '6'; break;
			case 5:  cD1 = '5'; break;
			case 4:  cD1 = '4'; break;
			case 3:  cD1 = '3'; break;
			case 2:  cD1 = '2'; break;
			case 1:  cD1 = '1'; break;
			case 0:  cD1 = '0'; break;
		}

		int iD2 = *(hash + i) % 16;
		switch (iD2)
		{
			case 15: cD2 = 'F'; break;
			case 14: cD2 = 'E'; break;
			case 13: cD2 = 'D'; break;
			case 12: cD2 = 'C'; break;
			case 11: cD2 = 'B'; break;
			case 10: cD2 = 'A'; break;
			case 9:  cD2 = '9'; break;
			case 8:  cD2 = '8'; break;
			case 7:  cD2 = '7'; break;
			case 6:  cD2 = '6'; break;
			case 5:  cD2 = '5'; break;
			case 4:  cD2 = '4'; break;
			case 3:  cD2 = '3'; break;
			case 2:  cD2 = '2'; break;
			case 1:  cD2 = '1'; break;
			case 0:  cD2 = '0'; break;
		}

		hex[j++] = cD1;
		hex[j++] = cD2;
	}

	//hex[j] = '\0';
}

 char* getByteToHex()
{

	//sprintf(hexHash, "%02x", hashValueBuffer);
	ByteToHex(SystemId, hashLenBuffer, HexSystemId);

	//char* hexBuff = (char*) malloc(len * 2 + 1);
	*(HexSystemId + (hashLenBuffer * 2)) = '\0';

	return HexSystemId;

	//MessageBoxA(NULL, hexBuff, "The hash is", MB_OK);

	//free(hexBuff);
}

PBYTE HashString(char* s)
{
	BOOL bResult;
	HCRYPTPROV hProv;
	HCRYPTHASH hHash;

	DWORD sLen = strlen(s);

	DWORD hashLenBufferSize = sizeof(DWORD);

	// Attempt to acquire a handle to the default key container.
	bResult = CryptAcquireContext(
				&hProv,                              // Variable to hold returned handle.
				NULL,                                // Use default key container.
				MS_DEF_PROV,                         // Use default CSP.
				PROV_RSA_FULL,                       // Type of provider to acquire.
				CRYPT_VERIFYCONTEXT);                //ephemeral key operations

	if (!bResult) ShowLastError(TEXT("CryptAcquireContext"));


	// Obtain handle to hash object.
	bResult = CryptCreateHash(
				hProv,               // Handle to CSP obtained earlier
				CALG_MD5,            // Hashing algorithm
				0,                   // Non-keyed hash
				0,                   // Should be zero
				&hHash);             // Variable to hold hash object handle

	if (!bResult) ShowLastError(TEXT("CryptCreateHash"));


	// Hash data.
	bResult = CryptHashData(
				hHash,               // Handle to hash object
				(BYTE*)s,            // Pointer to data buffer
				sLen,                // Length of data
				0);                  // No special flags

	if (!bResult) ShowLastError(TEXT("CryptHashData"));


	// Get size of hash value.
	bResult = CryptGetHashParam(
				hHash,                  // Handle to hash object
				HP_HASHSIZE,            // Get hash value
				(BYTE*)&hashLenBuffer,  // Buffer to hold hash value length
				&hashLenBufferSize,     // Length of data buffer
				0);                     // Must be zero

	if (!bResult) ShowLastError(TEXT("CryptGetHashParam"));


	// Allocate buffer to hold hash value
	hashValueBuffer = (PBYTE) malloc(hashLenBuffer + 1);
	*(hashValueBuffer + hashLenBuffer) = '\0';

	// Get hash value.
	bResult = CryptGetHashParam(
				hHash,              // Handle to hash object
				HP_HASHVAL,         // Get hash value
				hashValueBuffer,    // Buffer to hold hash value
				&hashLenBuffer,     // Length of data
				0);                 // Must be zero

	if (!bResult) ShowLastError(TEXT("CryptGetHashParam 2"));

	// Release hash object.
	CryptDestroyHash(hHash);

	// Release handle to container.
	CryptReleaseContext(hProv, 0);

	return hashValueBuffer;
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
	if (!ShellExecuteEx(&shex))
	{
		//MessageBoxW(NULL, L"Could not launch executable", L"OTPS Error", MB_OK);

		/*
		FILE* fexec = fopen("C:\\fexec.txt", "w");
		fprintf(fexec, "Could not sync-run executable!\n");
		fflush(fexec);
		fclose(fexec);
		*/

		return;
	}

	hProcessLaunched = shex.hProcess;

	// Wait for the application to finish  
	WaitForSingleObject(shex.hProcess, mil);

	//CloseHandle(shex.hProcess);

	/*
	//check the return code to make sure the utility app succeeded
	DWORD exitCode;
	if (GetExitCodeProcess(shex.hProcess, &exitCode) == FALSE)
	{
	AfxMessageBox(_T("FAIL TWO!"));
	return;
	}
	if (exitCode != 0)
	{
	AfxMessageBox(_T("FAIL THREE!"));
	}
	*/
}

void ShellExecuteAsynched(LPWSTR verb, LPWSTR path, LPWSTR params, LPWSTR dir, int nShow)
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
	if (!ShellExecuteEx(&shex))
	{
		//MessageBoxW(NULL, L"Could not launch executable", L"OTPS Error", MB_OK);
		return;
	}

	hProcessLaunched = shex.hProcess;
}

///////////////////////////////////////////////////////////////////////////////////////////////////////////////////
/*
BOOL CheckPassword(LPSTR pass)
{
	fwprintf(debugFile3, L"CheckPassword: Supplied password is: %S\n", pass);

	CheckPasswordFile();

	oldPassHash = (PBYTE) malloc(hashLenBuffer);

	HANDLE hFile = CreateFileW( AppPathCat(L"\\passwd"),
								//MAXIMUM_ALLOWED,
								GENERIC_READ,
								0,
								NULL,
								OPEN_EXISTING,
								FILE_ATTRIBUTE_HIDDEN,
								NULL );

	DWORD bytesRead = 0;

	if ( !ReadFile(hFile, oldPassHash, hashLenBuffer, &bytesRead, NULL) )
		ShowLastError(TEXT("ReadFile"));

	if (bytesRead < hashLenBuffer)
		//MessageBoxW(NULL, L"Not all hash bytes read from file", L"Error", MB_OK);
		fprintf(debugFile3, "Error:Not all hash bytes read from file!\n");

	CloseHandle(hFile);

	HashString(pass);

	BOOL rtn = FALSE;

	if ( memcmp(oldPassHash, hashValueBuffer, hashLenBuffer) ) //password is wrong
	{
		fwprintf(debugFile3, L"Supplied password was wrong!\n");
		rtn = FALSE;
	}
	else
	{
		fwprintf(debugFile3, L"Supplied password was right!\n");
		rtn = TRUE;
	}

	//clean up
	free(oldPassHash);
	free(hashValueBuffer);

	return rtn;
}

BOOL CheckPasswordFile()
{
	HANDLE hFile = CreateFileW(AppPathCat(L"\\passwd"), GENERIC_READ, 0, NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);

	BOOL rtn = FALSE;

	if (hFile != INVALID_HANDLE_VALUE)
	{
		GetFileSizeEx(hFile, &fileSize);

		if ( fileSize.LowPart >= 16 )
		{
			hashLenBuffer = fileSize.LowPart;
			CloseHandle(hFile);
			rtn = TRUE;
		}
		else
		{
			CloseHandle(hFile);
			rtn = FALSE;
		}
	}
	else
		rtn = FALSE;

	//passIsSet = rtn;
	return rtn;
}

void CreatePasswordFile(LPSTR pass)
{
	//MessageBoxW(NULL, L"Password file will be initialized...", L"Info", MB_OK);
	fwprintf(debugFile3, L"Password file will be initialized with pass: %S\n", pass);

	HashString(pass);
				
	HANDLE hFile = CreateFileW( AppPathCat(L"\\passwd"),
					            MAXIMUM_ALLOWED,
								0,
								NULL,
								CREATE_ALWAYS,
								FILE_ATTRIBUTE_HIDDEN,
								NULL );
				
	DWORD bytesWritten = 0;

	//displayByteToHex(hashValueBuffer, hashLenBuffer);

	if ( !WriteFile(hFile, hashValueBuffer, hashLenBuffer, &bytesWritten, NULL) )
		ShowLastError(TEXT("WriteFile"));

	if (bytesWritten < hashLenBuffer)
		//MessageBoxW(NULL, L"Not all hash bytes written to file", L"Error", MB_OK);
		fwprintf(debugFile3, L"Error: Not all hash bytes written to file!\n");

	CloseHandle(hFile);
				
	//FILE* pFile = _wfopen(AppPathCat(L"\\passwd"), L"ab");

	//fwrite(hashValueBuffer, sizeof(BYTE), hashLenBuffer, pFile);

	//fclose(pFile);

	free(hashValueBuffer);
}

BOOL ResetPassword(LPSTR oldpass, LPSTR newpass)
{
	//FILE* debugpass = _wfopen(AppPathCat(L"\\debugpass.txt"), L"w");
	
	//fprintf(debugpass, "oldpass:%s-newpass:%s\n", oldpass, newpass);
	fwprintf(debugFile3, L"ResetPassword: oldpass:%S-newpass:%S\n", oldpass, newpass);

	if ( !CheckPassword(oldpass) ) //old password is wrong
	{
		//fprintf(debugpass, "old password is wrong\n");
		return FALSE;
	}
	else //change the password, display success msg and end the dialog
	{
		HashString(newpass);

		_wremove(AppPathCat(L"\\passwd"));

		HANDLE hFile = CreateFileW( AppPathCat(L"\\passwd"),
									MAXIMUM_ALLOWED,
									0,
									NULL,
									CREATE_ALWAYS,
									FILE_ATTRIBUTE_HIDDEN,
									NULL );
				
		DWORD bytesWritten = 0;

		//displayByteToHex(hashValueBuffer, hashLenBuffer);

		if ( !WriteFile(hFile, hashValueBuffer, hashLenBuffer, &bytesWritten, NULL) )
		{
			//fprintf(debugpass, "WriteFile Error\n");
			fwprintf(debugFile3, L"ResetPassword: WriteFile Error!\n");
			CloseHandle(hFile);
			return FALSE;
		}

		CloseHandle(hFile);

		if (bytesWritten < hashLenBuffer)
		{
			//fprintf(debugpass, "Not all bytes written\n");
			fwprintf(debugFile3, L"ResetPassword: Not all bytes written!\n");
			free(hashValueBuffer);
			return FALSE;
		}
				
	}

	free(hashValueBuffer);
	//fclose(debugpass);

	fwprintf(debugFile3, L"ResetPassword: SUCCESS!\n");

	return TRUE;
}

BOOL DisablePassword(LPSTR pass)
{
	if ( !CheckPassword(pass) ) //password is wrong
	{
		return FALSE;
	}
	else
	{
		_wremove(AppPathCat(L"\\passwd"));
		return TRUE;
	}
}
*/
///////////////////////////////////////////////////////////////////////////////////////////////////////////////////

BOOL CheckDriverStatus()
{
	//_wremove(AppPathCat(L"\\status.txt"));
	//_wremove(AppPathCat(L"\\status2.txt"));

	//output status text to file
	ShellExecuteSynched(L"runas", AppPathCat(L"\\status.bat"), NULL, AppPath, SW_HIDE, (DWORD)15000);

	HANDLE hFile = NULL;
	
	//determine status out of text file size
	/*
	hFile = CreateFileW(AppPathCat(L"\\status.txt"), GENERIC_READ, 0, NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
	GetFileSizeEx(hFile, &fileSize);
	CloseHandle(hFile);
	*/

	LARGE_INTEGER fileSize2;

	hFile = CreateFileW(AppPathCat(L"\\status.txt"), GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);

	if (hFile == INVALID_HANDLE_VALUE)
	{
		CloseHandle(hFile);
		fwprintf(debugFile3, L"No hFile!");
		return FALSE;
	}

	if (!GetFileSizeEx(hFile, &fileSize2))
	{
		CloseHandle(hFile);
		fwprintf(debugFile3, L"GetFileSizeEx could not get size!\n");
		return FALSE;
	}

	CloseHandle(hFile);

	//delete output text file
	//_wremove(AppPathCat(L"\\status.txt"));
	//_wremove(AppPathCat(L"\\status2.txt"));

	/*
	fwprintf(debugFile3, L"LowPart = %d, HighPart = %d\n", fileSize2.LowPart, fileSize2.HighPart);
	fwprintf(debugFile3, L"QuadPart= %l\n", fileSize2.QuadPart);
	fwprintf(debugFile3, L"u.LowPart = %d, u.HighPart = %d\n", fileSize2.u.LowPart, fileSize2.u.HighPart);
	*/

	LARGE_INTEGER zeroFileSize = {0};

    //return 1 if running and 0 if not
	//if (fileSize2.LowPart > 1)
	if (fileSize2.QuadPart > zeroFileSize.QuadPart)
		return TRUE;
	else
		return FALSE;
}

void StartDriverUnconditional()
{
	WCHAR* AppPath2 = L"C:\\ProgramData\\WebCamSentinel";
	ShellExecuteSynched(L"runas", AppPathCat2(L"\\dc.exe"), L"enable VirtualVolumes*", AppPath2, SW_HIDE, (DWORD)10000);
}

void StopDriverUnconditional()
{
	WCHAR* AppPath2 = L"C:\\ProgramData\\WebCamSentinel";
	ShellExecuteSynched(L"runas", AppPathCat2(L"\\dc.exe"), L"disable VirtualVolumes*", AppPath2, SW_HIDE, (DWORD)10000);
	//ShellExecuteSynched(L"runas", AppPathCat2(L"\\dc.exe"), L"enable =Image", AppPath2, SW_HIDE, (DWORD)10000);
	ShellExecuteSynched(L"runas", AppPathCat2(L"\\enable.bat"), NULL, AppPath2, SW_HIDE, (DWORD)10000);
	ShellExecuteSynched(L"runas", AppPathCat2(L"\\em.exe"), L"unmute", AppPath2, SW_HIDE, (DWORD)10000);
}

BOOL StartDriver(LPSTR pass)
{
	StartDriverUnconditional();
	return TRUE;
}

/*
BOOL StartDriver(LPSTR pass)
{
	//if (!CheckPasswordFile())
	if ( !regIsPasswordSet() )
	{
		StartDriverUnconditional();
		return TRUE;
	}
	//else if (CheckPassword(pass))
	else if ( regCheckPassword(pass) )
	{
		StartDriverUnconditional();
		return TRUE;
	}
	else
		return FALSE;
}
*/

BOOL StopDriver(LPSTR pass)
{
	StopDriverUnconditional();
	return TRUE;
}

/*
BOOL StopDriver(LPSTR pass)
{
	//if (!CheckPasswordFile())
	if ( !regIsPasswordSet() )
	{
		StopDriverUnconditional();
		return TRUE;
	}
	//else if (CheckPassword(pass))
	else if ( regCheckPassword(pass) )
	{
		StopDriverUnconditional();
		return TRUE;
	}
	else
		return FALSE;
}
*/
/////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

PBYTE getSystemID()
{
	char* hwidsBuffer = (char*) malloc(4096);

	SystemId[0] = '\0';

	_wremove(AppPathCat(L"\\hwids.txt"));

	ShellExecuteSynched(L"runas", AppPathCat(L"\\getsystemid.bat"), NULL, AppPath, SW_HIDE, (DWORD)15000);

	HANDLE hFile = CreateFileW( AppPathCat(L"\\hwids.txt"),
								//MAXIMUM_ALLOWED,
								GENERIC_READ,
								0,
								NULL,
								OPEN_EXISTING,
								FILE_ATTRIBUTE_NORMAL,
								NULL );

	DWORD bytesRead = 0;

	if ( !ReadFile(hFile, hwidsBuffer, 4096, &bytesRead, NULL) )
		ShowLastError(TEXT("ReadFile"));

	CloseHandle(hFile);

	_wremove(AppPathCat(L"\\hwids.txt"));

	HashString(hwidsBuffer);

	//strcpy(SystemId, (char*)hashValueBuffer);
	memcpy(SystemId, hashValueBuffer, hashLenBuffer);

	free(hashValueBuffer);
	free(hwidsBuffer);

	return SystemId;
}

/////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
/////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
/////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

BOOL sendIOCTL(UINT IOCTL_ID, FILE* logFile)
{

	//IOCTL_ID == 0 -> Send Lists
	//IOCTL_ID == 2 -> Cancel_All
	//IOCTL_ID == 3 -> Allow_All
	//IOCTL_ID == 4 -> Quarantine On
	//IOCTL_ID == 5 -> Quarantine Off

	TCHAR devpaths[99][1024];
	UINT  dpcount = 0;
	char argument[1024];

	//////////////////////////////////////////////////////////////

	//printf("Starting...\n");
	
	HDEVINFO hDevInfo = SetupDiGetClassDevs( &KSCATEGORY_VIDEO_INTERFACE_CLASS_GUID, NULL, NULL, DIGCF_DEVICEINTERFACE | DIGCF_PRESENT);
	
	HDEVINFO hDevInfo2 = SetupDiGetClassDevs( &GENERIC_WEBCAM_INTERFACE_CLASS_GUID, NULL, NULL, DIGCF_DEVICEINTERFACE | DIGCF_PRESENT);
	
    if(hDevInfo == INVALID_HANDLE_VALUE && hDevInfo2 == INVALID_HANDLE_VALUE)
    {
		fwprintf(logFile, L"Could not get any HDEVINFO\n");
        //ShowLastError(TEXT("_tmain"));
		fflush(logFile);
		return false;
    }

	if (hDevInfo != INVALID_HANDLE_VALUE)
	{
		fwprintf(logFile, L"Got HDEVINFO!\n");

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

			fwprintf(logFile, L"Pushed an interface in!\n");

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
				fwprintf(logFile, L"Could not get device interface detail!\n");
				continue;
			}

			devicePaths.push_back(data);

			fwprintf(logFile, L"Pushed an interface detail in!\n");

			//_tprintf(L"Found device path is: %s\n", data->DevicePath);
			fwprintf(logFile, L"Found device path is: %s\n", data->DevicePath);
			_tcscpy(devpaths[dpcount++], data->DevicePath);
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

			fwprintf(logFile, L"Pushed an interface in!\n");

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
				fwprintf(logFile, L"Could not get device interface detail!\n");
				continue;
			}

			devicePaths2.push_back(data);

			fwprintf(logFile, L"Pushed an interface detail in!\n");

			//_tprintf(L"Found device path is: %s\n", data->DevicePath);
			_tcscpy(devpaths[dpcount++], data->DevicePath);
		}

	}
	/////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

    //HANDLE hFile;
    DWORD dwReturn;
	HANDLE hDevice = INVALID_HANDLE_VALUE;  // handle to the device to be accessed
	DWORD bytesReturned = 0;
    
	WCHAR outBuffer[1024];
	outBuffer[0] = L'\0';

	WCHAR inBuffer[1024];
	inBuffer[0] = L'\0';

	fwprintf(logFile, L"dpcount is: %d\n", dpcount);

	for (UINT i = 0; i < dpcount; i++)
	{
		hDevice = CreateFileW(devpaths[i],                  // device to open
							  GENERIC_READ | GENERIC_WRITE, // access type
							  0,                            // share mode (0 is exclusive)
							  NULL,                         // default security attributes
							  OPEN_EXISTING,                // disposition
							  0,                            // file attributes 
							  NULL);                        // do not copy file attributes
	
	
		if (hDevice != INVALID_HANDLE_VALUE)
		{
			//i = dpcount;

			if (IOCTL_ID == 0)
			{
				fwprintf(logFile, L"Will send IOCTL_WLFILTER_BUFFERED_IO_SEND_LISTS to device...\n");

				wcscpy(inBuffer, ListsString);
				
				DeviceIoControl(	
									hDevice,                                   // device to be queried
									IOCTL_WLFILTER_BUFFERED_IO_SEND_LISTS,     // operation to perform
									inBuffer,                                  // input buffer
									1024 * sizeof(WCHAR),                      // size of input buffer
									outBuffer,                                 // output buffer
									1024 * sizeof(WCHAR),                      // size of output buffer
									&bytesReturned,                            // # bytes returned
									(LPOVERLAPPED) NULL                        // synchronous I/O
								);
			}
			else if (IOCTL_ID == 2)
			{
				fwprintf(logFile, L"Will send IOCTL_WLFILTER_BUFFERED_IO_CANCEL_ALL to device...\n");

				wcscpy(inBuffer, L"TRUE");
				
				DeviceIoControl(	
									hDevice,                                   // device to be queried
									IOCTL_WLFILTER_BUFFERED_IO_CANCEL_ALL,     // operation to perform
									inBuffer,                                  // input buffer
									1024 * sizeof(WCHAR),                      // size of input buffer
									outBuffer,                                 // output buffer
									1024 * sizeof(WCHAR),                      // size of output buffer
									&bytesReturned,                            // # bytes returned
									(LPOVERLAPPED) NULL                        // synchronous I/O
								);
			}
			else if (IOCTL_ID == 3)
			{
				fwprintf(logFile, L"Will send IOCTL_WLFILTER_BUFFERED_IO_ALLOW_ALL to device...\n");

				//wcscpy(inBuffer, L"TRUE");
				
				DeviceIoControl(	
									hDevice,                                   // device to be queried
									IOCTL_WLFILTER_BUFFERED_IO_ALLOW_ALL,      // operation to perform
									inBuffer,                                  // input buffer
									1024 * sizeof(WCHAR),                      // size of input buffer
									outBuffer,                                 // output buffer
									1024 * sizeof(WCHAR),                      // size of output buffer
									&bytesReturned,                            // # bytes returned
									(LPOVERLAPPED) NULL                        // synchronous I/O
								);
			}
			else if (IOCTL_ID == 4)
			{
				fwprintf(logFile, L"Will send IOCTL_WLFILTER_BUFFERED_IO_SET_QUARANTINE_MODE with payload:TRUE to device...\n");

				wcscpy(inBuffer, L"TRUE");
				
				DeviceIoControl(	
									hDevice,                                            // device to be queried
									IOCTL_WLFILTER_BUFFERED_IO_SET_QUARANTINE_MODE,     // operation to perform
									inBuffer,                                           // input buffer
									1024 * sizeof(WCHAR),                               // size of input buffer
									outBuffer,                                          // output buffer
									1024 * sizeof(WCHAR),                               // size of output buffer
									&bytesReturned,                                     // # bytes returned
									(LPOVERLAPPED) NULL                                 // synchronous I/O
								);

			}
			else if (IOCTL_ID == 5)
			{
				fwprintf(logFile, L"Will send IOCTL_WLFILTER_BUFFERED_IO_SET_QUARANTINE_MODE with payload:FALSE to device...\n");

				wcscpy(inBuffer, L"FALSE");
				
				DeviceIoControl(	
									hDevice,                                            // device to be queried
									IOCTL_WLFILTER_BUFFERED_IO_SET_QUARANTINE_MODE,     // operation to perform
									inBuffer,                                           // input buffer
									1024 * sizeof(WCHAR),                               // size of input buffer
									outBuffer,                                          // output buffer
									1024 * sizeof(WCHAR),                               // size of output buffer
									&bytesReturned,                                     // # bytes returned
									(LPOVERLAPPED) NULL                                 // synchronous I/O
								);

			}
			else
			{
				fwprintf(logFile, L"Invalid IOCTL code in argument!\n");
				fflush(logFile);
				return false;
			}

			fwprintf(logFile, L"DeviceIoControl returned!\n");

			// Check if our output buffer has stuff in it
			if (bytesReturned > 0)
			{
				fwprintf(logFile, L"sendIOCTL: Bytes were returned!\n");
			}
			else
				fwprintf(logFile, L"sendIOCTL: No bytes returned!\n");

			CloseHandle(hDevice);

			fflush(logFile);

			return true;
		}
		else
		{
			//ShowError(TEXT("_tmain"));
			fwprintf(logFile, L"Could not find device!\n");
			continue;
		}
	}

	fwprintf(logFile, L"Could not send IOCTL!\n");

	fflush(logFile);

	return false;
}

/////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

BOOL getDataExchangePath(WCHAR* varname)
{
	DWORD dwErr;

	//DWORD dwRet = GetEnvironmentVariableW(L"programdata", datax_path, BUFSIZE * sizeof(WCHAR));
	DWORD dwRet = GetEnvironmentVariableW(varname, datax_path, BUFSIZE * sizeof(WCHAR));

	if(0 == dwRet)
	{
		fwprintf(debugFile3, L"Error while getting environment variable \"%s\"!\n", varname);

		dwErr = GetLastError();

		if( ERROR_ENVVAR_NOT_FOUND == dwErr )
		{
			fwprintf(debugFile3, L"Environment variable does not exist!\n");
		}

		return false;
	}
	else if(BUFSIZE < dwRet)
	{
		fwprintf(debugFile3, L"Buffer not long enough to hold value of environment variable \"%s\"!\n", varname);
		return false;
	}
	else
	{
		fwprintf(debugFile3, L"The environment variable value is: %s\n", datax_path);
		return true;
	}
}

/*
BOOL findListsFile()
{
   //on Vista+: C:\Users\<username>
   //on XP: C:\Documents and Settings\<username>

   WIN32_FIND_DATA FindFileData;
   HANDLE hFind;

   hFind = FindFirstFile(L"C:\\Users", &FindFileData);

   if (hFind == INVALID_HANDLE_VALUE) 
   {
      fwprintf (debugFile3, L"FindFirstFile failed!\n");
	  ShowLastError(TEXT("findListsFile"));
      return false;
   } 
   else 
   {
      fwprintf (debugFile3, L"The first file found is: %s\n", FindFileData.cFileName);
	  wcscpy(ListsFilePath, FindFileData.cFileName);
      FindClose(hFind);
	  return true;
   }
}
*/

/*
BOOL readByteStream(WCHAR* buffer)
{
	WCHAR file_path[BUFSIZE];
	BOOL bRet = false;

	if (!getDataExchangePath(L"programdata"))
	{
		fwprintf(debugFile3, L"Could not get file exchange path!\n");
		return false;
	}

	wcscpy(file_path, datax_path);
	//wcscat(file_path, L"\\adsentinel_fromflex.bin");
	wcscat(file_path, L"\\WCSDialog\\Local Store\\wcss_lists.bin");

	fwprintf(debugFile3, L"The full file path to read the byte stream from is: %s\n", file_path);

	//return true; //for debug purposes

	HANDLE hFile = CreateFileW( file_path,
								GENERIC_READ,             //DesiredAccess
								0,                        //ShareMode
								NULL,                     //SecurityAttributes
								OPEN_EXISTING,            //CreationDispositions
								FILE_ATTRIBUTE_HIDDEN,    //FlagsAndAttributes 
								NULL );                   //TemplateFile

	DWORD bytesRead = 0;

	if ( !ReadFile(hFile, buffer, BUFSIZE * sizeof(WCHAR), &bytesRead, NULL) )
	{
		fwprintf(debugFile3, L"Could not read byte stream from file!\n");
		ShowLastError(TEXT("readByteStream"));
		bRet = false;
	}
	else
	{
		//*(buffer + bytesRead) = 0;

		fwprintf(debugFile3, L"Successfully read this byte stream from file: %s\n", buffer);
		bRet = true;
	}

	CloseHandle(hFile);

	return bRet;
}

BOOL writeByteStream(WCHAR* buffer)
{
	WCHAR file_path[BUFSIZE];
	BOOL bRet = false;

	if (!getDataExchangePath(L"programdata"))
	{
		fwprintf(debugFile3, L"Could not get file exchange path!\n");
		return false;
	}

	wcscpy(file_path, datax_path);
	//wcscat(file_path, L"\\adsentinel_fromservice.bin");
	wcscat(file_path, L"\\WCSDialog\\Local Store\\wcss_path.bin");

	fwprintf(debugFile3, L"The full file path to write the byte stream to is: %s\n", file_path);

	HANDLE hFile = CreateFileW( file_path,
					            //MAXIMUM_ALLOWED,
								GENERIC_WRITE,
								0,
								NULL,
								CREATE_ALWAYS,
								FILE_ATTRIBUTE_HIDDEN,
								NULL );
				
	DWORD bytesWritten = 0;

	if ( !WriteFile(hFile, buffer, BUFSIZE, &bytesWritten, NULL) )
	{
		fwprintf(debugFile3, L"Could not write byte stream to file!\n");
		ShowLastError(TEXT("writeByteStream"));
		bRet = false;
	}
	else
	{
		fwprintf(debugFile3, L"Successfully wrote byte stream to file!\n");
		bRet = true;
	}

	CloseHandle(hFile);

	return bRet;
}
*/

BOOL getUserName(WCHAR* UserName)
{
	_wremove(AppPathCat(L"\\username.txt"));

	//output status text to file
	ShellExecuteSynched(L"runas", AppPathCat(L"\\getusername.bat"), NULL, AppPath, SW_HIDE, (DWORD)15000);
	
	//determine status out of text file size
	HANDLE hFile = CreateFileW(AppPathCat(L"\\username.txt"), GENERIC_READ, 0, NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
	
	//GetFileSizeEx(hFile, &fileSize);
	
	DWORD bytesRead = 0;

	if ( !ReadFile(hFile, UserName, UNMSIZE, &bytesRead, NULL) )
	{
		fwprintf(debugFile3, L"Error: Failed to get user name!\n");
		ShowLastError(TEXT("ReadFile"));
		return false;
	}

	CloseHandle(hFile);

	*(UserName + bytesRead/sizeof(WCHAR)) = 0;

	//delete output text file
	_wremove(AppPathCat(L"\\username.txt"));

    //return 1 if running and 0 if not
	if (bytesRead > 0)
	{
		fwprintf(debugFile3, L"Retrieved user name is: %s\n", UserName);
		return TRUE;
	}
	else
	{
		fwprintf(debugFile3, L"Error: No bytes read!\n");
		return FALSE;
	}
}

BOOL getProcessName(DWORD processID, WCHAR* processName, UINT processNameSize)
{
	BOOL bRet = FALSE;

    //TCHAR szProcessName[MAX_PATH] = TEXT("<unknown>");

    // Get a handle to the process.
    HANDLE hProcess = OpenProcess( PROCESS_QUERY_INFORMATION |
                                   PROCESS_VM_READ,
                                   FALSE, processID );

    // Get the process name.
    if (NULL != hProcess )
    {
        HMODULE hMod;
        DWORD cbNeeded;

        if ( EnumProcessModules( hProcess, &hMod, sizeof(hMod), &cbNeeded) )
        {
			DWORD charsWritten = 0;

            charsWritten = GetModuleBaseName( hProcess, hMod, processName, processNameSize / sizeof(WCHAR) );
			
			*(processName + charsWritten) = 0;
			
			fwprintf(debugFile3, L"getProcessName: chars written: %d\n", charsWritten);
			fwprintf(debugFile3, L"getProcessName: process name we got is: %s\n", processName);

			bRet = TRUE;
        }
    }
	else
	{
		fwprintf(debugFile3, L"Error: Could not get process name!\n");

		bRet = NULL;
	}

    // Print the process name and identifier.
    //_tprintf( TEXT("%s  (PID: %u)\n"), szProcessName, processID );

    // Release the handle to the process.
    CloseHandle( hProcess );

	return bRet;
}

BOOL getUserName2(WCHAR* UserName)
{
	BOOL bRet = false;

    // Get the list of process identifiers.
    DWORD aProcesses[1024], cbNeeded, cProcesses;
    unsigned int i;

	WCHAR processName[1024];
	UINT processNameSize = sizeof(processName);


    if ( !EnumProcesses( aProcesses, sizeof(aProcesses), &cbNeeded ) )
    {
		fwprintf(debugFile3, L"Error: Could not enumerate processes!\n");
        return false;
    }


    // Calculate how many process identifiers were returned.
    cProcesses = cbNeeded / sizeof(DWORD);

    // Go through the name and process identifier for each process.
    for ( i = 0; i < cProcesses; i++ )
    {
        if( aProcesses[i] != 0 )
        {
            if ( getProcessName(aProcesses[i], processName, processNameSize) )
			{
				if ( wcsstr(processName, L"WCSDialog.exe") )
				{
					fwprintf(debugFile3, L"Found our process!\n");

					// Get a handle to the process.
					HANDLE hProcess = OpenProcess( PROCESS_QUERY_INFORMATION | PROCESS_VM_READ, FALSE, aProcesses[i] );
					
					HANDLE Token;

					if ( OpenProcessToken(hProcess, TOKEN_QUERY, &Token) )
					{
						//TOKEN_USER Token_User;
						BYTE buff[4096];
						TOKEN_USER* Token_User = (TOKEN_USER*) buff;

						DWORD bytesNeeded;

						if ( GetTokenInformation(Token, (TOKEN_INFORMATION_CLASS)1 , Token_User, sizeof(buff), &bytesNeeded) )
						{
							//DWORD dwSize = 0;
							SID_NAME_USE SidType;
							//char lpName[MAX_NAME];
							//char lpDomain[MAX_NAME];
							WCHAR DomainName[1024];
							DWORD DomainNameSize = 1024;

							DWORD UserNameSize = UNMSIZE;
							//SID_IDENTIFIER_AUTHORITY SIDAuth = SECURITY_NT_AUTHORITY;

							if( LookupAccountSid( NULL, (*Token_User).User.Sid, UserName, &UserNameSize, 
								                  DomainName, &DomainNameSize, &SidType ) ) 
							{
								fwprintf(debugFile3, L"Success: Got this user name: %s\n", UserName);

								bRet = true;
							}
							else
							{
								fwprintf(debugFile3, L"Error: Could not look up account SID!\n");
								ShowLastError(TEXT("LookupAccountSid"));
							}
						}
						else
						{
							fwprintf(debugFile3, L"Error: Could not get token information!\n");

							if (bytesNeeded > sizeof(TOKEN_USER))
							{
								fwprintf(debugFile3, L"Error: GetTokenInformation needs more space!\n");
							}
						}
					}
					else
					{
						fwprintf(debugFile3, L"Error: Could not open process token!\n");
					}

					CloseHandle(hProcess);
				}
			}
        }
    }

	return bRet;

}

BOOL getListsFilePath()
{
	if (!getUserName2(UserName))
	{
		fwprintf(debugFile3, L"Error: Failed to get user name!\n");
		return false;
	}

	wcscpy(ListsFilePath, L"C:\\Users\\");
	wcscat(ListsFilePath, UserName);
	wcscat(ListsFilePath, L"\\AppData\\Roaming\\WCSDialog\\Local Store\\wcss_lists.txt");

	fwprintf(debugFile3, L"Full lists file path is: %s\n", ListsFilePath);

	return true;
}

BOOL getURPathFilePath()
{
	if (!getUserName2(UserName))
	{
		fwprintf(debugFile3, L"Error: Failed to get user name!\n");
		return false;
	}

	wcscpy(URPath, L"C:\\Users\\");
	wcscat(URPath, UserName);
	//wcscat(URPath, L"\\AppData\\Roaming\\WCSDialog\\Local Store\\wcss_path.txt");
	wcscat(URPath, L"\\AppData\\Roaming\\wcss_path.txt");

	fwprintf(debugFile3, L"URPath file path is: %s\n", URPath);

	return true;
}

BOOL readUTF8FileToWString(WCHAR* buffer)
{
	/*
	WCHAR file_path[BUFSIZE];

	if (!getDataExchangePath())
	{
		fwprintf(debugFile3, L"Could not get file exchange path!\n");
		return false;
	}

	wcscpy(file_path, datax_path);
	wcscat(file_path, L"\\WCSDialog\\Local Store\\wcss_lists.txt");
	*/

	BOOL bRet = false;

	//findListsFile();

	if (!getListsFilePath())
	{
		fwprintf(debugFile3, L"Error: Failed to get lists file path!\n");
		return false;
	}

	fwprintf(debugFile3, L"The full file path to read UTF-8 text from is: %s\n", ListsFilePath);

    FILE* f = _wfopen(ListsFilePath, L"rt, ccs=UTF-8");

    // Failed to open file
    if (f == NULL)
    {
        fwprintf(debugFile3, L"Failed to open file at: %s\n", ListsFilePath);
		ShowLastError(TEXT("readUTF8FileToWString"));
        return false;
    }

	fseek(f, 0, SEEK_END); // seek to end of file
	long filesize = ftell(f); // get current file pointer
	fseek(f, 0, SEEK_SET); // seek back to beginning of file

    // Read entire file contents in to memory
    if (filesize > 0)
    {
        //size_t wchars_read = fread(buffer, sizeof(WCHAR), filesize, f);
		fgetws(buffer, LISTS_SIZE, f);
		fwprintf(debugFile3, L"Successfully read this UTF-8 string from file: %s\n", buffer);
		bRet = true;
    }
	else
	{
		fwprintf(debugFile3, L"File appears empty!\n");
		bRet = true;
	}

    fclose(f);

	fflush(debugFile3);

	return bRet;
}

BOOL writeWStringToUTF8File(WCHAR* buffer)
{
	//WCHAR file_path[BUFSIZE];
	BOOL bRet = false;

	/*
	if (!getDataExchangePath(L"programdata"))
	{
		fwprintf(debugFile3, L"Could not get file exchange path!\n");
		return false;
	}

	wcscpy(file_path, datax_path);
	//wcscat(file_path, L"\\wcss\\wcss_path.txt"); //the directory needs to be created first
	wcscat(file_path, L"\\wcss_path.txt");

	fwprintf(debugFile3, L"The full file path to write UTF-8 text to is: %s\n", file_path);
	*/

	if (!getURPathFilePath())
	{
		fwprintf(debugFile3, L"Error: Failed to get URPath file path!\n");
		return false;
	}

	fwprintf(debugFile3, L"The full file path to write UTF-8 text to is: %s\n", URPath);

	_wremove(URPath);

    FILE* f = _wfopen(URPath, L"wt, ccs=UTF-8");

    // Failed to open file
    if (f == NULL)
    {
        fwprintf(debugFile3, L"Failed to open file at: %s\n", URPath);
		ShowLastError(TEXT("writeWStringToUTF8File"));
        return false;
    }

	size_t strlen = wcslen(buffer);

    // Write buffer contents to UTF-8 file
    //size_t wchars_written = fwrite(buffer, sizeof(WCHAR), strlen, f);
	int res = fputws(buffer, f);

	fclose(f);

	if (res < 0)
	{
		fwprintf(debugFile3, L"Successfully wrote the WCHAR string to UTF-8 file!\n");
		bRet = true;
	}
	else
	{
		fwprintf(debugFile3, L"Error while writing the WCHAR string to UTF-8 file!");
		ShowLastError(TEXT("writeWStringToUTF8File"));
		bRet = false;
	}

	fflush(debugFile3);

	return bRet;
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

/*
void getHTTPS(WCHAR* domain, WCHAR* path)
{
	DWORD dwSize = 0;
	DWORD dwDownloaded = 0;
	//LPSTR pszOutBuffer;
	BOOL  bResults = FALSE;
	HINTERNET  hSession = NULL, 
		       hConnect = NULL,
			   hRequest = NULL;

	// Use WinHttpOpen to obtain a session handle.
	hSession = WinHttpOpen( L"WinHTTP Example/1.0",  
							WINHTTP_ACCESS_TYPE_DEFAULT_PROXY,
							WINHTTP_NO_PROXY_NAME, 
							WINHTTP_NO_PROXY_BYPASS, 0 );

	// Specify an HTTP server.
	if( hSession )
		//hConnect = WinHttpConnect( hSession, L"www.microsoft.com", INTERNET_DEFAULT_HTTPS_PORT, 0 );
		hConnect = WinHttpConnect( hSession, domain, INTERNET_DEFAULT_HTTPS_PORT, 0 );

	// Create an HTTP request handle.
	if( hConnect )
		hRequest = WinHttpOpenRequest( hConnect, L"GET", path,
									   NULL, WINHTTP_NO_REFERER, 
									   WINHTTP_DEFAULT_ACCEPT_TYPES, 
									   WINHTTP_FLAG_SECURE );

	// Send a request.
	if( hRequest )
		bResults = WinHttpSendRequest( hRequest,
									   WINHTTP_NO_ADDITIONAL_HEADERS, 0,
									   WINHTTP_NO_REQUEST_DATA, 0, 
									   0, 0 );


	// End the request.
	if( bResults )
		bResults = WinHttpReceiveResponse( hRequest, NULL );

	// Keep checking for data until there is nothing left.
	if( bResults )
	{
		fprintf(debugFile5, "\n\n---CONTENT BEGIN---\n");

		do 
		{
			// Check for available data.
			dwSize = 0;
			if( !WinHttpQueryDataAvailable( hRequest, &dwSize ) )
				fprintf(debugFile5, "Error %u in WinHttpQueryDataAvailable\n", GetLastError() );

			// Allocate space for the buffer.
			pszOutBuffer = new char[dwSize+1];

			if( !pszOutBuffer )
			{
				fprintf(debugFile5, "Out of memory\n");
				dwSize=0;
			}
			else
			{
				// Read the data.
				ZeroMemory( pszOutBuffer, dwSize+1 );

				if( !WinHttpReadData( hRequest, (LPVOID)pszOutBuffer, dwSize, &dwDownloaded ) )
					fprintf(debugFile5, "Error %u in WinHttpReadData\n", GetLastError() );
				else
					fprintf(debugFile5, "%s", pszOutBuffer );

				// Free the memory allocated to the buffer.
				delete [] pszOutBuffer;
			}
		} while( dwSize > 0 );

		fprintf(debugFile5, "\n---CONTENT END---\n\n");
	 }


	// Report any errors.
	if( !bResults )
		fprintf(debugFile5, "Error %d has occurred.\n", GetLastError() );

	fflush(debugFile5);

	// Close any open handles.
	if( hRequest ) WinHttpCloseHandle( hRequest );
	if( hConnect ) WinHttpCloseHandle( hConnect );
	if( hSession ) WinHttpCloseHandle( hSession );
}
*/

BOOL getHTTPSText(WCHAR* domain, WCHAR* path)
{
	BOOL bRet = FALSE;

	DWORD dwSize = 0;
	DWORD dwDownloaded = 0;

	//LPSTR pszOutBuffer;

	BOOL  bResults = FALSE;

	HINTERNET  hSession = NULL,
		hConnect = NULL,
		hRequest = NULL;

	//FILE* httpsDebug = fopen("C:\\https-debug.txt", "a");
	//fprintf(httpsDebug, "------------------------------------------------------------------------\n");
	//fprintf(httpsDebug, "getHTTPSText() will try to connect to %S%S\n", domain, path);
	//fflush(httpsDebug);

	// Use WinHttpOpen to obtain a session handle.
	hSession = WinHttpOpen(L"WinHTTP Example/1.0",
		WINHTTP_ACCESS_TYPE_DEFAULT_PROXY,
		WINHTTP_NO_PROXY_NAME,
		WINHTTP_NO_PROXY_BYPASS, 0);

	if (!hSession)
	{
		//fprintf(httpsDebug, "Could not open https session\n");
		//fflush(httpsDebug);
		goto cleanup;
	}

	// Specify an HTTP server.
	if (hSession)
		//hConnect = WinHttpConnect( hSession, L"www.microsoft.com", INTERNET_DEFAULT_HTTPS_PORT, 0 );
		hConnect = WinHttpConnect(hSession, domain, INTERNET_DEFAULT_HTTPS_PORT, 0);

	if (!hConnect)
	{
		//fprintf(httpsDebug, "Could not do https connect\n");
		//fflush(httpsDebug);
		//logToService(L"OTPUpdater", L"Could not do HTTPS connect");
		goto cleanup;
	}

	// Create an HTTP request handle.
	if (hConnect)
		hRequest = WinHttpOpenRequest(hConnect, L"GET", path,
		NULL, WINHTTP_NO_REFERER,
		WINHTTP_DEFAULT_ACCEPT_TYPES,
		WINHTTP_FLAG_SECURE | WINHTTP_FLAG_REFRESH);

	if (!hRequest)
	{
		//fprintf(httpsDebug, "Could not open https request\n");
		//fflush(httpsDebug);
		//logToService(L"OTPUpdater", L"Could not open HTTPS request");
		goto cleanup;
	}

	// Send a request.
	if (hRequest)
		bResults = WinHttpSendRequest(hRequest,
		WINHTTP_NO_ADDITIONAL_HEADERS, 0,
		WINHTTP_NO_REQUEST_DATA, 0,
		0, 0);

	if (!bResults)
	{
		//fprintf(httpsDebug, "Could not send https request\n");
		//fflush(httpsDebug);
		//logToService(L"OTPUpdater", L"Could not send HTTPS request");
		goto cleanup;
	}

	if (bResults)
		bResults = WinHttpReceiveResponse(hRequest, NULL);

	if (!bResults)
	{
		//fprintf(httpsDebug, "Could not receive https response\n");
		//fflush(httpsDebug);
		//logToService(L"OTPUpdater", L"Could not receive HTTPS response");
		goto cleanup;
	}

	ZeroMemory(JSONResponse, sizeof(JSONResponse));

	// Keep checking for data until there is nothing left
	if (bResults)
	{
		//fprintf(debugFile5, "\n\n---CONTENT BEGIN---\n");
		//fprintf(httpsDebug, "Start of download\n");
		//fflush(httpsDebug);

		do
		{
			// Check for available data
			dwSize = 0;

			if (!WinHttpQueryDataAvailable(hRequest, &dwSize))
			{
				//fprintf(debugFile5, "Error %u in WinHttpQueryDataAvailable\n", GetLastError() );
				//fprintf(httpsDebug, "Error %u in WinHttpQueryDataAvailable\n", GetLastError() );
				//fflush(httpsDebug);
				//logToService(L"OTPUpdater", L"Error in WinHttpQueryDataAvailable");
				goto cleanup;
			}

			// Allocate space for the buffer
			pszOutBuffer = new char[dwSize + 1];

			if (!pszOutBuffer)
			{
				//fprintf(debugFile5, "Out of memory\n");
				//fprintf(httpsDebug, "Out of memory\n");
				//fflush(httpsDebug);
				//logToService(L"OTPUpdater", L"Out of memory");
				dwSize = 0;
				goto cleanup;
			}
			else
			{
				// Read the data
				ZeroMemory(pszOutBuffer, dwSize + 1);

				if (!WinHttpReadData(hRequest, (LPVOID)pszOutBuffer, dwSize, &dwDownloaded))
				{
					//fprintf(debugFile5, "Error %u in WinHttpReadData\n", GetLastError() );
					//fprintf(httpsDebug, "Error %u in WinHttpReadData\n", GetLastError() );
					//fflush(httpsDebug);
					//logToService(L"OTPUpdater", L"Error in WinHttpReadData");
					goto cleanup;
				}
				else
				{
					//fwrite(pszOutBuffer, sizeof(char), dwDownloaded, outFile);
					//fprintf(httpsDebug, "%s", pszOutBuffer );
					//fflush(httpsDebug);
					strcat(JSONResponse, pszOutBuffer);
				}

				// Free the memory allocated to the buffer
				delete[] pszOutBuffer;
			}

		} while (dwSize > 0);

		//fprintf(debugFile5, "\n---CONTENT END---\n\n");
		//fprintf(httpsDebug, "End of download\n");
		//fflush(httpsDebug);
	}

	/*
	FILE* json = fopen("C:\\json.txt", "w");
	fprintf(json, "%s\n", JSONResponse);
	fclose(json);
	*/

	bRet = TRUE;

cleanup:

	//fclose(httpsDebug);

	// Close any open handles
	if (hRequest) WinHttpCloseHandle(hRequest);
	if (hConnect) WinHttpCloseHandle(hConnect);
	if (hSession) WinHttpCloseHandle(hSession);

	return bRet;
}

BOOL getHTTPS(WCHAR* domain, WCHAR* path, WCHAR* exename)
{
	BOOL bRet = FALSE;

	DWORD dwSize = 0;
	DWORD dwDownloaded = 0;
	//LPSTR pszOutBuffer;
	BOOL  bResults = FALSE;
	HINTERNET  hSession = NULL,
		hConnect = NULL,
		hRequest = NULL;

	//FILE* httpsDebug = fopen("C:\\https-debug.txt", "w");

	//if (!httpsDebug) goto cleanup;

	FILE* outFile = _wfopen(AppPathCat(exename), L"wb");

	if (!outFile)
	{
		//fprintf(httpsDebug, "Could not open outfile\n");
		//logToService(L"OTPUpdater", L"Could not open outfile in getHTTPS", L"Error");
		goto cleanup;
	}

	// Use WinHttpOpen to obtain a session handle.
	hSession = WinHttpOpen(L"WinHTTP Example/1.0",
		WINHTTP_ACCESS_TYPE_DEFAULT_PROXY,
		WINHTTP_NO_PROXY_NAME,
		WINHTTP_NO_PROXY_BYPASS, 0);

	if (!hSession)
	{
		//fprintf(httpsDebug, "Could not open https session\n");
		//logToService(L"OTPUpdater", L"Could not open HTTPS session in getHTTPS", L"Error");
		goto cleanup;
	}

	// Specify an HTTP server.
	if (hSession)
		//hConnect = WinHttpConnect( hSession, L"www.microsoft.com", INTERNET_DEFAULT_HTTPS_PORT, 0 );
		hConnect = WinHttpConnect(hSession, domain, INTERNET_DEFAULT_HTTPS_PORT, 0);

	if (!hConnect)
	{
		//logToService(L"OTPUpdater", L"Could not do HTTPS connect in getHTTPS", L"Error");
		//fprintf(httpsDebug, "Could not do https connect\n");
		goto cleanup;
	}

	// Create an HTTP request handle.
	if (hConnect)
		hRequest = WinHttpOpenRequest(hConnect, L"GET", path,
		NULL, WINHTTP_NO_REFERER,
		WINHTTP_DEFAULT_ACCEPT_TYPES,
		WINHTTP_FLAG_REFRESH | WINHTTP_FLAG_SECURE);

	if (!hRequest)
	{
		//fprintf(httpsDebug, "Could not open https request\n");
		//logToService(L"OTPUpdater", L"Could not open HTTPS request in getHTTPS", L"Error");
		goto cleanup;
	}

	// Send a request.
	if (hRequest)
		bResults = WinHttpSendRequest(hRequest,
		WINHTTP_NO_ADDITIONAL_HEADERS, 0,
		WINHTTP_NO_REQUEST_DATA, 0,
		0, 0);

	if (!bResults)
	{
		//fprintf(httpsDebug, "Could not send https request\n");
		//logToService(L"OTPUpdater", L"Could not send HTTPS request in getHTTPS", L"Error");
		goto cleanup;
	}

	if (bResults)
		bResults = WinHttpReceiveResponse(hRequest, NULL);

	if (!bResults)
	{
		//fprintf(httpsDebug, "Could not receive https response\n");
		//logToService(L"OTPUpdater", L"Could not receive HTTPS response in getHTTPS", L"Error");
		goto cleanup;
	}

	// Keep checking for data until there is nothing left
	if (bResults)
	{
		//fprintf(debugFile5, "\n\n---CONTENT BEGIN---\n");
		//fprintf(httpsDebug, "Start of download\n");
		//fflush(httpsDebug);

		do
		{
			// Check for available data
			dwSize = 0;

			if (!WinHttpQueryDataAvailable(hRequest, &dwSize))
			{
				//fprintf(debugFile5, "Error %u in WinHttpQueryDataAvailable\n", GetLastError() );
				//fprintf(httpsDebug, "Error %u in WinHttpQueryDataAvailable\n", GetLastError() );
				//logToService(L"OTPUpdater", L"Error in WinHttpQueryDataAvailable in getHTTPS", L"Error");
				goto cleanup;
			}

			// Allocate space for the buffer
			pszOutBuffer = new char[dwSize + 1];

			if (!pszOutBuffer)
			{
				//fprintf(debugFile5, "Out of memory\n");
				//fprintf(httpsDebug, "Out of memory\n");
				//logToService(L"OTPUpdater", L"Out of memory in getHTTPS", L"Error");
				dwSize = 0;
				goto cleanup;
			}
			else
			{
				// Read the data
				ZeroMemory(pszOutBuffer, dwSize + 1);

				if (!WinHttpReadData(hRequest, (LPVOID)pszOutBuffer, dwSize, &dwDownloaded))
				{
					//fprintf(debugFile5, "Error %u in WinHttpReadData\n", GetLastError() );
					//fprintf(httpsDebug, "Error %u in WinHttpReadData\n", GetLastError() );
					//logToService(L"OTPUpdater", L"Error in WinHTTPReadData in getHTTPS", L"Error");
					goto cleanup;
				}
				else
				{
					fwrite(pszOutBuffer, sizeof(char), dwDownloaded, outFile);
					//fprintf(debugFile5, "%s", pszOutBuffer );
					//fprintf(httpsDebug, "%s", pszOutBuffer );
					//fprintf(httpsDebug, "Wrote %d bytes to outfile\n", dwDownloaded);
				}

				// Free the memory allocated to the buffer
				delete[] pszOutBuffer;
			}

		} while (dwSize > 0);

		//fprintf(debugFile5, "\n---CONTENT END---\n\n");
		//fprintf(httpsDebug, "End of download\n");
		//fflush(httpsDebug);
	}

	bRet = TRUE;

cleanup:

	//fflush(httpsDebug);

	//fflush(debugFile5);

	//fclose(httpsDebug);

	fclose(outFile);

	// Close any open handles
	if (hRequest) WinHttpCloseHandle(hRequest);
	if (hConnect) WinHttpCloseHandle(hConnect);
	if (hSession) WinHttpCloseHandle(hSession);

	return bRet;
}

BOOL getHTTPText(WCHAR* domain, WCHAR* path)
{
	BOOL bRet = FALSE;

	DWORD dwSize = 0;
	DWORD dwDownloaded = 0;

	//LPSTR pszOutBuffer;

	BOOL  bResults = FALSE;

	HINTERNET  hSession = NULL,
		hConnect = NULL,
		hRequest = NULL;

	//FILE* httpsDebug = fopen("C:\\https-debug.txt", "w");

	// Use WinHttpOpen to obtain a session handle.
	hSession = WinHttpOpen(L"WinHTTP Example/1.0",
		WINHTTP_ACCESS_TYPE_DEFAULT_PROXY,
		WINHTTP_NO_PROXY_NAME,
		WINHTTP_NO_PROXY_BYPASS, 0);

	if (!hSession)
	{
		//fprintf(httpsDebug, "Could not open http session\n");
		//fflush(httpsDebug);
		goto cleanup;
	}

	// Specify an HTTP server.
	if (hSession)
		//hConnect = WinHttpConnect( hSession, L"www.microsoft.com", INTERNET_DEFAULT_HTTPS_PORT, 0 );
		hConnect = WinHttpConnect(hSession, domain, INTERNET_DEFAULT_HTTP_PORT, 0);

	if (!hConnect)
	{
		//fprintf(httpsDebug, "Could not do http connect\n");
		//fflush(httpsDebug);
		goto cleanup;
	}

	// Create an HTTP request handle.
	if (hConnect)
		hRequest = WinHttpOpenRequest(hConnect, L"GET", path,
		NULL, WINHTTP_NO_REFERER,
		WINHTTP_DEFAULT_ACCEPT_TYPES,
		WINHTTP_FLAG_REFRESH);

	if (!hRequest)
	{
		//fprintf(httpsDebug, "Could not open http request\n");
		//fflush(httpsDebug);
		goto cleanup;
	}

	// Send a request.
	if (hRequest)
		bResults = WinHttpSendRequest(hRequest,
		WINHTTP_NO_ADDITIONAL_HEADERS, 0,
		WINHTTP_NO_REQUEST_DATA, 0,
		0, 0);

	if (!bResults)
	{
		//fprintf(httpsDebug, "Could not send http request\n");
		//fflush(httpsDebug);
		goto cleanup;
	}

	if (bResults)
		bResults = WinHttpReceiveResponse(hRequest, NULL);

	if (!bResults)
	{
		//fprintf(httpsDebug, "Could not receive http response\n");
		//fflush(httpsDebug);
		goto cleanup;
	}

	ZeroMemory(JSONResponse, sizeof(JSONResponse));

	// Keep checking for data until there is nothing left
	if (bResults)
	{
		//fprintf(debugFile5, "\n\n---CONTENT BEGIN---\n");
		//fprintf(httpsDebug, "Start of download\n");
		//fflush(httpsDebug);

		do
		{
			// Check for available data
			dwSize = 0;

			if (!WinHttpQueryDataAvailable(hRequest, &dwSize))
			{
				//fprintf(debugFile5, "Error %u in WinHttpQueryDataAvailable\n", GetLastError() );
				//fprintf(httpsDebug, "Error %u in WinHttpQueryDataAvailable\n", GetLastError() );
				//fflush(httpsDebug);
				goto cleanup;
			}

			// Allocate space for the buffer
			pszOutBuffer = new char[dwSize + 1];

			if (!pszOutBuffer)
			{
				//fprintf(debugFile5, "Out of memory\n");
				//fprintf(httpsDebug, "Out of memory\n");
				//fflush(httpsDebug);
				dwSize = 0;
				goto cleanup;
			}
			else
			{
				// Read the data
				ZeroMemory(pszOutBuffer, dwSize + 1);

				if (!WinHttpReadData(hRequest, (LPVOID)pszOutBuffer, dwSize, &dwDownloaded))
				{
					//fprintf(debugFile5, "Error %u in WinHttpReadData\n", GetLastError() );
					//fprintf(httpsDebug, "Error %u in WinHttpReadData\n", GetLastError() );
					//fflush(httpsDebug);
					goto cleanup;
				}
				else
				{
					//fwrite(pszOutBuffer, sizeof(char), dwDownloaded, outFile);
					//fprintf(httpsDebug, "%s", pszOutBuffer );
					//fflush(httpsDebug);
					strcat(JSONResponse, pszOutBuffer);
				}

				// Free the memory allocated to the buffer
				delete[] pszOutBuffer;
			}

		} while (dwSize > 0);

		//fprintf(debugFile5, "\n---CONTENT END---\n\n");
		//fprintf(httpsDebug, "End of download\n");
		//fflush(httpsDebug);
	}

	/*
	FILE* json = fopen("C:\\json.txt", "w");
	fprintf(json, "%s\n", JSONResponse);
	fclose(json);
	*/

	bRet = TRUE;

cleanup:

	// Close any open handles
	if (hRequest) WinHttpCloseHandle(hRequest);
	if (hConnect) WinHttpCloseHandle(hConnect);
	if (hSession) WinHttpCloseHandle(hSession);

	//fclose(httpsDebug);

	return bRet;
}

BOOL getHTTP(WCHAR* domain, WCHAR* path, WCHAR* exename)
{
	BOOL bRet = FALSE;

	DWORD dwSize = 0;
	DWORD dwDownloaded = 0;
	//LPSTR pszOutBuffer;
	BOOL  bResults = FALSE;
	HINTERNET  hSession = NULL,
		hConnect = NULL,
		hRequest = NULL;

	//FILE* httpsDebug = fopen("C:\\https-debug.txt", "w");

	//if (!httpsDebug) goto cleanup;

	FILE* outFile = _wfopen(AppPathCat(exename), L"wb");

	if (!outFile)
	{
		//fprintf(httpsDebug, "Could not open outfile\n");
		goto cleanup;
	}

	// Use WinHttpOpen to obtain a session handle.
	hSession = WinHttpOpen(L"WinHTTP Example/1.0",
		WINHTTP_ACCESS_TYPE_DEFAULT_PROXY,
		WINHTTP_NO_PROXY_NAME,
		WINHTTP_NO_PROXY_BYPASS, 0);

	if (!hSession)
	{
		//fprintf(httpsDebug, "Could not open https session\n");
		goto cleanup;
	}

	// Specify an HTTP server.
	if (hSession)
		//hConnect = WinHttpConnect( hSession, L"www.microsoft.com", INTERNET_DEFAULT_HTTPS_PORT, 0 );
		hConnect = WinHttpConnect(hSession, domain, INTERNET_DEFAULT_HTTP_PORT, 0);

	if (!hConnect)
	{
		//fprintf(httpsDebug, "Could not do https connect\n");
		goto cleanup;
	}

	// Create an HTTP request handle.
	if (hConnect)
		hRequest = WinHttpOpenRequest(hConnect, L"GET", path,
		NULL, WINHTTP_NO_REFERER,
		WINHTTP_DEFAULT_ACCEPT_TYPES,
		WINHTTP_FLAG_REFRESH);

	if (!hRequest)
	{
		//fprintf(httpsDebug, "Could not open https request\n");
		goto cleanup;
	}

	// Send a request.
	if (hRequest)
		bResults = WinHttpSendRequest(hRequest,
		WINHTTP_NO_ADDITIONAL_HEADERS, 0,
		WINHTTP_NO_REQUEST_DATA, 0,
		0, 0);

	if (!bResults)
	{
		//fprintf(httpsDebug, "Could not send https request\n");
		goto cleanup;
	}

	if (bResults)
		bResults = WinHttpReceiveResponse(hRequest, NULL);

	if (!bResults)
	{
		//fprintf(httpsDebug, "Could not receive https response\n");
		goto cleanup;
	}

	// Keep checking for data until there is nothing left
	if (bResults)
	{
		//fprintf(debugFile5, "\n\n---CONTENT BEGIN---\n");
		//fprintf(httpsDebug, "Start of download\n");
		//fflush(httpsDebug);

		do
		{
			// Check for available data
			dwSize = 0;

			if (!WinHttpQueryDataAvailable(hRequest, &dwSize))
			{
				//fprintf(debugFile5, "Error %u in WinHttpQueryDataAvailable\n", GetLastError() );
				//fprintf(httpsDebug, "Error %u in WinHttpQueryDataAvailable\n", GetLastError() );
				goto cleanup;
			}

			// Allocate space for the buffer
			pszOutBuffer = new char[dwSize + 1];

			if (!pszOutBuffer)
			{
				//fprintf(debugFile5, "Out of memory\n");
				//fprintf(httpsDebug, "Out of memory\n");
				dwSize = 0;
				goto cleanup;
			}
			else
			{
				// Read the data
				ZeroMemory(pszOutBuffer, dwSize + 1);

				if (!WinHttpReadData(hRequest, (LPVOID)pszOutBuffer, dwSize, &dwDownloaded))
				{
					//fprintf(debugFile5, "Error %u in WinHttpReadData\n", GetLastError() );
					//fprintf(httpsDebug, "Error %u in WinHttpReadData\n", GetLastError() );
					goto cleanup;
				}
				else
				{
					fwrite(pszOutBuffer, sizeof(char), dwDownloaded, outFile);
					//fprintf(debugFile5, "%s", pszOutBuffer );
					//fprintf(httpsDebug, "%s", pszOutBuffer );
					//fprintf(httpsDebug, "Wrote %d bytes to outfile\n", dwDownloaded);
				}

				// Free the memory allocated to the buffer
				delete[] pszOutBuffer;
			}

		} while (dwSize > 0);

		//fprintf(debugFile5, "\n---CONTENT END---\n\n");
		//fprintf(httpsDebug, "End of download\n");
		//fflush(httpsDebug);
	}

	bRet = TRUE;
	//logToService(L"OTPUpdater", L"Successfully dowloaded file with getHTTP()", L"Error");

cleanup:

	//fflush(httpsDebug);

	//fflush(debugFile5);

	//fclose(httpsDebug);

	fclose(outFile);

	// Close any open handles
	if (hRequest) WinHttpCloseHandle(hRequest);
	if (hConnect) WinHttpCloseHandle(hConnect);
	if (hSession) WinHttpCloseHandle(hSession);

	return bRet;
}

BOOL getLocalHTTPText(WCHAR* domain, WCHAR* path)
{
	BOOL bRet = FALSE;

	DWORD dwSize = 0;
	DWORD dwDownloaded = 0;

	//LPSTR pszOutBuffer;

	BOOL  bResults = FALSE;

	HINTERNET  hSession = NULL,
		hConnect = NULL,
		hRequest = NULL;

	//FILE* httpsDebug = fopen("C:\\https-debug.txt", "w");

	// Use WinHttpOpen to obtain a session handle.
	hSession = WinHttpOpen(L"WinHTTP Example/1.0",
		WINHTTP_ACCESS_TYPE_DEFAULT_PROXY,
		WINHTTP_NO_PROXY_NAME,
		WINHTTP_NO_PROXY_BYPASS, 0);

	if (!hSession)
	{
		//fprintf(httpsDebug, "Could not open http session\n");
		//fflush(httpsDebug);
		goto cleanup;
	}

	// Specify an HTTP server.
	if (hSession)
		//hConnect = WinHttpConnect( hSession, L"www.microsoft.com", INTERNET_DEFAULT_HTTPS_PORT, 0 );
		hConnect = WinHttpConnect(hSession, domain, 27017, 0);

	if (!hConnect)
	{
		//fprintf(httpsDebug, "Could not do http connect\n");
		//fflush(httpsDebug);
		goto cleanup;
	}

	// Create an HTTP request handle.
	if (hConnect)
		hRequest = WinHttpOpenRequest(hConnect, L"GET", path,
		NULL, WINHTTP_NO_REFERER,
		WINHTTP_DEFAULT_ACCEPT_TYPES,
		WINHTTP_FLAG_REFRESH);

	if (!hRequest)
	{
		//fprintf(httpsDebug, "Could not open http request\n");
		//fflush(httpsDebug);
		goto cleanup;
	}

	// Send a request.
	if (hRequest)
		bResults = WinHttpSendRequest(hRequest,
		WINHTTP_NO_ADDITIONAL_HEADERS, 0,
		WINHTTP_NO_REQUEST_DATA, 0,
		0, 0);

	if (!bResults)
	{
		//fprintf(httpsDebug, "Could not send http request\n");
		//fflush(httpsDebug);
		goto cleanup;
	}

	if (bResults)
		bResults = WinHttpReceiveResponse(hRequest, NULL);

	if (!bResults)
	{
		//fprintf(httpsDebug, "Could not receive http response\n");
		//fflush(httpsDebug);
		goto cleanup;
	}

	ZeroMemory(JSONResponse, sizeof(JSONResponse));

	// Keep checking for data until there is nothing left
	if (bResults)
	{
		//fprintf(debugFile5, "\n\n---CONTENT BEGIN---\n");
		//fprintf(httpsDebug, "Start of download\n");
		//fflush(httpsDebug);

		do
		{
			// Check for available data
			dwSize = 0;

			if (!WinHttpQueryDataAvailable(hRequest, &dwSize))
			{
				//fprintf(debugFile5, "Error %u in WinHttpQueryDataAvailable\n", GetLastError() );
				//fprintf(httpsDebug, "Error %u in WinHttpQueryDataAvailable\n", GetLastError() );
				//fflush(httpsDebug);
				goto cleanup;
			}

			// Allocate space for the buffer
			pszOutBuffer = new char[dwSize + 1];

			if (!pszOutBuffer)
			{
				//fprintf(debugFile5, "Out of memory\n");
				//fprintf(httpsDebug, "Out of memory\n");
				//fflush(httpsDebug);
				dwSize = 0;
				goto cleanup;
			}
			else
			{
				// Read the data
				ZeroMemory(pszOutBuffer, dwSize + 1);

				if (!WinHttpReadData(hRequest, (LPVOID)pszOutBuffer, dwSize, &dwDownloaded))
				{
					//fprintf(debugFile5, "Error %u in WinHttpReadData\n", GetLastError() );
					//fprintf(httpsDebug, "Error %u in WinHttpReadData\n", GetLastError() );
					//fflush(httpsDebug);
					goto cleanup;
				}
				else
				{
					//fwrite(pszOutBuffer, sizeof(char), dwDownloaded, outFile);
					//fprintf(httpsDebug, "%s", pszOutBuffer );
					//fflush(httpsDebug);
					strcat(JSONResponse, pszOutBuffer);
				}

				// Free the memory allocated to the buffer
				delete[] pszOutBuffer;
			}

		} while (dwSize > 0);

		//fprintf(debugFile5, "\n---CONTENT END---\n\n");
		//fprintf(httpsDebug, "End of download\n");
		//fflush(httpsDebug);
	}

	/*
	FILE* json = fopen("C:\\json.txt", "w");
	fprintf(json, "%s\n", JSONResponse);
	fclose(json);
	*/

	//logToService(L"OTP", L"getHTTPText run successfully", L"Success");

	bRet = TRUE;

cleanup:

	// Close any open handles
	if (hRequest) WinHttpCloseHandle(hRequest);
	if (hConnect) WinHttpCloseHandle(hConnect);
	if (hSession) WinHttpCloseHandle(hSession);

	//fclose(httpsDebug);

	return bRet;
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

BOOL CreateNewGUID(PWCHAR cb2_guid)
{
	GUID aGUID;

	HRESULT result = CoCreateGuid(&aGUID);
	if (result != ERROR_SUCCESS)
	{
		return FALSE;
	}

	int len = StringFromGUID2(aGUID, cb2_guid, BUFSIZE2);
	if (len == 0)
	{
		return FALSE;
	}

	return TRUE;
}

BOOL readGenerateGUID()
{
	//FILE* guidf = fopen("C:\\GUID.txt", "w");

	BOOL bRet = FALSE;

	DWORD len = BUFSIZE2;
	//DWORD len = 36 * sizeof WCHAR;
	DWORD type = REG_SZ;

	ZeroMemory(GUIDKeyPath, BUFSIZE2);
	ZeroMemory(cb2_guid, BUFSIZE2);

	wcscpy(cb2_guid, L"11111111-1111-1111-1111-111111111111"); //use a generic GUID in case we cannot read from the registry

	wcscpy(GUIDKeyPath, L"SOFTWARE\\CAMBLOCKER2");

	LONG result = RegOpenKeyExW(HKEY_LOCAL_MACHINE, GUIDKeyPath, 0, KEY_READ, &GUIDKey);

	if (result == ERROR_SUCCESS)
	{
		//fprintf(guidf, "Opened GUID reg key\n");
		//fflush(guidf);

		bRet = TRUE;
	}
	else
	{
		//fprintf(guidf, "Could not open GUID reg key!\n");
		//fflush(guidf);

		result = RegCreateKeyEx(HKEY_LOCAL_MACHINE, GUIDKeyPath, 0, NULL, REG_OPTION_NON_VOLATILE, KEY_WRITE, NULL, &GUIDKey, NULL);

		if (result == ERROR_SUCCESS)
		{
			//fprintf(guidf, "Created new GUID reg key\n");
			//fflush(guidf);

			bRet = TRUE;
		}
		else
		{
			//fprintf(guidf, "Could not create new GUID reg key!\n");
			//fflush(guidf);

			bRet = FALSE;
			goto guidclose;
		}

		////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
		// New GUID creation
		if (CreateNewGUID(cb2_guid))
		{
			//fprintf(guidf, "Created this new GUID: %S\n", cb2_guid);
			//fflush(guidf);

			WCHAR* p1 = wcschr(cb2_guid, L'{');
			if (p1)
			{
				p1++;
			}
			else
			{
				//fprintf(guidf, "Could not find opening curly bracket in new GUID\n");
				//fflush(guidf);

				bRet = FALSE;
				goto guidclose;
			}

			WCHAR* p2 = wcsrchr(cb2_guid, L'}');
			if (p2)
			{
				*p2 = L'\0';
			}
			else
			{
				//fprintf(guidf, "Could not find closing curly bracket in new GUID\n");
				//fflush(guidf);

				bRet = FALSE;
				goto guidclose;
			}

			WCHAR temp[BUFSIZE2];
			ZeroMemory(temp, BUFSIZE2);

			wcscpy(temp, p1);
			ZeroMemory(cb2_guid, BUFSIZE2);

			wcscpy(cb2_guid, temp);

			bRet = TRUE;
		}
		else
		{
			//fprintf(guidf, "Could not create new GUID!\n");
			//fflush(guidf);

			bRet = FALSE;
			goto guidclose;
		}

		////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

		result = RegSetValueEx(GUIDKey, L"UniqueMachineID", 0, REG_SZ, (PBYTE)cb2_guid, (wcslen(cb2_guid) + 1) * sizeof WCHAR);

		if (result == ERROR_SUCCESS)
		{
			//fprintf(guidf, "Wrote GUID value to reg key\n");
			//fflush(guidf);

			RegFlushKey(GUIDKey);

			bRet = TRUE;
			goto guidclose;
		}
		else
		{
			//fprintf(guidf, "Could not write GUID value to reg key!\n");
			//fflush(guidf);

			bRet = FALSE;
			goto guidclose;
		}

		return bRet;
	}

	///////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

	result = RegQueryValueExW(GUIDKey, L"UniqueMachineID", NULL, &type, (PBYTE)cb2_guid, &len);

	if (result == ERROR_SUCCESS)
	{
		bRet = TRUE;

		//fprintf(guidf, "Got GUID value from reg: %S\n", cb2_guid);
		//fflush(guidf);
	}
	else
	{
		//fprintf(guidf, "Could not get GUID value from key!\n");
		//fflush(guidf);

		bRet = FALSE;
	}


guidclose:

	RegCloseKey(GUIDKey);

	//if (guidf) fclose(guidf);

	return bRet;
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

// Create Registry equivalents of all necessary password and list access/manipulation functions

//BOOL CheckPasswordFile(void);       --> BOOL regIsPasswordSet(void);
//void CreatePasswordFile(LPSTR);     --> void regSetPassword(LPSTR);
//BOOL CheckPassword(LPSTR);          --> BOOL regCheckPassword(LPSTR);
//BOOL DisablePassword(LPSTR);        --> BOOL regUnsetPassword(LPSTR);
//BOOL ResetPassword(LPSTR, LPSTR);   --> BOOL regResetPassword(LPSTR, LPSTR);


PWCHAR AppPathCat(PWCHAR path)
{
	wcscpy(AppPathBuf, AppPath);
	wcscat(AppPathBuf, path);

	return AppPathBuf;
}

PWCHAR AppPathCat2(PWCHAR path)
{
	wcscpy(AppPathBuf, L"C:\\ProgramData\\WebCamSentinel\\");
	wcscat(AppPathBuf, path);

	return AppPathBuf;
}

BOOL regGetAppPath(PWCHAR AppPath)
{
	//Set path to this!
	//wcscpy(AppPath, L"C:\\ProgramData\\WebCamSentinel");
	//return TRUE;

	BOOL bRet = FALSE;

	DWORD len = BUFSIZE2;
	DWORD type = REG_SZ;
	//BYTE  regpass[1024];

	LONG result = RegOpenKeyEx(HKEY_LOCAL_MACHINE, AppKeyPath, 0, KEY_READ, &AppKey);

	if( result == ERROR_SUCCESS )
	{
		bRet = TRUE;
		fprintf(debugFile6, "Successfully opened AppKey\n");
	}
	else
	{
		bRet = FALSE;
		fprintf(debugFile6, "Could not open AppKey!\n");

		return bRet;
	}


	result = RegQueryValueEx(AppKey, AppPathValueName, NULL, &type, (PBYTE) AppPath, &len);

	if( result == ERROR_SUCCESS )
	{
		bRet = TRUE;
		fprintf(debugFile6, "Successfully got AppPath from registry\n");
		//fwprintf(debugFile3, AppPath);
	}
	else
	{
		bRet = FALSE;
		fprintf(debugFile6, "Error getting AppPath from registry!\n");
	}

	fflush(debugFile6);
	
	return bRet;
}

/*
//Also have two global values to hold the lists and password values?
BOOL regCheckCreateAppKey()
{
	BOOL bRet = TRUE;

	DWORD Disposition;

	LONG result = RegCreateKeyEx( HKEY_LOCAL_MACHINE, AppKeyPath, 0, NULL, REG_OPTION_NON_VOLATILE, KEY_ALL_ACCESS, NULL, &AppKey, &Disposition );
	 
	if( result == ERROR_SUCCESS )
	{
		if (Disposition == REG_CREATED_NEW_KEY)
		{
			fprintf(debugFile6, "Successfully created new reg key!\n");

			//Create values under the key - Use RegSetValueEx (if value name does not exist it gets created)
			LONG result1 = RegSetValueEx(AppKey, AppPathValueName,     0, REG_SZ, (BYTE*) AppPath, (wcslen(AppPath) + 1) * sizeof(WCHAR));
			//LONG result1 = ERROR_SUCCESS;
			LONG result2 = RegSetValueEx(AppKey, PasswordValueName,    0, REG_BINARY, (BYTE*) "", 1);
			LONG result3 = RegSetValueEx(AppKey, ListsStringValueName, 0, REG_SZ, (BYTE*) L"--WL --BL", (wcslen(L"--WL --BL") + 1) * sizeof(WCHAR));
		
			//if any of the results is not ERROR_SUCCESS return false
			if ( result1 != ERROR_SUCCESS || result2 != ERROR_SUCCESS || result3 != ERROR_SUCCESS )
			{
				fprintf(debugFile6, "Error storing values to the newly created key!\n");
				bRet = FALSE;
			}
			else
			{
				fprintf(debugFile6, "Succefully stored values to the newly created key!\n");
			}
		}
		else //Disposition is REG_OPENED_EXISTING_KEY
		{
			fprintf(debugFile6, "Successfully opened existing reg key!\n");
			//Check that values exist as well - use RegQueryValueEx and if ERROR_FILE_NOT_FOUND is returned use RegSetValueEx as above

			//LONG result1 = RegQueryValueEx(AppKey, AppPathValueName, NULL, NULL, NULL, NULL);
			LONG result1 = ERROR_SUCCESS;
			LONG result2 = RegQueryValueEx(AppKey, PasswordValueName, NULL, NULL, NULL, NULL);
			LONG result3 = RegQueryValueEx(AppKey, ListsStringValueName, NULL, NULL, NULL, NULL);

			//if ( result1 != ERROR_SUCCESS ) 
				//result1 = RegSetValueEx(AppKey, AppPathValueName, 0, REG_SZ, (BYTE*) AppPath, (wcslen(AppPath) + 1) * sizeof(WCHAR));

			if ( result2 != ERROR_SUCCESS )
				result2 = RegSetValueEx(AppKey, PasswordValueName, 0, REG_BINARY, (BYTE*) "", 1);

			if ( result3 != ERROR_SUCCESS )
				result3 = RegSetValueEx(AppKey, ListsStringValueName, 0, REG_SZ, (BYTE*) L"--WL --BL", (wcslen(L"--WL --BL") + 1) * sizeof(WCHAR));

			//if any of the results is not ERROR_SUCCESS return false
			if ( result1 != ERROR_SUCCESS || result2 != ERROR_SUCCESS || result3 != ERROR_SUCCESS )
			{
				fprintf(debugFile6, "Key exists but could not create one or more of its values!\n");
				bRet = FALSE;
			}
			else
			{
				fprintf(debugFile6, "Created key values for exiting key!\n");
			}
		}
	}
	else
	{
		fprintf(debugFile6, "Could not open or create the reg key!\n");
		bRet = FALSE;
	}

	fflush(debugFile6);

	return bRet;
}


BYTE  RegPass[1024];

BOOL regIsPasswordSet()
{
	DWORD len;
	DWORD type;
	//BYTE  pass[1024];

	BOOL bRet = FALSE;

	LONG result = RegQueryValueEx(AppKey, PasswordValueName, NULL, &type, RegPass, &len);

	if( result == ERROR_SUCCESS )
	{
		fprintf(debugFile6, "Successfully queried reg value\n");

		if (len > 1)
		{
			bRet = TRUE;
			fprintf(debugFile6, "Password was found to be set!\n");
		}
		else
		{
			bRet = FALSE;
			fprintf(debugFile6, "Password was found to NOT be set!\n");
		}
	}
	else
	{
		bRet = FALSE;
		fprintf(debugFile6, "regIsPasswordSet: Error reading password value from registry!\n");
	}

	fflush(debugFile6);
	
	return bRet;
}


void regSetPassword(LPSTR pass)
{
	HashString(pass);
				
	LONG result = RegSetValueEx(AppKey, PasswordValueName, 0, REG_BINARY, (BYTE*) hashValueBuffer, hashLenBuffer);

	free(hashValueBuffer);

	if( result == ERROR_SUCCESS )
	{
		fprintf(debugFile6, "Successfully set password!\n");
	}
	else
	{
		fprintf(debugFile6, "Could not set password!\n");
	}

	fflush(debugFile6);
}


BOOL regCheckPassword(LPSTR pass)
{
	BOOL bRet = FALSE;

	DWORD len;
	DWORD type;
	LONG  result;

	//BYTE  regpass[1024];
	//LONG result = RegQueryValueEx(AppKey, PasswordValueName, NULL, &type, regpass, &len);

	//if( result == ERROR_SUCCESS )
	//{
		//fprintf(debugFile6, "Successfully queried reg value\n");

		HashString(pass);

		if ( memcmp(RegPass, hashValueBuffer, hashLenBuffer) == 0 )
		{
			bRet = TRUE;
			fprintf(debugFile6, "Password is correct!\n");
		}
		else
		{
			bRet = FALSE;
			fprintf(debugFile6, "Password NOT correct!\n");
		}

		free(hashValueBuffer);
    
	//}
	//else
	//{
	//	bRet = FALSE;
	//	fprintf(debugFile6, "regCheckPassword: Error reading password value from registry!\n");
	//	ShowLastError(TEXT("regCheckPassword"));
	//}

	fflush(debugFile6);
	
	return bRet;
}


BOOL regUnsetPassword(LPSTR pass)
{
	BOOL bRet = FALSE;

	LONG result = RegSetValueEx(AppKey, PasswordValueName, 0, REG_BINARY, (BYTE*) "", 1);

	if( result == ERROR_SUCCESS )
	{
		fprintf(debugFile6, "Successfully un-set password!\n");
		bRet = TRUE;
	}
	else
	{
		fprintf(debugFile6, "Could not un-set password!\n");
	}

	fflush(debugFile6);

	return bRet;
}


BOOL regResetPassword(LPSTR oldpass, LPSTR newpass)
{
	BOOL bRet = FALSE;

	DWORD len;
	DWORD type;
	BYTE  regpass[1024];

	LONG result = RegQueryValueEx(AppKey, PasswordValueName, NULL, &type, regpass, &len);

	if( result == ERROR_SUCCESS )
	{
		fprintf(debugFile6, "Successfully queried reg value for old password\n");

		HashString(oldpass);

		if ( memcmp(regpass, hashValueBuffer, hashLenBuffer) == 0 ) //password is correct
		{
			fprintf(debugFile6, "Supplied old password was correct!\n");

			free(hashValueBuffer);

			HashString(newpass);

			result = RegSetValueEx(AppKey, PasswordValueName, 0, REG_BINARY, (BYTE*) hashValueBuffer, hashLenBuffer);

			if( result == ERROR_SUCCESS )
			{
				fprintf(debugFile6, "Password was successfully reset!\n");
				bRet = TRUE;
			}
			else
			{
				fprintf(debugFile6, "Could not write new password to registry!\n");
				bRet = FALSE;
			}
		}
		else
		{
			fprintf(debugFile6, "Supplied old password was wrong!\n");
			bRet = FALSE;
		}

		free(hashValueBuffer);
	}
	else
	{
		fprintf(debugFile6, "Could not query reg value for aold password!\n");
	}

	fflush(debugFile6);

	return bRet;
}
*/
////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

//http://camblocker.co/ws/user.php?command=login&email=ilian_bonev@abv.bg&password=parola123
BOOL userLogin()
{
	BOOL bRet = FALSE;

	WCHAR path[8192];
	ZeroMemory(path, 8192 * sizeof WCHAR);

	wcscpy(path, L"/ws/user.php?command=login&email=");
	wcscat(path, user_email);
	wcscat(path, L"&password=");
	wcscat(path, user_pass);

	fprintf(debugFile6, "Will try to login user using this URL: http://camblocker.co%S\n", path);
	fflush(debugFile6);

	getHTTPText(L"camblocker.co", path);

	fprintf(debugFile6, "JSON returned from login call is: %s\n", JSONResponse);
	fflush(debugFile6);

	//"result":"SUCCESS"
	if (strstr(JSONResponse, "\"result\":\"SUCCESS\""))
	{
		fprintf(debugFile6, "SUCCESS result found in JSON\n");
		fflush(debugFile6);

		bRet = TRUE;

		///////////////////////////////////////////////////////////////////////////////////////////
		//char* pos1 = strstr(JSONResponse, "\"user_id\":\"") + strlen("\"user_id\":\"");

		char* pos1 = strstr(JSONResponse, "\"user_id\":");
		
		if (!pos1) return FALSE;

		pos1 += strlen("\"user_id\":");

		char* pos2 = strchr(pos1, '\,');

		if (!pos2) return FALSE;
		
		*pos2 = '\0';

		fprintf(debugFile6, "pos1 is: %s\n", pos1);
		fflush(debugFile6);

		ZeroMemory(user_id, BUFSIZE3 * sizeof WCHAR);
		swprintf(user_id, BUFSIZE3, L"%hs", pos1);

		*pos2 = '\,';

		fprintf(debugFile6, "user_id gotten from JSON is: %S\n", user_id);
		fflush(debugFile6);
		//////////////////////////////////////////////////////////////////////////////////////////
		char* pos3 = strstr(JSONResponse, "\"token\":\"");

		if (!pos3) return FALSE;

		pos3 += strlen("\"token\":\"");

		//pos3 = strstr(pos3, "\"token\":\"");

		//if (!pos3) return FALSE;

		//pos3 += strlen("\"token\":\"");

		char* pos4 = strchr(pos3, '\"');

		if (!pos4) return FALSE;

		*pos4 = '\0';

		fprintf(debugFile6, "pos3 is: %s\n", pos3);
		fflush(debugFile6);

		ZeroMemory(user_token, BUFSIZE3 * sizeof WCHAR);
		swprintf(user_token, BUFSIZE3, L"%hs", pos3);

		*pos4 = '\"';

		fprintf(debugFile6, "user_token gotten from JSON is: %S\n", user_token);
		fflush(debugFile6);
	}
	else
		bRet = FALSE;

	return bRet;
}

BOOL userLogin2()
{
	BOOL bRet = FALSE;

	WCHAR path[8192];
	ZeroMemory(path, 8192 * sizeof WCHAR);

	WCHAR USERNAMEW[128];
	WCHAR PASSWORDW[128];
	ZeroMemory(USERNAMEW, 128 * sizeof WCHAR);
	ZeroMemory(PASSWORDW, 128 * sizeof WCHAR);

	mbstowcs(USERNAMEW, USERNAME, 127);
	mbstowcs(PASSWORDW, PASSWORD, 127);


	wcscpy(path, L"/ws/user.php?command=login&email=");

	//wcscat(path, user_email);
	wcscat(path, USERNAMEW);

	wcscat(path, L"&password=");

	//wcscat(path, user_pass);
	wcscat(path, PASSWORDW);


	fprintf(debugFile6, "Will try to login user using this URL: http://camblocker.co%S\n", path);
	fflush(debugFile6);

	getHTTPText(L"camblocker.co", path);

	fprintf(debugFile6, "JSON returned from login call is: %s\n", JSONResponse);
	fflush(debugFile6);

	//"result":"SUCCESS"
	if (strstr(JSONResponse, "\"result\":\"SUCCESS\""))
	{
		fprintf(debugFile6, "SUCCESS result found in JSON\n");
		fflush(debugFile6);

		bRet = TRUE;

		///////////////////////////////////////////////////////////////////////////////////////////
		//char* pos1 = strstr(JSONResponse, "\"user_id\":\"") + strlen("\"user_id\":\"");

		char* pos1 = strstr(JSONResponse, "\"user_id\":");

		if (!pos1) return FALSE;

		pos1 += strlen("\"user_id\":");

		char* pos2 = strchr(pos1, '\,');

		if (!pos2) return FALSE;

		*pos2 = '\0';

		fprintf(debugFile6, "pos1 is: %s\n", pos1);
		fflush(debugFile6);

		ZeroMemory(user_id, BUFSIZE3 * sizeof WCHAR);
		swprintf(user_id, BUFSIZE3, L"%hs", pos1);

		*pos2 = '\,';

		fprintf(debugFile6, "user_id gotten from JSON is: %S\n", user_id);
		fflush(debugFile6);
		//////////////////////////////////////////////////////////////////////////////////////////
		char* pos3 = strstr(JSONResponse, "\"token\":\"");

		if (!pos3) return FALSE;

		pos3 += strlen("\"token\":\"");

		//pos3 = strstr(pos3, "\"token\":\"");

		//if (!pos3) return FALSE;

		//pos3 += strlen("\"token\":\"");

		char* pos4 = strchr(pos3, '\"');

		if (!pos4) return FALSE;

		*pos4 = '\0';

		fprintf(debugFile6, "pos3 is: %s\n", pos3);
		fflush(debugFile6);

		ZeroMemory(user_token, BUFSIZE3 * sizeof WCHAR);
		swprintf(user_token, BUFSIZE3, L"%hs", pos3);

		*pos4 = '\"';

		fprintf(debugFile6, "user_token gotten from JSON is: %S\n", user_token);
		fflush(debugFile6);
	}
	else
		bRet = FALSE;

	return bRet;
}

BOOL login()
{
	BOOL bRet = FALSE;


	//First read user and pass from registry
	DWORD len = BUFSIZE2;
	DWORD type = REG_SZ;

	//Try to open main app reg key
	LONG result = RegOpenKeyExW(HKEY_LOCAL_MACHINE, AppKeyPath, 0, KEY_READ, &AppKey);

	if (result == ERROR_SUCCESS)
	{
		fprintf(debugFile6, "Opened main app reg key\n");
		fflush(debugFile6);
	}
	else
	{
		fprintf(debugFile6, "Could not open main app reg key\n");
		fflush(debugFile6);
		
		//bRet = FALSE;
		//goto loginclose;

		return FALSE;
	}


	//Try to read user_email value from key
	result = RegQueryValueExW(AppKey, L"USER_EMAIL", NULL, &type, (PBYTE)user_email, &len);

	if (result == ERROR_SUCCESS)
	{
		fprintf(debugFile6, "Got user_email value from reg: %S\n", user_email);
		fflush(debugFile6);
	}
	else
	{
		fprintf(debugFile6, "Could not read user_email value from key!\n");
		fflush(debugFile6);

		bRet = FALSE;
		goto loginclose;
	}


	//Try to read user_pass value from key
	len = BUFSIZE2;
	result = RegQueryValueExW(AppKey, L"USER_PASS", NULL, &type, (PBYTE)user_pass, &len);

	if (result == ERROR_SUCCESS)
	{
		fprintf(debugFile6, "Got user_pass value from reg: %S\n", user_pass);
		fflush(debugFile6);
	}
	else
	{
		fprintf(debugFile6, "Could not read user_pass value from key!\n");
		fflush(debugFile6);

		bRet = FALSE;
		goto loginclose;
	}

dologin:

	//Then perform login
	//userLogin(); //sets user_id

	//If success set login flag and return true
	//if (user_id > 0)
	if (userLogin())
	{
		IS_LOGGED_IN = TRUE;
		bRet = TRUE;
	}
	else
	{
		//If not success set login flag to false and return false.
		//GUI will eventually check login flag and pop login dialog 
		//if false and call login() again after new user details have
		//been entered (new user details should be saved in registry
		//after successful login)
		IS_LOGGED_IN = FALSE;
		bRet = FALSE;
	}

loginclose:

	RegCloseKey(AppKey);

	return bRet;
}


/*
BOOL login()
{
	//FILE* guidf = fopen("C:\\GUID.txt", "w");

	BOOL bRet = FALSE;

	DWORD len = BUFSIZE2;

	//DWORD len = 36 * sizeof WCHAR;
	DWORD type = REG_SZ;

	ZeroMemory(LOGINKeyPath, BUFSIZE2);
	//ZeroMemory(cb2_guid, BUFSIZE2);

	wcscpy(GUIDKeyPath, L"SOFTWARE\\CAMBLOCKER2");

	LONG result = RegOpenKeyExW(HKEY_LOCAL_MACHINE, LOGINKeyPath, 0, KEY_READ, &LOGINKey);

	if (result == ERROR_SUCCESS)
	{
		//fprintf(guidf, "Opened GUID reg key\n");
		//fflush(guidf);

		bRet = TRUE;
	}
	else
	{
		//fprintf(guidf, "Could not open GUID reg key!\n");
		//fflush(guidf);

		result = RegCreateKeyEx(HKEY_LOCAL_MACHINE, LOGINKeyPath, 0, NULL, REG_OPTION_NON_VOLATILE, KEY_WRITE, NULL, &LOGINKey, NULL);

		if (result == ERROR_SUCCESS)
		{
			//fprintf(guidf, "Created new GUID reg key\n");
			//fflush(guidf);

			bRet = TRUE;
		}
		else
		{
			//fprintf(guidf, "Could not create new GUID reg key!\n");
			//fflush(guidf);

			bRet = FALSE;
			goto dologin;
		}

		//Pop up user registration dialog here 
		//RegisterUser();

		result = RegSetValueEx(LOGINKey, L"user_email", 0, REG_SZ, (PBYTE)L"alexfotios@gmail.com", (wcslen(L"alexfotios@gmail.com") + 1) * sizeof WCHAR);

		if (result == ERROR_SUCCESS)
		{
			//fprintf(guidf, "Wrote GUID value to reg key\n");
			//fflush(guidf);

			RegFlushKey(LOGINKey);

			bRet = TRUE;
			goto dologin;
		}
		else
		{
			//fprintf(guidf, "Could not write value to reg key!\n");
			//fflush(guidf);

			bRet = FALSE;
		}

		result = RegSetValueEx(LOGINKey, L"user_pass", 0, REG_SZ, (PBYTE)L"test12", (wcslen(L"test12") + 1) * sizeof WCHAR);

		if (result == ERROR_SUCCESS)
		{
			//fprintf(guidf, "Wrote GUID value to reg key\n");
			//fflush(guidf);

			RegFlushKey(LOGINKey);

			bRet = TRUE;
			goto dologin;
		}
		else
		{
			//fprintf(guidf, "Could not write value to reg key!\n");
			//fflush(guidf);

			bRet = FALSE;
		}

		//return bRet;
	}

	///////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

	result = RegQueryValueExW(LOGINKey, L"user_email", NULL, &type, (PBYTE)user_email, &len);

	if (result == ERROR_SUCCESS)
	{
		bRet = TRUE;

		//fprintf(guidf, "Got GUID value from reg: %S\n", cb2_guid);
		//fflush(guidf);
	}
	else
	{
		//fprintf(guidf, "Could not get GUID value from key!\n");
		//fflush(guidf);

		bRet = FALSE;
	}


	result = RegQueryValueExW(LOGINKey, L"user_pass", NULL, &type, (PBYTE)user_pass, &len);

	if (result == ERROR_SUCCESS)
	{
		bRet = TRUE;

		//fprintf(guidf, "Got GUID value from reg: %S\n", cb2_guid);
		//fflush(guidf);
	}
	else
	{
		//fprintf(guidf, "Could not get GUID value from key!\n");
		//fflush(guidf);

		bRet = FALSE;
	}

dologin:

	userLogin(); //sets user_id

	if (user_id > 0)
		bRet = TRUE;
	else
		bRet = FALSE;

loginclose:

	RegCloseKey(LOGINKey);

	//if (guidf) fclose(guidf);

	return bRet;
}
*/


//http://camblocker.co/ws/device.php?command=registerDevice&user_id=2&device_id=E7F7BCAD-075F-4798-8467-57B3480044AD&token=290e3bb6-6845-4afd-b632-39e3aa6e48bd&device_title=laptop
BOOL RegisterDevice(PWCHAR device_guid)
{
	BOOL bRet = FALSE;

	WCHAR path[8192];
	ZeroMemory(path, 8192 * sizeof WCHAR);

	wcscpy(path, L"/ws/device.php?command=registerDevice&user_id=");
	wcscat(path, user_id);
	wcscat(path, L"&token=");
	wcscat(path, user_token);
	wcscat(path, L"&device_id=");
	wcscat(path, cb2_guid);
	wcscat(path, L"&device_title=");
	wcscat(path, computer_name);

	fprintf(debugFile6, "Will try to register device using this URL: http://camblocker.co%S\n", path);
	fflush(debugFile6);

	getHTTPText(L"camblocker.co", path);

	if (strstr(JSONResponse, "\"result\":\"SUCCESS\"")) //successfully registered or already registered
	{
		bRet = TRUE;
	}
	else
	{
		bRet = FALSE;
	}

	return bRet;
}


//http://camblocker.co/ws/app.php?command=getAllApps&user_id=2&token=fed4d375-79f9-4c62-bce2-8f1927e9564f&device_id=E7F7BCAD-075F-4798-8467-57B3480044AD&list_type=2
BOOL BuildList()
{
	BOOL bRet = FALSE;

	WCHAR WL[32768]; ZeroMemory(WL, 32768 * sizeof WCHAR);
	WCHAR BL[32768]; ZeroMemory(BL, 32768 * sizeof WCHAR);

	WCHAR path1[8192];
	ZeroMemory(path1, 8192 * sizeof WCHAR);

	wcscpy(path1, L"/ws/app.php?command=getAllApps&user_id=");
	wcscat(path1, user_id);
	wcscat(path1, L"&token=");
	wcscat(path1, user_token);
	wcscat(path1, L"&device_id=");
	wcscat(path1, cb2_guid);
	wcscat(path1, L"&list_type=");
	wcscat(path1, L"2"); //Whitelist


	WCHAR path2[8192];
	ZeroMemory(path2, 8192 * sizeof WCHAR);

	wcscpy(path2, L"/ws/app.php?command=getAllApps&user_id=");
	wcscat(path2, user_id);
	wcscat(path2, L"&token=");
	wcscat(path2, user_token);
	wcscat(path2, L"&device_id=");
	wcscat(path2, cb2_guid);
	wcscat(path2, L"&list_type=");
	wcscat(path2, L"3"); //Blacklist

	/////////////////////////////////////////////////////////////////////////////////
	// Get WhiteList
	fprintf(debugFile6, "Will try to get white list using this URL: http://camblocker.co%S\n", path1);
	fflush(debugFile6);

	getHTTPText(L"camblocker.co", path1);

	fprintf(debugFile6, "JSON returned from white list call is: %s\n", JSONResponse);
	fflush(debugFile6);

	if (strstr(JSONResponse, "\"result\":\"SUCCESS\""))
	{
		fprintf(debugFile6, "White list call returned SUCCESS!\n");
		fflush(debugFile6);

		if (!strstr(JSONResponse, "\"count\":0"))
		{
			fprintf(debugFile6, "count > 0 in white list!\n");
			fflush(debugFile6);

			char* pos1 = JSONResponse;
			char* pos2 = NULL;
			WCHAR temp[1024];

			while (pos1 = strstr(pos1, "\"app_path\":\""))
			{
				fprintf(debugFile6, "Found pos1 in white list json\n");
				fflush(debugFile6);

				ZeroMemory(temp, 1024 * sizeof WCHAR);
				pos1 += strlen("\"app_path\":\"");
				pos2 = strchr(pos1, '\"');
				*pos2 = '\0';
				swprintf(temp, L"%S", pos1);
				*pos2 = '\"';
				wcscat(WL, temp);
				wcscat(WL, L",");

				fprintf(debugFile6, "End of pos1 processing in white list json\n");
				fflush(debugFile6);
			}
		}
		else
		{
			fprintf(debugFile6, "count == 0 in white list!\n");
			fflush(debugFile6);
		}
	}
	else
	{
		fprintf(debugFile6, "White list call not successful!\n");
		fflush(debugFile6);

		goto getListFromRegistry;
	}
	/////////////////////////////////////////////////////////////////////////////////
	//Get BlackList
	fprintf(debugFile6, "Will try to get black list using this URL: http://camblocker.co%S\n", path2);
	fflush(debugFile6);

	getHTTPText(L"camblocker.co", path2);

	fprintf(debugFile6, "JSON returned from black list call is: %s\n", JSONResponse);
	fflush(debugFile6);

	if (strstr(JSONResponse, "\"result\":\"SUCCESS\""))
	{
		fprintf(debugFile6, "Black list call returned SUCCESS!\n");
		fflush(debugFile6);

		if (!strstr(JSONResponse, "\"count\":0"))
		{
			fprintf(debugFile6, "count > 0 in black list!\n");
			fflush(debugFile6);

			char* pos1 = JSONResponse;
			char* pos2 = NULL;
			WCHAR temp[1024];

			while (pos1 = strstr(pos1, "\"app_path\":\""))
			{
				fprintf(debugFile6, "Found pos1 in black list json\n");
				fflush(debugFile6);

				ZeroMemory(temp, 1024 * sizeof WCHAR);
				pos1 += strlen("\"app_path\":\"");
				pos2 = strchr(pos1, '\"');
				*pos2 = '\0';
				swprintf(temp, L"%S", pos1);
				*pos2 = '\"';
				wcscat(BL, temp);
				wcscat(BL, L",");

				fprintf(debugFile6, "Found pos1 in black list json\n");
				fflush(debugFile6);
			}
		}
		else
		{
			fprintf(debugFile6, "count == 0 in black list!\n");
			fflush(debugFile6);
		}
	}
	else
	{
		fprintf(debugFile6, "Black list call not successful!\n");
		fflush(debugFile6);

		goto getListFromRegistry;
	}

	/////////////////////////////////////////////////////////////////////////////////

	ZeroMemory(ListsString, LISTS_SIZE * sizeof WCHAR);
	wcscpy(ListsString, L"--WL ");
	wcscat(ListsString, WL);
	wcscat(ListsString, L" ");
	wcscat(ListsString, L"--BL ");
	wcscat(ListsString, BL);

	fprintf(debugFile6, "At end of BuildList() ListsString is: %S\n", ListsString);
	fflush(debugFile6);

	saveListToRegistry();

	bRet = TRUE;
	goto finishBuildList;

	/////////////////////////////////////////////////////////////////////////////////

getListFromRegistry:

	if (getListFromRegistry())
		bRet = TRUE;
	else
		bRet = FALSE;

	/////////////////////////////////////////////////////////////////////////////////

finishBuildList:

	return bRet;
}

void addWLPath()
{

}

void removeWLPath()
{

}


void addBLPath()
{

}

void removeBLPath()
{

}


BOOL getListFromRegistry()
{
	BOOL bRet = FALSE;

	DWORD len = LISTS_SIZE * sizeof WCHAR;
	DWORD type = REG_SZ;

	LONG result = RegOpenKeyEx(HKEY_LOCAL_MACHINE, AppKeyPath, 0, KEY_READ, &AppKey);

	if (result == ERROR_SUCCESS)
	{
		bRet = TRUE;
		fprintf(debugFile6, "Successfully opened AppKey\n");
	}
	else
	{
		bRet = FALSE;
		fprintf(debugFile6, "Could not open AppKey!\n");
		fflush(debugFile6);
		return bRet;
	}


	result = RegQueryValueEx(AppKey, L"LISTS_STRING", NULL, &type, (PBYTE)ListsString, &len);

	if (result == ERROR_SUCCESS)
	{
		bRet = TRUE;
		fprintf(debugFile6, "Successfully got AppPath from registry\n");
		//fwprintf(debugFile3, AppPath);
	}
	else
	{
		bRet = FALSE;
		fprintf(debugFile6, "Error getting AppPath from registry!\n");
	}

	fflush(debugFile6);

	return bRet;
}

BOOL saveListToRegistry()
{
	fprintf(debugFile6, "ListsString to be saved to registry is: %S\n", ListsString);
	fflush(debugFile6);

	BOOL bRet = FALSE;

	DWORD len = LISTS_SIZE * sizeof WCHAR;
	DWORD type = REG_SZ;

	LONG result = RegCreateKeyEx(HKEY_LOCAL_MACHINE, AppKeyPath, 0, NULL, REG_OPTION_NON_VOLATILE, KEY_WRITE, NULL, &AppKey, NULL);

	if (result == ERROR_SUCCESS)
	{
		bRet = TRUE;
		fprintf(debugFile6, "Successfully opened AppKey for writing ListsString\n");
		fflush(debugFile6);
	}
	else
	{
		bRet = FALSE;
		fprintf(debugFile6, "Could not open AppKey for writing ListsString!\n");
		fflush(debugFile6);
		return bRet;
	}

	result = RegSetValueEx(AppKey, L"LISTS_STRING", 0, REG_SZ, (PBYTE)ListsString, len);

	if (result == ERROR_SUCCESS)
	{
		RegFlushKey(AppKey);
		bRet = TRUE;
		fprintf(debugFile6, "Successfully wrote ListsString to AppKey\n");
		fflush(debugFile6);
	}
	else
	{
		bRet = FALSE;
		fprintf(debugFile6, "Could not write ListsString to AppKey\n");
		fflush(debugFile6);
	}

	fflush(debugFile6);

	return bRet;
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

BOOL FindKillProcess(WCHAR* SoughtProcessName)
{
	BOOL bRet = FALSE;

	// Get the list of process identifiers.
	DWORD aProcesses[1024], cbNeeded, cProcesses;
	unsigned int i;

	WCHAR processName[1024];
	UINT processNameSize = sizeof(processName);


	if (!EnumProcesses(aProcesses, sizeof(aProcesses), &cbNeeded))
	{
		fwprintf(debugFile3, L"FindKillProcess: Error: Could not enumerate processes!\n");
		return FALSE;
	}


	// Calculate how many process identifiers were returned.
	cProcesses = cbNeeded / sizeof(DWORD);

	// Go through the name and process identifier for each process.
	for (i = 0; i < cProcesses; i++)
	{
		if (aProcesses[i] != 0)
		{
			if (getProcessName(aProcesses[i], processName, processNameSize))
			{
				//if (wcsstr(processName, L"WCSDialog.exe"))
				if (wcsstr(processName, SoughtProcessName))
				{
					fwprintf(debugFile3, L"FindKillProcess: Found our process - Will try to kill it!\n");

					// Get a handle to the process.
					HANDLE hProcess = OpenProcess(PROCESS_ALL_ACCESS | PROCESS_TERMINATE, FALSE, aProcesses[i]);
					
					TerminateProcess(hProcess, 99);
					
					CloseHandle(hProcess);

					return TRUE;
				}
			}
		}
	}

	return FALSE;
}

///////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

BOOL checkFileExists(PWCHAR filePath)
{
	HANDLE hFile = CreateFileW(filePath, GENERIC_READ, 0, NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);

	BOOL rtn = FALSE;

	if (hFile != INVALID_HANDLE_VALUE)
	{
		rtn = TRUE;
	}
	else
		rtn = FALSE;

	CloseHandle(hFile);

	return rtn;
}

BOOL checkFileExists2(PWCHAR filePath)
{
	FILE* f = _wfopen(filePath, L"r");

	if (f)
	{
		fclose(f);
		return TRUE;
	}
	else
		return FALSE;
}

