/*++

Copyright (c) Microsoft Corporation.  All rights reserved.

    THIS CODE AND INFORMATION IS PROVIDED "AS IS" WITHOUT WARRANTY OF ANY
    KIND, EITHER EXPRESSED OR IMPLIED, INCLUDING BUT NOT LIMITED TO THE
    IMPLIED WARRANTIES OF MERCHANTABILITY AND/OR FITNESS FOR A PARTICULAR
    PURPOSE.

Module Name:

    filter.c

Abstract:

    This module shows how to a write a generic filter driver. The driver demonstrates how 
    to support device I/O control requests through queues. All the I/O requests passed on to 
    the lower driver. This filter driver shows how to handle IRP postprocessing by forwarding 
    the requests with and without a completion routine. To forward with a completion routine
    set the define FORWARD_REQUEST_WITH_COMPLETION to 1. 

Environment:

    Kernel mode

--*/

#include "filter.h"


#ifdef ALLOC_PRAGMA
#pragma alloc_text (INIT, DriverEntry)
#pragma alloc_text (PAGE, FilterEvtDeviceAdd)
#endif

// Declarations for process name getting
typedef PCHAR (*GET_PROCESS_IMAGE_NAME) (PEPROCESS Process);
GET_PROCESS_IMAGE_NAME gGetProcessImageFileName;

static int Cancel_All = 0;

// {629ED16E-E936-4460-A2B3-A88C4309F895}
static const GUID WLFILTER_INTERFACE_GUID = { 0x629ed16e, 0xe936, 0x4460, { 0xa2, 0xb3, 0xa8, 0x8c, 0x43, 0x9, 0xf8, 0x95 } };

#define DOS_DEVICE_NAME  L"\\DosDevices\\wlfilter3"
DECLARE_CONST_UNICODE_STRING(dosDeviceName, DOS_DEVICE_NAME);

//WCHAR stringBuffer[1024];
//UNICODE_STRING  InterfaceName;

WCHAR processPathW[1024];

//////////////////////////////////////////////////////////////////////////////

UINT isWhiteSpace (WCHAR c)
{
	if (c == L' ' || c == L'\b' || c == L'\t' || c == L'\v')
		return 1;
	else
		return 0;
}

//////////////////////////////////////////////////////////////////////////////

static WCHAR wsTokens[99][260];

void tokenizeWString(PWCHAR s, WCHAR c)
{
	UINT i = 0;
	UINT j = 0;
	UINT k = 0;

	for (i = 0; i < 99; i++) wsTokens[i][0] = L'\0'; //init to blank strings

	i = 0;

	while (s[i] != L'\0')
	{
		if (s[i] != c)
			wsTokens[j][k++] = s[i++];
		else
		{
			wsTokens[j][k] = L'\0';
			j++;
			k = 0;
		}
	}

}

//////////////////////////////////////////////////////////////////////////////

void trimString(PCHAR str)
{
  PCHAR end;

  // Trim leading space
  while(isspace(*str)) str++;

  // Trim trailing space
  end = str + strlen(str) - 1;
  while(end > str && isspace(*end)) end--;

  // Write new null terminator
  *(end+1) = 0;
}

void trimStringW(PWCHAR str)
{
  PWCHAR end;

  // Trim leading space
  //while(iswspace(*str)) str++;
  while(isWhiteSpace(*str)) str++;

  // Trim trailing space
  end = str + wcslen(str) - 1;
  //while(end > str && iswspace(*end)) end--;
  while(end > str && isWhiteSpace(*end)) end--;

  // Write new null terminator
  *(end+1) = L'\0';
}


//////////////////////////////////////////////////////////////////////////////

//White-list
static char wl[99][260];

static UINT wllen = 0;

void setUpWhiteList(PCHAR pWL)
{
	UINT i = 0;
	char* pch = NULL;
	char* next_pch = NULL;

	for (i = 0; i < 99; i++) wl[i][0] = '\0'; //init to blank strings

	//pch = strchr (pWL, ',');
	pch = strtok_s(pWL, "," , &next_pch);

	i = 0;
	while (pch != NULL)
	{
		strcpy(wl[i++], pch);
		KdPrint(("New wl entry is: %s\n", pch));
		pch = strtok_s(NULL, "," , &next_pch);
	}

	wllen = i;
	KdPrint(("wllen = %d\n", wllen));
}

//White-list Unicode
static WCHAR wlw[99][1024];

static UINT wllenw = 0;

void setUpWhiteListW(PWCHAR pWL)
{
	UINT i = 0;

	for (i = 0; i < 99; i++) wlw[i][0] = L'\0'; //init to blank strings

	tokenizeWString(pWL, L',');

	i = 0;

	while (wsTokens[i][0] != L'\0')
	{
		wcscpy(wlw[i], wsTokens[i++]);
		KdPrint(("New wlw entry is: %wZ\n", wlw[i-1]));
	}

	wllenw = i;
	KdPrint(("wllenw = %d\n", wllenw));
}

//////////////////////////////////////////////////////////////////////////////

//Black-list
static char bl[99][260];

static UINT bllen = 0;

void setUpBlackList(PCHAR pBL)
{
	UINT i = 0;
	char* pch = NULL;
	char* next_pch = NULL;

	for (i = 0; i < 99; i++) bl[i][0] = '\0'; //init to blank strings

	//pch = strchr (pBL, ',');
	pch = strtok_s(pBL, "," , &next_pch);

	i = 0;
	while (pch != NULL)
	{
		strcpy(bl[i++], pch);
		KdPrint(("New bl entry is: %s\n", pch));
		pch = strtok_s(NULL, "," , &next_pch);
	}

	bllen = i;
	KdPrint(("bllen = %d\n", bllen));
}


//Black-list Unicode
static WCHAR blw[99][1024];

static UINT bllenw = 0;

void setUpBlackListW(PWCHAR pBL)
{
	UINT i = 0;

	for (i = 0; i < 99; i++) blw[i][0] = L'\0'; //init to blank strings

	tokenizeWString(pBL, L',');

	i = 0;

	while (wsTokens[i][0] != L'\0')
	{
		wcscpy(blw[i], wsTokens[i++]);
		KdPrint(("New blw entry is: %wZ\n", blw[i-1]));
	}

	bllenw = i;
	KdPrint(("bllenw = %d\n", bllenw));
}
///////////////////////////////////////////////////////////////////////////////

void setUpLists(PCHAR pL)
{
	PCHAR pWL = strstr(pL, "--WL");
	PCHAR pBL = strstr(pL, "--BL");

	if (!pWL || !pBL) return;

	*(pBL-1) = '\0';

	pWL += 4;
	pBL += 4;

	trimString(pWL);
	trimString(pBL);

	setUpWhiteList(pWL);
	setUpBlackList(pBL);
}


void setUpListsW(PWCHAR pL)
{
	PWCHAR pWL = wcsstr(pL, L"--WL");
	PWCHAR pBL = wcsstr(pL, L"--BL");

	if (!pWL || !pBL) return;

	*(pBL-1) = L'\0'; //or L'\0'

	pWL += 4;
	pBL += 4;

	trimStringW(pWL);
	trimStringW(pBL);

	setUpWhiteListW(pWL);
	setUpBlackListW(pBL);
}

//////////////////////////////////////////////////////////////////////////////

int isInWhiteList(PCHAR s)
{
	UINT i = 0;

	for (i = 0; i < wllen; i++)
	{
		//if (strstr(wl[i], s)) return 1; //working
		if (strstr(s, wl[i])) return 1;
	}
	
	return 0;
}


int isInWhiteListW(PWCHAR s)
{
	UINT i = 0;

	for (i = 0; i < wllenw; i++)
	{
		//if (wcsstr(wlw[i], s)) return 1;
		if ( !wcslen(wlw[i]) )
			return 0;
		else if (wcsstr(s, wlw[i])) 
			return 1;
	}
	
	return 0;
}

//////////////////////////////////////////////////////////////////////////////

int isInBlackList(PCHAR s)
{
	UINT i = 0;

	for (i = 0; i < bllen; i++)
	{
		//if (!strcmp(bl[i], s)) return 1;
		if (strstr(bl[i], s)) return 1;
	}
	
	return 0;
}

int isInBlackListW(PWCHAR s)
{
	UINT i = 0;

	for (i = 0; i < bllenw; i++)
	{
		if ( !wcslen(blw[i]) )
			return 0;
		else if (wcsstr(blw[i], s))
			return 1;
	}
	
	return 0;
}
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

	
    if (NULL == ZwQueryInformationProcess) {

        UNICODE_STRING routineName;

        RtlInitUnicodeString(&routineName, L"ZwQueryInformationProcess");

        ZwQueryInformationProcess = (QUERY_INFO_PROCESS) MmGetSystemRoutineAddress(&routineName);

        if (NULL == ZwQueryInformationProcess) {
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

    KdPrint(("WDF Generic Filter Driver\n"));
    KdPrint(("Built %s %s\n", __DATE__, __TIME__));
	//KdPrint(("%lu\n", IOCTL_AVIO_ALLOCATE_STREAM));
	//KdPrint(("IRP_MJ_CREATE: %lu\n", IRP_MJ_CREATE));

	__try
	{
		for (i = 0; i < 99; i++) wsTokens[i][0] = L'\0'; //init initial string tokens to blank strings

		setUpWhiteListW(L"Skype.exe,iexplore.exe");
		setUpBlackListW(L"googletalkplugin.exe,FlashPlayerPlugin");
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

	/*
	__try
	{
		if (KeGetCurrentIrql() == PASSIVE_LEVEL)
		{
			pdo = WdfDeviceWdmGetPhysicalDevice(device);

			status2 = IoRegisterDeviceInterface ( pdo,
												 (LPGUID) &WLFILTER_INTERFACE_GUID,
												 NULL, 
												 &InterfaceName );

			if (NT_SUCCESS(status2))
				KdPrint(("Driver interface registered with name: %wZ\n", InterfaceName));
			else
				KdPrint(("Driver interface NOT registered!\n"));
		}
		else
			KdPrint(("Could not register driver interface because IRQL != PASSIVE_LEVEL\n"));
		

		
		//if (KeGetCurrentIrql() == PASSIVE_LEVEL)
		//{
		//	status = WdfDeviceCreateSymbolicLink(device, &dosDeviceName);

		//	if (NT_SUCCESS(status))
		//		KdPrint(("Symbolic link created!\n"));
		//	else
		//		KdPrint(("Symbolic link NOT created!\n"));
		//}
		//else
		//	KdPrint(("Could not create symbolic link because IRQL != PASSIVE_LEVEL\n"));
		
	}
	__except(EXCEPTION_EXECUTE_HANDLER)
	{
		//Something went wrong!
		status = GetExceptionCode();
		KdPrint(("Exception: %lx\n", status));
		return status;
	}
	*/

    return status;
}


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
    NTSTATUS                        status = STATUS_SUCCESS;
	NTSTATUS                        status2 = STATUS_SUCCESS;
    WDFDEVICE                       device;

	PIRP                            pIRP;
	PIO_STACK_LOCATION              pSIRP;

    PEPROCESS                       pEProcess = NULL;
    PETHREAD                        pEThread  = NULL;

	PCHAR                           pImageName = NULL;

	/////////////////////////////////////////////////////////////////////////////////////////

	DECLARE_UNICODE_STRING_SIZE(processPath, 1024);

	/////////////////////////////////////////////////////////////////////////////////////////

	//PCHAR pInputBuffer;
    //PCHAR pOutputBuffer;

	PWCHAR pInputBuffer;

	/////////////////////////////////////////////////////////////////////////////////////////

	processPathW[0] = 0;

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
			//-f--> Here we get the thread pointer.
			//      The one responsible for creating this IRP.
			pEThread = pIRP->Tail.Overlay.Thread;

			//-f--> Now we get the process that owns
			//      this thread.
			pEProcess = IoThreadToProcess(pEThread);

			/*
			if( NULL != gGetProcessImageFileName ) 
			{
				pImageName = gGetProcessImageFileName( PsGetCurrentProcess() );
				if( NULL != pImageName )
				{
					//... Simple image name in pImageName -- up to 15 ASCII characters + terminating null
					KdPrint(( "Process name is: %s\n", pImageName ));
				}
			}
			*/

			status2 = GetProcessImageName(&processPath);

			if( NT_SUCCESS(status2) )
			{
				KdPrint(( "Process name is: %wZ\n", processPath ));
			}


			copyUniToWCHAR(&processPath, processPathW);


			switch (pSIRP->MajorFunction)
			{
				case IRP_MJ_CREATE: KdPrint(("IRP: IRP_MJ_CREATE\n"));break;
				case IRP_MJ_READ: KdPrint(("IRP: IRP_MJ_READ\n"));break;
				case IRP_MJ_WRITE: KdPrint(("IRP: IRP_MJ_WRITE\n"));break;
				case IRP_MJ_DEVICE_CONTROL: KdPrint(("IRP: IRP_MJ_DEVICE_CONTROL\n"));break;
				case IRP_MJ_PNP: KdPrint(("IRP_MJ_PNP\n"));break;

				default: KdPrint(("pSIRP->MajorFunction: %x\n", pSIRP->MajorFunction));
			}

			//process and get rid of filter driver control IOCTLs
			if (wcsstr(processPathW, L"DrvController.exe"))
			{
				pInputBuffer  = (PWCHAR) pIRP->AssociatedIrp.SystemBuffer;
				//pInputBuffer  = (PCHAR) pIRP->AssociatedIrp.SystemBuffer; //working
				//pOutputBuffer = (PCHAR) pIRP->AssociatedIrp.SystemBuffer;

				KdPrint(("Received filter driver control IOCTL with payload: %wZ\n", pInputBuffer));

				//setUpLists(pInputBuffer); //working
				setUpListsW(pInputBuffer);

				WdfRequestComplete(Request, STATUS_CANCELLED);

				//KdPrint(("Request from %s cancelled!\n", pImageName)); //working
				KdPrint(("Request from %wZ cancelled!\n", processPath));
				KdPrint(("-------------------------------------------------------------------------\n"));
				return;
			}

			
			//if ( Cancel_All || isInBlackList(pImageName) || !isInWhiteList(pImageName) ) //working
			if ( Cancel_All || isInBlackListW(processPathW) || !isInWhiteListW(processPathW) )
			{
				WdfRequestComplete(Request, STATUS_CANCELLED);

				//KdPrint(("Request from %s cancelled!\n", pImageName)); //working
				KdPrint(("Request from %wZ cancelled!\n", processPath));
				KdPrint(("-------------------------------------------------------------------------\n"));

				return;
			}
			

		}
		else
			KdPrint(("IRQL is not PASSIVE_LEVEL!\n"));

	}
	__except(EXCEPTION_EXECUTE_HANDLER)
	{
		//Something went wrong!
		status2 = GetExceptionCode();
		KdPrint(("Exception: %lx\n", status2));
	}


	//////////////////////////////////////////////////////////////////////////////////////////////////////
	/*
	//if (!isInWhiteList(pImageName))
	if (strcmp(pImageName, "Skype.exe"))
	{
		__try
		{
			WdfRequestComplete(Request, STATUS_CANCELLED);
			KdPrint(("Request from %s cancelled!\n", pImageName));
			KdPrint(("-------------------------------------------------------------------------\n"));
		}
		__except(EXCEPTION_EXECUTE_HANDLER)
		{
		}

		return;
	}
	*/
    
    if (!NT_SUCCESS(status)) {
        WdfRequestComplete(Request, status);
		KdPrint(("-------------------------------------------------------------------------\n"));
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
        FilterForwardRequestWithCompletionRoutine(Request, 
                                               WdfDeviceGetIoTarget(device));
#else   
        FilterForwardRequest(Request, WdfDeviceGetIoTarget(device));
#endif

    return;
}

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




