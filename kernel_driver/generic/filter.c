/*++

Copyright (c) Alex Fotios.  All rights reserved.

    THIS CODE AND INFORMATION IS PROVIDED "AS IS" WITHOUT WARRANTY OF ANY
    KIND, EITHER EXPRESSED OR IMPLIED, INCLUDING BUT NOT LIMITED TO THE
    IMPLIED WARRANTIES OF MERCHANTABILITY AND/OR FITNESS FOR A PARTICULAR
    PURPOSE.

Module Name:

    filter.c

Abstract:

    This module is based on the generic filter driver sample in the latest WDK (2012-2013). 
	The driver processes requests (IRPs) and pends some into queues as part of an implementation
	of the inverted call model of communication with user mode. To forward with a completion routine
    set the define FORWARD_REQUEST_WITH_COMPLETION to 1. 

Environment:

    Kernel mode

--*/

#include "filter.h"

//////////////////////////////////////////////////////////////////////////////////////////////////////

#define IOCTL_WLFILTER_BUFFERED_IO_SEND_LISTS             CTL_CODE(FILE_DEVICE_UNKNOWN, 0x0950,    METHOD_BUFFERED, FILE_READ_DATA | FILE_WRITE_DATA)
#define IOCTL_WLFILTER_BUFFERED_IO_TOKEN                  CTL_CODE(FILE_DEVICE_UNKNOWN, 0x0951,    METHOD_BUFFERED, FILE_READ_DATA | FILE_WRITE_DATA)
//pass user response with new token
#define IOCTL_WLFILTER_BUFFERED_IO_CANCEL_ALL             CTL_CODE(FILE_DEVICE_UNKNOWN, 0x0952,    METHOD_BUFFERED, FILE_READ_DATA | FILE_WRITE_DATA)
#define IOCTL_WLFILTER_BUFFERED_IO_ALLOW_ALL              CTL_CODE(FILE_DEVICE_UNKNOWN, 0x0953,    METHOD_BUFFERED, FILE_READ_DATA | FILE_WRITE_DATA)
#define IOCTL_WLFILTER_BUFFERED_IO_SET_QUARANTINE_MODE    CTL_CODE(FILE_DEVICE_UNKNOWN, 0x0954,    METHOD_BUFFERED, FILE_READ_DATA | FILE_WRITE_DATA)

//////////////////////////////////////////////////////////////////////////////////////////////////////

static WDFQUEUE TokenRequestQueue;
static WDFQUEUE AccessRequestQueue;

static UINT AwaitingUserResponse = 0;

//////////////////////////////////////////////////////////////////////////////////////////////////////

#ifdef ALLOC_PRAGMA
#pragma alloc_text (INIT, DriverEntry)
#pragma alloc_text (PAGE, FilterEvtDeviceAdd)
#endif

// Declarations for process name getting
typedef PCHAR (*GET_PROCESS_IMAGE_NAME) (PEPROCESS Process);
GET_PROCESS_IMAGE_NAME gGetProcessImageFileName;

static int Cancel_All = 0;
static int Allow_All  = 0;

// {629ED16E-E936-4460-A2B3-A88C4309F895}
//static const GUID WLFILTER_INTERFACE_GUID = { 0x629ed16e, 0xe936, 0x4460, { 0xa2, 0xb3, 0xa8, 0x8c, 0x43, 0x9, 0xf8, 0x95 } };

//#define DOS_DEVICE_NAME  L"\\DosDevices\\wlfilter3"
#define DOS_DEVICE_NAME  L"\\DosDevices\\wlfilter"
DECLARE_CONST_UNICODE_STRING(dosDeviceName, DOS_DEVICE_NAME);

//WCHAR stringBuffer[1024];
//UNICODE_STRING  InterfaceName;

static WCHAR processPathW[1024];
static WCHAR LastAllowedPathW[1024];
static WCHAR LastBlockedPathW[1024];
static WCHAR VERB[32];
static WCHAR RETURNED_PATH[1024];

////////////////////////////

static ULONG LastAllowAuthTime;
static ULONG LastBlockAuthTime;

static ULONG LastAllowedRequestTime = 0L;
static ULONG LastBlockedRequestTime = 0L;

//////////////////////////////////////////////////////////////////////////////

static UINT ProcessingUserResponse = 0;
static UINT AllowedLastRequest     = 0;
static UINT Pended_Token           = 0;
static UINT Accept_Tokens          = 1;

//////////////////////////////////////////////////////////////////////////////


LARGE_INTEGER kmutex_timeout;
KMUTEX kmutex;
int kmutex_acquired = 0;


//////////////////////////////////////////////////////////////////////////////

UINT isWhiteSpace (WCHAR c)
{
	if (c == L' ' || c == L'\b' || c == L'\t' || c == L'\v')
		return 1;
	else
		return 0;
}

//////////////////////////////////////////////////////////////////////////////

static WCHAR wsTokens[99][1024];

void tokenizeWString(PWCHAR s, WCHAR c)
{
	UINT i = 0;
	UINT j = 0;
	UINT k = 0;

	KdPrint(("Will tokenize this string: \"%S\"\n", s));

	for (i = 0; i < 99; i++) wsTokens[i][0] = L'\0'; //init to blank strings

	i = 0;

	while (s[i] != L'\0')
	{
		if (s[i] != c)
			wsTokens[j][k++] = s[i];
		else
		{
			wsTokens[j++][k] = L'\0';
			k = 0;
		}

		i++;
	}

	wsTokens[j++][k] = L'\0';

	//for (UINT l = 0; l < j; l++)
		//wprintf(L"wsTokens[%d]: \"%s\"\n", l, wsTokens[l]);
}

//////////////////////////////////////////////////////////////////////////////

void trimStringW(PWCHAR* str)
{
	PWCHAR end;

	// Trim leading space
	//while(iswspace(*str)) str++;
	while(isWhiteSpace(**str))
	{
		//wprintf(L"Found leading white space\n");
		(*str)++;
	}
		
	// Trim trailing space
	end = *str + wcslen(*str) - 1;
		
	//while(end > str && iswspace(*end)) end--;
	while(end > *str && isWhiteSpace(*end))
	{
		//wprintf(L"Found trailing white space\n");
		end--;
	}

	// Write new null terminator
	*(end+1) = L'\0';
}


//////////////////////////////////////////////////////////////////////////////

//White-list Unicode
static WCHAR wlw[99][1024];

static UINT wllenw = 0;

void setUpWhiteListW(PWCHAR pWL)
{
	//wprintf(L"Will set up white list with this string: \"%s\"\n", pWL);

	UINT i = 0;

	for (i = 0; i < 99; i++) wlw[i][0] = L'\0'; //init to blank strings

	tokenizeWString(pWL, L',');

	i = 0;

	while (wsTokens[i][0] != L'\0')
	{
		wcscpy(wlw[i], wsTokens[i]);
		KdPrint(("New wlw entry is: %S\n", wlw[i]));
		//wprintf(L"New wlw entry is: \"%s\"\n", wlw[i]);
		i++;
	}

	wllenw = i;
	KdPrint(("wllenw = %d\n", wllenw));
	//wprintf(L"wllenw = %d\n", wllenw);
}

//////////////////////////////////////////////////////////////////////////////

//Black-list Unicode
static WCHAR blw[99][1024];

static UINT bllenw = 0;

void setUpBlackListW(PWCHAR pBL)
{
	UINT i = 0;

	KdPrint(("Will set up the black list with this string: \"%S\"\n", pBL));

	for (i = 0; i < 99; i++) blw[i][0] = L'\0'; //init to blank strings

	tokenizeWString(pBL, L',');

	i = 0;

	while (wsTokens[i][0] != L'\0')
	{
		wcscpy(blw[i], wsTokens[i]);
		KdPrint(("New blw entry is: %S\n", blw[i]));
		//wprintf(L"New blw entry is: \"%s\"\n", blw[i]);
		i++;
	}

	bllenw = i;
	KdPrint(("bllenw = %d\n", bllenw));
	//wprintf(L"bllenw = %d\n", bllenw);
}
///////////////////////////////////////////////////////////////////////////////

void setUpListsW(PWCHAR pL)
{
	PWCHAR pWL = wcsstr(pL, L"--WL");
	PWCHAR pBL = wcsstr(pL, L"--BL");

	if (!pWL || !pBL) return;

	*(pBL-1) = L'\0'; //or L'\0'

	pWL += 4;
	pBL += 4;

	trimStringW(&pWL);
	trimStringW(&pBL);

	setUpWhiteListW(pWL);
	setUpBlackListW(pBL);
}

//////////////////////////////////////////////////////////////////////////////

int isInWhiteListW(PWCHAR s)
{
	UINT i = 0;

	for (i = 0; i < wllenw; i++)
	{
		if ( !wcslen(wlw[i]) )
			return 0;
		else if (wcsstr(s, wlw[i]))
		{
			//wprintf(L"\"%s\" is in whitelist\n", s);
			KdPrint(("\"%S\" is in whitelist\n", s));
			return 1;
		}
	}
	
	return 0;
}

//////////////////////////////////////////////////////////////////////////////

int isInBlackListW(PWCHAR s)
{
	UINT i = 0;

	for (i = 0; i < bllenw; i++)
	{
		if ( !wcslen(blw[i]) )
			return 0;
		else if (wcsstr(s, blw[i]))
		{
			//wprintf(L"\"%s\" is in blacklist\n", s);
			KdPrint(("\"%S\" is in blacklist\n", s));
			return 1;
		}
	}
	
	return 0;
}

//////////////////////////////////////////////////////////////////////////////

int addToWhiteListW(PWCHAR FileName)
{
	if (wllenw < 99)
	{
		wcscpy(wlw[wllenw++], FileName);
		return 1;
	}
	else
		return 0;
}

//////////////////////////////////////////////////////////////////////////////

int addToBlackListW(PWCHAR FileName)
{
	if (bllenw < 99)
	{
		wcscpy(blw[bllenw++], FileName);
		return 1;
	}
	else
		return 0;
}

///////////////////////////////////////////////////////////////////////////////

void copyUniToWCHAR(PUNICODE_STRING pUS, PWCHAR pWS)
{
	USHORT len = pUS->Length;
	USHORT i = 0;

	for (; i < len; i++)
	{
		pWS[i] = (pUS->Buffer)[i];
	}

	pWS[i] = 0;
}

//////////////////////////////////////////////////////////////////////////////

void parseUserCommand(PWCHAR COMMAND)
{
	PWCHAR delimiter;
	UINT i;


	delimiter = wcschr(COMMAND, L'?');

	wcscpy(RETURNED_PATH, delimiter + 1);


	i = 0;

	while ( COMMAND[i] != L'\?' )
	{
		VERB[i] = COMMAND[i];
		i++;
	}

	VERB[i] = 0;
}

//////////////////////////////////////////////////////////////////////////////
//////////////////////////////////////////////////////////////////////////////
//////////////////////////////////////////////////////////////////////////////

typedef NTSTATUS (*QUERY_INFO_PROCESS) (
    __in HANDLE ProcessHandle,
    __in PROCESSINFOCLASS ProcessInformationClass,
    __out_bcount(ProcessInformationLength) PVOID ProcessInformation,
    __in ULONG ProcessInformationLength,
    __out_opt PULONG ReturnLength
    );

QUERY_INFO_PROCESS ZwQueryInformationProcess;


NTSTATUS GetProcessImageName(PUNICODE_STRING ProcessImageName)
{
    NTSTATUS status;
    ULONG returnedLength;
    ULONG bufferLength;
    PVOID buffer;
    PUNICODE_STRING imageName;
    
    PAGED_CODE(); // this eliminates the possibility of the IDLE Thread/Process
	
    if (NULL == ZwQueryInformationProcess)
	{
        UNICODE_STRING routineName;

        RtlInitUnicodeString(&routineName, L"ZwQueryInformationProcess");

        ZwQueryInformationProcess = (QUERY_INFO_PROCESS) MmGetSystemRoutineAddress(&routineName);

        if (NULL == ZwQueryInformationProcess)
		{
            DbgPrint("Cannot resolve ZwQueryInformationProcess\n");
        }
    }
	

    //
    // Step one - get the size we need
    //
    status = ZwQueryInformationProcess( NtCurrentProcess(), 
                                        ProcessImageFileName,
                                        NULL, // buffer
                                        0, // buffer size
                                        &returnedLength);

    if (STATUS_INFO_LENGTH_MISMATCH != status) {

        return status;

    }

    //
    // Is the passed-in buffer going to be big enough for us?  
    // This function returns a single contguous buffer model...
    //
    bufferLength = returnedLength - sizeof(UNICODE_STRING);
    
    if (ProcessImageName->MaximumLength < bufferLength) {

        ProcessImageName->Length = (USHORT) bufferLength;

        return STATUS_BUFFER_OVERFLOW;
        
    }

    //
    // If we get here, the buffer IS going to be big enough for us, so 
    // let's allocate some storage.
    //
    buffer = ExAllocatePoolWithTag(PagedPool, returnedLength, 'ipgD');

    if (NULL == buffer) {

        return STATUS_INSUFFICIENT_RESOURCES;
        
    }

    //
    // Now lets go get the data
    //
    status = ZwQueryInformationProcess( NtCurrentProcess(), 
                                        ProcessImageFileName,
                                        buffer,
                                        returnedLength,
                                        &returnedLength);

    if (NT_SUCCESS(status)) {
        //
        // Ah, we got what we needed
        //
        imageName = (PUNICODE_STRING) buffer;

        RtlCopyUnicodeString(ProcessImageName, imageName);
        
    }

    //
    // free our buffer
    //
    ExFreePool(buffer);

    //
    // And tell the caller what happened.
    //    
    return status;
    
}

/////////////////////////////////////////////////////////////////////////////

static WCHAR testString[1024];

NTSTATUS
DriverEntry(
    IN PDRIVER_OBJECT  DriverObject,
    IN PUNICODE_STRING RegistryPath
    )
/*++

Routine Description:

    Installable driver initialization entry point.
    This entry point is called directly by the I/O system.

Arguments:

    DriverObject - pointer to the driver object

    RegistryPath - pointer to a unicode string representing the path,
                   to driver-specific key in the registry.

Return Value:

    STATUS_SUCCESS if successful,
    STATUS_UNSUCCESSFUL otherwise.

--*/
{
    WDF_DRIVER_CONFIG   config;
    NTSTATUS            status;
    WDFDRIVER           hDriver;
	UINT                i;

	//////////////////////////////////////////////////////////////////////////////////////////////////////////

	UINT uiIndex = 0;
	UNICODE_STRING usDriverName, usDosDeviceName;
	PDEVICE_OBJECT DeviceObject = NULL;

	//////////////////////////////////////////////////////////////////////////////////////////////////////////

	//Init process name getting stuff
	UNICODE_STRING sPsGetProcessImageFileName = RTL_CONSTANT_STRING(L"PsGetProcessImageFileName" );
	gGetProcessImageFileName = (GET_PROCESS_IMAGE_NAME)
	MmGetSystemRoutineAddress( &sPsGetProcessImageFileName );

	//////////////////////////////////////////////////////////////////////////////////////////////////////////

	//InterfaceName.Buffer = stringBuffer;
    //InterfaceName.Length = 0x0;
	//InterfaceName.MaximumLength = sizeof(stringBuffer);

	//////////////////////////////////////////////////////////////////////////////////////////////////////////

	KdPrint(("==================================================================\n"));
    KdPrint(("WDF Upper Image Class Filter Driver\n"));
	KdPrint(("Copyright Alexander Fotios, 2013. All Rights reserved.\n"));
    KdPrint(("Built %s %s\n", __DATE__, __TIME__));
	//KdPrint(("%lu\n", IOCTL_AVIO_ALLOCATE_STREAM));
	//KdPrint(("IRP_MJ_CREATE: %lu\n", IRP_MJ_CREATE));

	__try
	{
		testString[0] = L'\0';

		LastAllowedPathW[0] = 0;
		LastBlockedPathW[0] = 0;

		LastAllowAuthTime = 0L;
		LastBlockAuthTime = 0L;

		for (i = 0; i < 99; i++) wsTokens[i][0] = L'\0'; //init initial string tokens to blank strings

		wcscpy(testString, L"--WL --BL ");

		setUpListsW(testString);

		
		kmutex_timeout.QuadPart = 10000000L;
		kmutex_timeout.QuadPart *= 4; //NumberOfSeconds
		kmutex_timeout.QuadPart = -(kmutex_timeout.QuadPart); //relative timeout (negative value)

		KeInitializeMutex(&kmutex, 0);

		KdPrint(("Initialized driver kernel mutex!\n"));
		

	    
	   
		KdPrint(("-------------------------------------------------------------------------\n"));
	}
	__except(EXCEPTION_EXECUTE_HANDLER)
	{
		status = GetExceptionCode();
		KdPrint(("Exception: %lx\n", status));
		return status;
	}

	

	//KdPrint(("wl[0] = %s\n", wl[0]));

	//////////////////////////////////////////////////////////////////////////////////////////////
	/*
    RtlInitUnicodeString(&usDriverName, L"\\Device\\wlfilter2");
    RtlInitUnicodeString(&usDosDeviceName, L"\\DosDevices\\wlfilter2");

	__try
	{
		//IoDeleteSymbolicLink(&usDosDeviceName);

		//IoDeleteDevice(DriverObject->DeviceObject);

		/////////////////////////////////////

		//status = IoCreateDevice(DriverObject, 0, &usDriverName, FILE_DEVICE_UNKNOWN, FILE_DEVICE_SECURE_OPEN, FALSE, &DeviceObject);

		//if (status == STATUS_SUCCESS)
		//{

			// The "MajorFunction" is a list of function pointers for entry points into the driver.
			// You can set them all to point to 1 function, then have a switch statement for all
			// IRP_MJ_*** functions or you can set specific function pointers for each entry
			// into the driver.
			//for(uiIndex = 0; uiIndex < IRP_MJ_MAXIMUM_FUNCTION; uiIndex++)
					//DriverObject->MajorFunction[uiIndex] = Drv_UnSupportedFunction;
    
			//DriverObject->MajorFunction[IRP_MJ_WRITE] = USE_WRITE_FUNCTION;

			//DeviceObject = DriverObject->DeviceObject;

			//DeviceObject->Flags |= IO_TYPE;
    
			// We are not required to clear this flag in the DriverEntry as the I/O Manager will
			// clear it for us, but we will anyway.  Creating a device in any other location we
			// would need to clear it.
			//DeviceObject->Flags &= (~DO_DEVICE_INITIALIZING);

			//DriverObject->DriverName = usDriverName; 
    
			//Create a Symbolic Link to the device. Example -> \Device\Example
			//IoCreateSymbolicLink(&usDosDeviceName, &usDriverName);
		//}
		//else
			//KdPrint(("IoCreateDevice failed!"));

	}
	__except(EXCEPTION_EXECUTE_HANDLER)
	{
		//Something went wrong!
		status = GetExceptionCode();
		KdPrint(("Exception: %lx\n", status));
		return status;
	}
	*/

	//////////////////////////////////////////////////////////////////////////////////////////////////////////

    //
    // Initiialize driver config to control the attributes that
    // are global to the driver. Note that framework by default
    // provides a driver unload routine. If you create any resources
    // in the DriverEntry and want to be cleaned in driver unload,
    // you can override that by manually setting the EvtDriverUnload in the
    // config structure. In general xxx_CONFIG_INIT macros are provided to
    // initialize most commonly used members.
    //

    WDF_DRIVER_CONFIG_INIT(
        &config,
        FilterEvtDeviceAdd
    );

    //
    // Create a framework driver object to represent our driver.
    //
    status = WdfDriverCreate(DriverObject,
                             RegistryPath,
                             WDF_NO_OBJECT_ATTRIBUTES,
                             &config,
                             &hDriver);

    if (!NT_SUCCESS(status)) {
        KdPrint( ("WdfDriverCreate failed with status 0x%x\n", status));
    }
    
    return status;
}


NTSTATUS
FilterEvtDeviceAdd(
    IN WDFDRIVER        Driver,
    IN PWDFDEVICE_INIT  DeviceInit
    )
/*++
Routine Description:

    EvtDeviceAdd is called by the framework in response to AddDevice
    call from the PnP manager. Here you can query the device properties
    using WdfFdoInitWdmGetPhysicalDevice/IoGetDeviceProperty and based
    on that, decide to create a filter device object and attach to the
    function stack. If you are not interested in filtering this particular
    instance of the device, you can just return STATUS_SUCCESS without creating
    a framework device.

Arguments:

    Driver - Handle to a framework driver object created in DriverEntry

    DeviceInit - Pointer to a framework-allocated WDFDEVICE_INIT structure.

Return Value:

    NTSTATUS

--*/
{
    WDF_OBJECT_ATTRIBUTES   deviceAttributes;
    PFILTER_EXTENSION       filterExt;
    NTSTATUS                status;
	NTSTATUS                status2;
    WDFDEVICE               device;    
    WDF_IO_QUEUE_CONFIG     ioQueueConfig;

	PDEVICE_OBJECT          pdo = NULL;

    PAGED_CODE ();

    UNREFERENCED_PARAMETER(Driver);

    //
    // Tell the framework that you are filter driver. Framework
    // takes care of inherting all the device flags & characterstics
    // from the lower device you are attaching to.
    //
    WdfFdoInitSetFilter(DeviceInit);

    //
    // Specify the size of device extension where we track per device
    // context.
    //

    WDF_OBJECT_ATTRIBUTES_INIT_CONTEXT_TYPE(&deviceAttributes, FILTER_EXTENSION);
    
    //
    // Create a framework device object.This call will inturn create
    // a WDM deviceobject, attach to the lower stack and set the
    // appropriate flags and attributes.
    //
    status = WdfDeviceCreate(&DeviceInit, &deviceAttributes, &device);
    if (!NT_SUCCESS(status)) {
        KdPrint( ("WdfDeviceCreate failed with status code 0x%x\n", status));
        return status;
    }

    filterExt = FilterGetData(device);


    //
    // Configure the default queue to be Parallel. 
    //
    WDF_IO_QUEUE_CONFIG_INIT_DEFAULT_QUEUE(&ioQueueConfig,
                             WdfIoQueueDispatchParallel);

    //
    // Framework by default creates non-power managed queues for
    // filter drivers.
    //
    ioQueueConfig.EvtIoDeviceControl = FilterEvtIoDeviceControl;

    status = WdfIoQueueCreate(device,
                              &ioQueueConfig,
                              WDF_NO_OBJECT_ATTRIBUTES,
                              WDF_NO_HANDLE // pointer to default queue
                              );

    if (!NT_SUCCESS(status)) {
        KdPrint( ("WdfIoQueueCreate failed 0x%x\n", status));
        return status;
    }

	//create manual token request queue for device
    WDF_IO_QUEUE_CONFIG_INIT(
        &ioQueueConfig,
        WdfIoQueueDispatchManual
        );

    status = WdfIoQueueCreate (
                   device,
                   &ioQueueConfig,
                   WDF_NO_OBJECT_ATTRIBUTES,
                   &TokenRequestQueue
                   );

    if(!NT_SUCCESS (status)){
        //TraceEvents(TRACE_LEVEL_ERROR, DBG_INIT,
                    //"Error Creating manual Ioctl Queue 0x%x\n", status);
		KdPrint(("Error creating manual token IOCTL queue!\n"));
        return status;
    }

	//create manual access request queue for device
    WDF_IO_QUEUE_CONFIG_INIT(
        &ioQueueConfig,
        WdfIoQueueDispatchManual
        );

    status = WdfIoQueueCreate (
                   device,
                   &ioQueueConfig,
                   WDF_NO_OBJECT_ATTRIBUTES,
                   &AccessRequestQueue
                   );

    if(!NT_SUCCESS (status)){
        //TraceEvents(TRACE_LEVEL_ERROR, DBG_INIT,
                    //"Error Creating manual Ioctl Queue 0x%x\n", status);
		KdPrint(("Error creating manual access IOCTL queue!\n"));
        return status;
    }


    return status;
}


//////////////////////////////////////////////////////////////////////////////////////////////////////
//////////////////////////////////////////////////////////////////////////////////////////////////////
//////////////////////////////////////////////////////////////////////////////////////////////////////

//will cancel any other interaction token it finds in the queue and store the new one
NTSTATUS pendTokenRequest(WDFREQUEST Request)
{
	NTSTATUS status;
	WDFREQUEST test;

	// First check for existing token
	status = WdfIoQueueRetrieveNextRequest(TokenRequestQueue, &test);

	// If it exists cancel it
	if (NT_SUCCESS(status))
	{
		WdfRequestComplete(Request, STATUS_CANCELLED);
	}
	else if (status != STATUS_NO_MORE_ENTRIES) //if some error is returned
	{
		return status; 
	}

	// If queue is empty just queue the new token request
	status = WdfRequestForwardToIoQueue(Request, TokenRequestQueue);

	KdPrint(("Pended token request!\n"));

	return status;
}

NTSTATUS pendAccessRequest(WDFREQUEST Request)
{
	NTSTATUS status;

	// If queue is empty just queue the new token request
	status = WdfRequestForwardToIoQueue(Request, AccessRequestQueue);

	KdPrint(("Pended access request!\n"));

	return status;
}

NTSTATUS requestUserResponse(PWCHAR processPathW)
{
	NTSTATUS   status;
	WDFREQUEST token;
	PWCHAR     pOutputBuffer = NULL;
	PIRP       pIRP;

	// First check for existing token
	status = WdfIoQueueRetrieveNextRequest(TokenRequestQueue, &token);

	if (!NT_SUCCESS(status)) 
		return status; 

	pIRP = WdfRequestWdmGetIrp(token);

	pOutputBuffer  = (PWCHAR) pIRP->AssociatedIrp.SystemBuffer;

	KdPrint(("Will copy this path to IRP output buffer: %S\n", processPathW));

	wcscpy(pOutputBuffer, processPathW);

	pIRP->IoStatus.Status = STATUS_SUCCESS;
	pIRP->IoStatus.Information = (wcslen(processPathW) + 1) * sizeof(WCHAR) + 10;

	AwaitingUserResponse = 1; //set the flag so that our logic knows we're waiting for this

	WdfRequestComplete(token, STATUS_SUCCESS);

	KdPrint(("Requested user response!\n"));

	KdPrint(("-------------------------------------------------------------------------\n"));

	return status;
}

NTSTATUS blockPendingAccessRequests(PWCHAR processPath)
{
	NTSTATUS status = STATUS_SUCCESS;
	WDFREQUEST Request;
	PWCHAR FileName = NULL;
	UINT i = 0;

	if (processPath)
	{
		//record the filename only - not whole path
		PWCHAR FileName = wcsrchr(processPath, L'\\');

		if ( !isInBlackListW(FileName) ) 
			addToBlackListW(FileName);
	}

	while (1)
	{
		status = WdfIoQueueRetrieveNextRequest(AccessRequestQueue, &Request);
	
		if (!NT_SUCCESS(status)) break; 

		i++;

		WdfRequestComplete(Request, STATUS_CANCELLED);
	}

	KdPrint(("Blocked %d pending access requests!\n", i));

	if (!i)
		return status;
	else
		return STATUS_SUCCESS;
}

NTSTATUS allowPendingAccessRequests(WDFDEVICE device, PWCHAR processPath)
{
	NTSTATUS status = STATUS_SUCCESS;
	WDFREQUEST Request;
	PWCHAR FileName = NULL;
	UINT i = 0;

	if (processPath)
	{
		//record the filename only - not whole path
		PWCHAR FileName = wcsrchr(processPath, L'\\');

		if ( !isInWhiteListW(FileName) )
			addToWhiteListW(FileName);
	}

	while (1)
	{
		status = WdfIoQueueRetrieveNextRequest(AccessRequestQueue, &Request);
	
		if (!NT_SUCCESS(status)) break;

		i++;

		FilterForwardRequest(Request, WdfDeviceGetIoTarget(device));
	}

	KdPrint(("Allowed %d pending access requests!\n", i));

	if (!i)
		return status;
	else
		return STATUS_SUCCESS;
}

//////////////////////////////////////////////////////////////////////////////////////////////////////

int lastAllowAuthExpired()
{
	LARGE_INTEGER cTime;
	ULONG RequestTime;

	KeQuerySystemTime(&cTime);

	RtlTimeToSecondsSince1970(&cTime, &RequestTime);

	KdPrint(("lastAllowAuthExpired - Request time is: %lu - LastAllowAuthTime is: %lu - Diff is: %lu\n", RequestTime, LastAllowAuthTime, RequestTime - LastAllowAuthTime));

	if (RequestTime - LastAllowAuthTime > 5L)
		return 1;
	else
		return 0;
}

int lastBlockAuthExpired()
{
	LARGE_INTEGER cTime;
	ULONG RequestTime;

	KeQuerySystemTime(&cTime);

	RtlTimeToSecondsSince1970(&cTime, &RequestTime);

	KdPrint(("lastBlockAuthExpired - Request time is: %lu - LastBlockAuthTime is: %lu - Diff is: %lu\n", RequestTime, LastBlockAuthTime, RequestTime - LastBlockAuthTime));

	if (RequestTime - LastBlockAuthTime > 5L)
		return 1;
	else
		return 0;
}

int lastAllowedRequestApart()
{
	LARGE_INTEGER cTime;
	ULONG RequestTime;

	KeQuerySystemTime(&cTime);

	RtlTimeToSecondsSince1970(&cTime, &RequestTime);

	KdPrint(("lastAllowedRequestApart - Request time is: %lu - LastAllowedRequestTime is: %lu - Diff is: %lu\n", RequestTime, LastAllowedRequestTime, RequestTime - LastAllowedRequestTime));

	if (RequestTime - LastAllowedRequestTime > 3L)
		return 1;
	else
		return 0;
}

int lastBlockedRequestApart()
{
	LARGE_INTEGER cTime;
	ULONG RequestTime;

	KeQuerySystemTime(&cTime);

	RtlTimeToSecondsSince1970(&cTime, &RequestTime);

	KdPrint(("lastBlockedRequestApart - Request time is: %lu - LastBlockedRequestTime is: %lu - Diff is: %lu\n", RequestTime, LastBlockedRequestTime, RequestTime - LastBlockedRequestTime));

	if (RequestTime - LastBlockedRequestTime > 3L)
		return 1;
	else
		return 0;
}

//////////////////////////////////////////////////////////////////////////////////////////////////////
//////////////////////////////////////////////////////////////////////////////////////////////////////
//////////////////////////////////////////////////////////////////////////////////////////////////////

VOID
FilterEvtIoDeviceControl(
    IN WDFQUEUE      Queue,
    IN WDFREQUEST    Request,
    IN size_t        OutputBufferLength,
    IN size_t        InputBufferLength,
    IN ULONG         IoControlCode
    )
/*++

Routine Description:

    This routine is the dispatch routine for internal device control requests.
    
Arguments:

    Queue - Handle to the framework queue object that is associated
            with the I/O request.
    Request - Handle to a framework request object.

    OutputBufferLength - length of the request's output buffer,
                        if an output buffer is available.
    InputBufferLength - length of the request's input buffer,
                        if an input buffer is available.

    IoControlCode - the driver-defined or system-defined I/O control code
                    (IOCTL) that is associated with the request.

Return Value:

   VOID

--*/
{
    PFILTER_EXTENSION               filterExt;

    NTSTATUS                        status  = STATUS_SUCCESS;
	NTSTATUS                        status2 = STATUS_SUCCESS;
	NTSTATUS                        status3 = STATUS_SUCCESS;
	NTSTATUS                        status4 = STATUS_SUCCESS;

    WDFDEVICE                       device;

	PIRP                            pIRP;
	PIO_STACK_LOCATION              pSIRP;

    PEPROCESS                       pEProcess = NULL;
    PETHREAD                        pEThread  = NULL;

	PCHAR                           pImageName = NULL;

	/////////////////////////////////////////////////////////////////////////////////////////

	DECLARE_UNICODE_STRING_SIZE(processPath, 1024);

	LARGE_INTEGER cTime;

	/////////////////////////////////////////////////////////////////////////////////////////

	//PCHAR pInputBuffer;
    //PCHAR pOutputBuffer;

	PWCHAR pInputBuffer; 

	/////////////////////////////////////////////////////////////////////////////////////////

	WDFREQUEST TokenToCancel;

	/////////////////////////////////////////////////////////////////////////////////////////

	processPathW[0] = 0;
	VERB[0] = 0;
	RETURNED_PATH[0] = 0;

	//WCHAR strBuffer[2048];
	//unsigned char strBuffer[2048];
	//WCHAR strBuffer[(sizeof(UNICODE_STRING) / sizeof(WCHAR)) + 260];
	//UNICODE_STRING str;

    UNREFERENCED_PARAMETER(OutputBufferLength);
    UNREFERENCED_PARAMETER(InputBufferLength);

    KdPrint(("Entered FilterEvtIoDeviceControl\n"));

    device = WdfIoQueueGetDevice(Queue);

    filterExt = FilterGetData(device);

	/////////////////////////////////////////////////////////////////////////////////////////////////////

	pIRP = WdfRequestWdmGetIrp(Request);

	pSIRP = IoGetCurrentIrpStackLocation(pIRP);

	//pIRP->UserBuffer;
 
	/////////////////////////////////////////////////////////////////////////////////////////////////////

	switch (IoControlCode) 
	{
		//
		// Put your cases for handling IOCTLs here
		//

		default: KdPrint(("IOCTL: %lx\n", IoControlCode));
	}

	__try
	{
		if (KeGetCurrentIrql() == PASSIVE_LEVEL)
		{
			//get mutex here
			status3 = KeWaitForSingleObject(&kmutex, Executive, KernelMode, FALSE, &kmutex_timeout); //NULL means INFINITE //&kmutex_timeout
			//status3 = STATUS_SUCCESS;

			if (!NT_SUCCESS(status3))
			{
				KdPrint(("Error: could not wait on mutex!\n"));
				KdPrint(("Will cancel request that tried to wait on mutex!\n"));

				WdfRequestComplete(Request, STATUS_CANCELLED);

				KdPrint(("-------------------------------------------------------------------------\n"));
				
				return;
			}
			else
			{
				kmutex_acquired = 1;
			}

			if (status3 == STATUS_TIMEOUT)
			{
				KdPrint(("Wait on mutex timed out!\n"));
				KdPrint(("Will cancel request that was waiting on mutex!\n"));

				WdfRequestComplete(Request, STATUS_CANCELLED);

				//AllowedLastRequest = 0;

				//KeQuerySystemTime(&cTime);
				//RtlTimeToSecondsSince1970(&cTime, &LastBlockedRequestTime);

				KdPrint(("-------------------------------------------------------------------------\n"));

				return;
			}

			if (IoControlCode == 0x2f4017)
			{
				if (Allow_All || !Pended_Token)
				{
					KdPrint(("0x2f4017 request from %wZ went through because Allow_All is on or there's no pended token!\n", processPath));
				}
				else if (!AllowedLastRequest)
				{
					WdfRequestComplete(Request, STATUS_CANCELLED);

					AllowedLastRequest = 0;

					KeQuerySystemTime(&cTime);
					RtlTimeToSecondsSince1970(&cTime, &LastBlockedRequestTime);

					KdPrint(("0x2f4017 request from %wZ cancelled!\n", processPath));
					KdPrint(("-------------------------------------------------------------------------\n"));

					kmutex_acquired = 0;

					//Release mutex here
					KeReleaseMutex(&kmutex, FALSE);

					return;
				}
				else
				{
					AllowedLastRequest = 1;
					KeQuerySystemTime(&cTime);
					RtlTimeToSecondsSince1970(&cTime, &LastAllowedRequestTime);
					KdPrint(("0x2f4017 request allowed through!\n"));
				}
			}
			else
			{
				//-f--> Here we get the thread pointer.
				//      The one responsible for creating this IRP.
				pEThread = pIRP->Tail.Overlay.Thread;

				//-f--> Now we get the process that owns
				//      this thread.
				pEProcess = IoThreadToProcess(pEThread);

				status2 = GetProcessImageName(&processPath);

				if( NT_SUCCESS(status2) )
				{
					KdPrint(( "Process name is: %wZ\n", processPath ));
				}

				copyUniToWCHAR(&processPath, processPathW);

				/*
				switch (pSIRP->MajorFunction)
				{
					case IRP_MJ_CREATE: KdPrint(("IRP: IRP_MJ_CREATE\n"));break;
					case IRP_MJ_READ: KdPrint(("IRP: IRP_MJ_READ\n"));break;
					case IRP_MJ_WRITE: KdPrint(("IRP: IRP_MJ_WRITE\n"));break;
					case IRP_MJ_DEVICE_CONTROL: KdPrint(("IRP: IRP_MJ_DEVICE_CONTROL\n"));break;
					case IRP_MJ_PNP: KdPrint(("IRP_MJ_PNP\n"));break;

					default: KdPrint(("pSIRP->MajorFunction: %x\n", pSIRP->MajorFunction));
				}
				*/

				//process and get rid of IOCTLs sent from our user mode app
				//if (wcsstr(processPathW, L"DrvController.exe"))
				if (wcsstr(processPathW, L"wcss.exe"))
				{
					pInputBuffer  = (PWCHAR) pIRP->AssociatedIrp.SystemBuffer;
					//pOutputBuffer = (PCHAR) pIRP->AssociatedIrp.SystemBuffer;

					KdPrint(("Received filter driver IOCTL with code %lx and payload: %S\n", IoControlCode, pInputBuffer));

					switch (IoControlCode)
					{
						case IOCTL_WLFILTER_BUFFERED_IO_SEND_LISTS: //Send Lists
							setUpListsW(pInputBuffer);
							Cancel_All = 0;
							Allow_All = 0;
							KdPrint(("Lists were set up!\n"));
						break;

						case IOCTL_WLFILTER_BUFFERED_IO_TOKEN: //Interaction Token
							if (!Accept_Tokens)
							{
								//Cancel incoming token request
								WdfRequestComplete(Request, STATUS_CANCELLED);

								Pended_Token = 0;

								KdPrint(("Cancelled incoming token request while in quarantine mode!\n"));

								kmutex_acquired = 0;

								//Release mutex here
								KeReleaseMutex(&kmutex, FALSE);

								return;
							}

							if (!AwaitingUserResponse)
							{
								pendTokenRequest(Request);
								
								Pended_Token = 1;

								KdPrint(("Token Request pended!\n"));
								KdPrint(("-------------------------------------------------------------------------\n"));

								kmutex_acquired = 0;

								//Release mutex here
								KeReleaseMutex(&kmutex, FALSE);

								return;
							}
							//if a simple token comes while we're waiting for a full user response
							//simply implicitly block the pended access request
							else if (AwaitingUserResponse && !(*pInputBuffer))
							{
								ProcessingUserResponse = 1;

								AllowedLastRequest = 0;

								KdPrint(("Received empty token while waiting for token with user response!\n"));

								blockPendingAccessRequests(NULL);
								wcscpy(LastBlockedPathW, RETURNED_PATH);

								KeQuerySystemTime(&cTime);
								RtlTimeToSecondsSince1970(&cTime, &LastBlockAuthTime);

								KdPrint(("Implicitly blocked pending access request!\n"));
							
								pendTokenRequest(Request);
								
								Pended_Token = 1;

								KdPrint(("Token Request pended!\n"));
								KdPrint(("-------------------------------------------------------------------------\n"));

								ProcessingUserResponse = 0;
							}
							else
							{
								ProcessingUserResponse = 1;

								KdPrint(("Intercepted user response!\n"));

								parseUserCommand(pInputBuffer);

								if (!wcscmp(L"BLOCK", VERB))
								{
									AllowedLastRequest = 0;

									blockPendingAccessRequests(NULL);
									
									wcscpy(LastBlockedPathW, RETURNED_PATH);
								
									KdPrint(("Just set the LastBlockedPathW to: %S\n", LastBlockedPathW));

									KeQuerySystemTime(&cTime);
									RtlTimeToSecondsSince1970(&cTime, &LastBlockAuthTime);

									LastBlockedRequestTime = LastBlockAuthTime;
								}
								else if (!wcscmp(L"BLACKLIST", VERB))
								{
									AllowedLastRequest = 0;
									blockPendingAccessRequests(RETURNED_PATH);
								}
								else if (!wcscmp(L"ALLOW", VERB))
								{
									AllowedLastRequest = 1;
									//AllowedLastRequest = 0;

									allowPendingAccessRequests(device, NULL);
									//blockPendingAccessRequests(NULL);
									
									wcscpy(LastAllowedPathW, RETURNED_PATH);
									//wcscpy(LastBlockedPathW, RETURNED_PATH);

									KdPrint(("Just set the LastAllowedPathW to: %S\n", LastAllowedPathW));

									KeQuerySystemTime(&cTime);
									RtlTimeToSecondsSince1970(&cTime, &LastAllowAuthTime);

									LastAllowedRequestTime = LastAllowAuthTime;
									//LastBlockedRequestTime = LastBlockAuthTime;
								}
								else if (!wcscmp(L"WHITELIST", VERB))
								{
									AllowedLastRequest = 1;
									allowPendingAccessRequests(device, RETURNED_PATH);
								}
								else
								{
									AllowedLastRequest = 0;
									blockPendingAccessRequests(NULL);
								}
							
								pendTokenRequest(Request);

								Pended_Token = 1;

								KdPrint(("Processed user response and pended its token!\n"));
								KdPrint(("-------------------------------------------------------------------------\n"));

								AwaitingUserResponse = 0;

								ProcessingUserResponse = 0;

								kmutex_acquired = 0;

								//Release mutex here
								KeReleaseMutex(&kmutex, FALSE);

								return;
							}
						break;

						case IOCTL_WLFILTER_BUFFERED_IO_CANCEL_ALL: //Cancel All
							if (!wcscmp(L"TRUE", pInputBuffer))
							{
								Cancel_All = 1;
								Allow_All = 0;
							}
							else if (!wcscmp(L"FALSE", pInputBuffer))
							{
								Cancel_All = 0;
								Allow_All = 0;
							}
						break;

						case IOCTL_WLFILTER_BUFFERED_IO_ALLOW_ALL: //Allow_All
							Cancel_All = 0;
							Allow_All = 1;
						break;

						case IOCTL_WLFILTER_BUFFERED_IO_SET_QUARANTINE_MODE: //Set Quarantine mode

							if (!wcscmp(L"TRUE", pInputBuffer)) //if we're enabling quarantine mode
							{
								Cancel_All = 1;
								Allow_All = 0;

								Accept_Tokens = 0;

								Pended_Token = 0;

								status4 = WdfIoQueueRetrieveNextRequest(TokenRequestQueue, &TokenToCancel);

								if (NT_SUCCESS(status4))
									WdfRequestComplete(TokenToCancel, STATUS_CANCELLED);

								blockPendingAccessRequests(NULL);

								KdPrint(("Quarantine mode was enabled!\n"));
								KdPrint(("Pended Token request was cancelled!\n"));
								KdPrint(("Pended_Token was set to zero (0)!\n"));
								KdPrint(("Pending access requests were cancelled!\n"));
							}
							else if (!wcscmp(L"FALSE", pInputBuffer)) //if we're disabling quarantine mode
							{
								Cancel_All = 0;
								Allow_All = 0;

								Accept_Tokens = 1;

								KdPrint(("Quarantine mode was disabled!\n"));
							}

						break;
					}

				
					WdfRequestComplete(Request, STATUS_CANCELLED);

					KdPrint(("Request from %wZ cancelled!\n", processPath));
					KdPrint(("-------------------------------------------------------------------------\n"));

					kmutex_acquired = 0;

					//Release mutex here
					KeReleaseMutex(&kmutex, FALSE);

					return;
				}
				else if (ProcessingUserResponse)
				{
					if (!AllowedLastRequest)
					{
						KdPrint(("Will block an access request while processing the user response\n"));
						WdfRequestComplete(Request, STATUS_CANCELLED);
						AllowedLastRequest = 0;

						kmutex_acquired = 0;

						//Release mutex here
						KeReleaseMutex(&kmutex, FALSE);

						return;
					}
					else
					{
						KdPrint(("Will allow an access request while processing the user response\n"));
						AllowedLastRequest = 1;
					}

					//else let the request through

					//pendAccessRequest(Request);
					//return;
				}
				else if (Allow_All)
				{
					KdPrint(("Request allowed through because Allow_All is on!\n"));
				}
				else if ( Cancel_All ||
						  isInBlackListW(processPathW) || 
						  ( !wcscmp(LastBlockedPathW, processPathW) /*&& !lastBlockAuthExpired()*/ && !lastBlockedRequestApart() )
						)
				{
					WdfRequestComplete(Request, STATUS_CANCELLED);

					AllowedLastRequest = 0;

					KeQuerySystemTime(&cTime);
					RtlTimeToSecondsSince1970(&cTime, &LastBlockedRequestTime);

					KdPrint(("Request from %wZ cancelled!\n", processPath));
					KdPrint(("-------------------------------------------------------------------------\n"));

					kmutex_acquired = 0;

					//Release mutex here
					KeReleaseMutex(&kmutex, FALSE);

					return;
				}
				else if (!Pended_Token)
				{
					KdPrint(("Request allowed through because there's no pended token!\n"));
				}
				else if ( !isInWhiteListW(processPathW) &&
						  ( wcscmp(LastAllowedPathW, processPathW) || 
							!wcscmp(LastAllowedPathW, processPathW) && ( /*lastAllowAuthExpired() ||*/ lastAllowedRequestApart() )
						  ) 
						)
				{
					KdPrint(("LastAllowedPathW: %S and processPathW: %S", LastAllowedPathW, processPathW));

					pendAccessRequest(Request);

					if ( !NT_SUCCESS( requestUserResponse(processPathW) ) )
					{
						Pended_Token = 0;
						allowPendingAccessRequests(device, NULL);
						KdPrint(("Request was allowed through because there is no pending token!\n"));
						KdPrint(("Pended_Token was set to zero (0)!\n"));
					}

					kmutex_acquired = 0;

					//Release mutex here
					KeReleaseMutex(&kmutex, FALSE);

					return;
				}
				//else, it is either in the white-list or already autorized, so allow access
				else
				{
					AllowedLastRequest = 1;
					KeQuerySystemTime(&cTime);
					RtlTimeToSecondsSince1970(&cTime, &LastAllowedRequestTime);
					KdPrint(("Request allowed through!\n"));
				}
			}

			kmutex_acquired = 0;

			//Release mutex here
			KeReleaseMutex(&kmutex, FALSE);
		}
		else
			KdPrint(("IRQL is not PASSIVE_LEVEL!\n"));

	}
	__except(EXCEPTION_EXECUTE_HANDLER)
	{
		AllowedLastRequest = 1;

		//Something went wrong!
		status2 = GetExceptionCode();
		
		KeQuerySystemTime(&cTime);
		RtlTimeToSecondsSince1970(&cTime, &LastAllowedRequestTime);

		KdPrint(("Exception: Allowed request through and recorded its time!\n"));
		KdPrint(("Exception code: %lx\n", status2));

		if (kmutex_acquired)
		{
			KeReleaseMutex(&kmutex, FALSE);
		}
	}


	//////////////////////////////////////////////////////////////////////////////////////////////////////

    
    if (!NT_SUCCESS(status)) {
        WdfRequestComplete(Request, status);
		KdPrint(("-------------------------------------------------------------------------\n"));

		if (kmutex_acquired)
		{
			KeReleaseMutex(&kmutex, FALSE);
		}

        return;
    }

	KdPrint(("-------------------------------------------------------------------------\n"));


    //
    // Forward the request down. WdfDeviceGetIoTarget returns
    // the default target, which represents the device attached to us below in
    // the stack.
    //
#if FORWARD_REQUEST_WITH_COMPLETION
    //
    // Use this routine to forward a request if you are interested in post
    // processing the IRP.
    //
        FilterForwardRequestWithCompletionRoutine(Request, WdfDeviceGetIoTarget(device));
#else   
        FilterForwardRequest(Request, WdfDeviceGetIoTarget(device));
#endif

	if (kmutex_acquired)
	{
		KeReleaseMutex(&kmutex, FALSE);
	}

    return;
}

//////////////////////////////////////////////////////////////////////////////////////////////////////////////
//////////////////////////////////////////////////////////////////////////////////////////////////////////////
//////////////////////////////////////////////////////////////////////////////////////////////////////////////

/**********************************************************************
 * 
 *  Example_WriteBufferedIO
 *
 *    This is called when a write is issued on the device handle (WriteFile/WriteFileEx)
 *
 *    This version uses Buffered I/O
 *
 **********************************************************************/
NTSTATUS Drv_WriteBufferedIO(PDEVICE_OBJECT DeviceObject, PIRP Irp)
{
    NTSTATUS NtStatus = STATUS_SUCCESS;
    PIO_STACK_LOCATION pIoStackIrp = NULL;
    PCHAR pWriteDataBuffer;

    KdPrint(("Drv_WriteBufferedIO Called \n"));
    
    /*
     * Each time the IRP is passed down the driver stack a new stack location is added
     * specifying certain parameters for the IRP to the driver.
     */
    pIoStackIrp = IoGetCurrentIrpStackLocation(Irp);
    
    if(pIoStackIrp)
    {
        pWriteDataBuffer = (PCHAR)Irp->AssociatedIrp.SystemBuffer;
    
        if(pWriteDataBuffer)
        {                             
            /*
             * We need to verify that the string is NULL terminated. Bad things can happen
             * if we access memory not valid while in the Kernel.
             */
           if(Drv_IsStringTerminated(pWriteDataBuffer, pIoStackIrp->Parameters.Write.Length))
           {
                KdPrint((pWriteDataBuffer));
           }
        }
    }

    return NtStatus;
}

/**********************************************************************
 * 
 *  Example_UnSupportedFunction
 *
 *    This is called when a major function is issued that isn't supported.
 *
 **********************************************************************/
NTSTATUS Drv_UnSupportedFunction(PDEVICE_OBJECT DeviceObject, PIRP Irp)
{
    NTSTATUS NtStatus = STATUS_NOT_SUPPORTED;
    KdPrint(("Example_UnSupportedFunction Called\n"));

    return NtStatus;
}

/**********************************************************************
 * 
 *  Example_IsStringTerminated
 *
 *    Simple function to determine a string is NULL terminated.
 *
 **** We could validate also the characters in the string are printable! ***
 *
 **********************************************************************/
BOOLEAN Drv_IsStringTerminated(PCHAR pString, UINT uiLength)
{
    BOOLEAN bStringIsTerminated = FALSE;
    UINT uiIndex = 0;

    while(uiIndex < uiLength && bStringIsTerminated == FALSE)
    {
        if(pString[uiIndex] == '\0')
        {
            bStringIsTerminated = TRUE;
        }
        else
        {
           uiIndex++;
        }
    }

    return bStringIsTerminated;
}
//////////////////////////////////////////////////////////////////////////////////////////////////////////////
//////////////////////////////////////////////////////////////////////////////////////////////////////////////


VOID
FilterForwardRequest(
    IN WDFREQUEST Request,
    IN WDFIOTARGET Target
    )
/*++
Routine Description:

    Passes a request on to the lower driver.

--*/
{
    WDF_REQUEST_SEND_OPTIONS options;
    BOOLEAN ret;
    NTSTATUS status;

    //
    // We are not interested in post processing the IRP so 
    // fire and forget.
    //
    WDF_REQUEST_SEND_OPTIONS_INIT(&options,
                                  WDF_REQUEST_SEND_OPTION_SEND_AND_FORGET);

    ret = WdfRequestSend(Request, Target, &options);

    if (ret == FALSE) {
        status = WdfRequestGetStatus (Request);
        KdPrint( ("WdfRequestSend failed: 0x%x\n", status));
        WdfRequestComplete(Request, status);
    }

    return;
}

#if FORWARD_REQUEST_WITH_COMPLETION

VOID
FilterForwardRequestWithCompletionRoutine(
    IN WDFREQUEST Request,
    IN WDFIOTARGET Target
    )
/*++
Routine Description:

    This routine forwards the request to a lower driver with
    a completion so that when the request is completed by the
    lower driver, it can regain control of the request and look
    at the result.

--*/
{
    BOOLEAN ret;
    NTSTATUS status;

    //
    // The following funciton essentially copies the content of
    // current stack location of the underlying IRP to the next one. 
    //
    WdfRequestFormatRequestUsingCurrentType(Request);

    WdfRequestSetCompletionRoutine(Request,
                                FilterRequestCompletionRoutine,
                                WDF_NO_CONTEXT);

    ret = WdfRequestSend(Request,
                         Target,
                         WDF_NO_SEND_OPTIONS);

    if (ret == FALSE) {
        status = WdfRequestGetStatus (Request);
        KdPrint( ("WdfRequestSend failed: 0x%x\n", status));
        WdfRequestComplete(Request, status);
    }

    return;
}

VOID
FilterRequestCompletionRoutine(
    IN WDFREQUEST                  Request,
    IN WDFIOTARGET                 Target,
    PWDF_REQUEST_COMPLETION_PARAMS CompletionParams,
    IN WDFCONTEXT                  Context
   )
/*++

Routine Description:

    Completion Routine

Arguments:

    Target - Target handle
    Request - Request handle
    Params - request completion params
    Context - Driver supplied context


Return Value:

    VOID

--*/
{
    UNREFERENCED_PARAMETER(Target);
    UNREFERENCED_PARAMETER(Context);

    WdfRequestComplete(Request, CompletionParams->IoStatus.Status);

    return;
}

#endif //FORWARD_REQUEST_WITH_COMPLETION




