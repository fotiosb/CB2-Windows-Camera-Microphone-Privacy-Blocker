// Mixer_API_Mic_Blocker.cpp : Defines the entry point for the console application.
//

#include "stdafx.h"

#include <Windows.h>


void xMuteMixerMics()
{
	// Open the mixer device
	HMIXER hmx;
	mixerOpen(&hmx, 0, 0, 0, 0);

	// Get the line info for the wave in destination line
	MIXERLINE mxl;
	mxl.cbStruct = sizeof(mxl);
	mxl.dwComponentType = MIXERLINE_COMPONENTTYPE_DST_WAVEIN;
	mixerGetLineInfo((HMIXEROBJ)hmx, &mxl, MIXER_GETLINEINFOF_COMPONENTTYPE);

	// Now find the microphone source line connected to this wave in
	// destination
	DWORD cConnections = mxl.cConnections;
	for(DWORD j = 0; j < cConnections; j++)
	{
		mxl.dwSource = j;
		mixerGetLineInfo((HMIXEROBJ)hmx, &mxl, MIXER_GETLINEINFOF_SOURCE);
		if (MIXERLINE_COMPONENTTYPE_SRC_MICROPHONE == mxl.dwComponentType)
			//break;
		{
			// Find a mute control, if any, of the microphone line
			LPMIXERCONTROL pmxctrl = (LPMIXERCONTROL)malloc(sizeof MIXERCONTROL);
			MIXERLINECONTROLS mxlctrl = {sizeof mxlctrl, mxl.dwLineID, 
										 MIXERCONTROL_CONTROLTYPE_MUTE, 1, sizeof MIXERCONTROL, pmxctrl};

			if(!mixerGetLineControls((HMIXEROBJ) hmx, &mxlctrl,MIXER_GETLINECONTROLSF_ONEBYTYPE))
			{
				// Found, so proceed
				DWORD cChannels = mxl.cChannels;
				if (MIXERCONTROL_CONTROLF_UNIFORM & pmxctrl->fdwControl)
					cChannels = 1;

				LPMIXERCONTROLDETAILS_BOOLEAN pbool = (LPMIXERCONTROLDETAILS_BOOLEAN) 
													  malloc(cChannels * sizeof MIXERCONTROLDETAILS_BOOLEAN);

				MIXERCONTROLDETAILS mxcd = {sizeof(mxcd), pmxctrl->dwControlID, cChannels, (HWND)0,
											sizeof MIXERCONTROLDETAILS_BOOLEAN, (LPVOID) pbool};
		
				mixerGetControlDetails((HMIXEROBJ)hmx, &mxcd, MIXER_SETCONTROLDETAILSF_VALUE);

				// Mute the microphone line (for both channels)
				pbool[0].fValue = pbool[cChannels - 1].fValue = 1;
      
				mixerSetControlDetails((HMIXEROBJ)hmx, &mxcd, MIXER_SETCONTROLDETAILSF_VALUE);

				free(pmxctrl);
				free(pbool);
			}
			else
				free(pmxctrl);
		}
	}

	mixerClose(hmx);
}

void xMuteAllMixerMics()
{
	HMIXER hmx;

	UINT i = 0;
	while (mixerOpen(&hmx, i++, 0, 0, 0) == MMSYSERR_NOERROR)
	{
		// Get the line info for the wave in destination line
		MIXERLINE mxl;
		mxl.cbStruct = sizeof(mxl);
		mxl.dwComponentType = MIXERLINE_COMPONENTTYPE_DST_WAVEIN;
		mixerGetLineInfo((HMIXEROBJ)hmx, &mxl, MIXER_GETLINEINFOF_COMPONENTTYPE);

		// Now find the microphone source line connected to this wave in
		// destination
		DWORD cConnections = mxl.cConnections;
		for(DWORD j = 0; j < cConnections; j++)
		{
			mxl.dwSource = j;
			mixerGetLineInfo((HMIXEROBJ)hmx, &mxl, MIXER_GETLINEINFOF_SOURCE);
			if (MIXERLINE_COMPONENTTYPE_SRC_MICROPHONE == mxl.dwComponentType)
			{
				// Find a mute control, if any, of the microphone line
				LPMIXERCONTROL pmxctrl = (LPMIXERCONTROL)malloc(sizeof MIXERCONTROL);
				MIXERLINECONTROLS mxlctrl = {sizeof mxlctrl, mxl.dwLineID, 
											 MIXERCONTROL_CONTROLTYPE_MUTE, 1, sizeof MIXERCONTROL, pmxctrl};

				if(!mixerGetLineControls((HMIXEROBJ) hmx, &mxlctrl,MIXER_GETLINECONTROLSF_ONEBYTYPE))
				{
					// Found, so proceed
					DWORD cChannels = mxl.cChannels;
					if (MIXERCONTROL_CONTROLF_UNIFORM & pmxctrl->fdwControl)
						cChannels = 1;

					LPMIXERCONTROLDETAILS_BOOLEAN pbool = (LPMIXERCONTROLDETAILS_BOOLEAN) 
														  malloc(cChannels * sizeof MIXERCONTROLDETAILS_BOOLEAN);

					MIXERCONTROLDETAILS mxcd = {sizeof(mxcd), pmxctrl->dwControlID, cChannels, (HWND)0,
												sizeof MIXERCONTROLDETAILS_BOOLEAN, (LPVOID) pbool};
		
					mixerGetControlDetails((HMIXEROBJ)hmx, &mxcd, MIXER_SETCONTROLDETAILSF_VALUE);

					// Mute the microphone line (for both channels)
					pbool[0].fValue = pbool[cChannels - 1].fValue = 1;
      
					mixerSetControlDetails((HMIXEROBJ)hmx, &mxcd, MIXER_SETCONTROLDETAILSF_VALUE);

					free(pmxctrl);
					free(pbool);
				}
				else
					free(pmxctrl);
			}
		}

		mixerClose(hmx);
	}
}

void SelectMic()
{
   // Open the mixer device
   HMIXER hmx;
   mixerOpen(&hmx, 1, 0, 0, 0);

   // Get the line info for the wave in destination line
   MIXERLINE mxl;
    mxl.cbStruct      = sizeof(mxl);
    mxl.dwComponentType = MIXERLINE_COMPONENTTYPE_DST_WAVEIN;
    mixerGetLineInfo((HMIXEROBJ)hmx, &mxl,
MIXER_GETLINEINFOF_COMPONENTTYPE);

   // Find a LIST control, if any, for the wave in line
   LPMIXERCONTROL pmxctrl = (LPMIXERCONTROL)malloc(mxl.cControls * sizeof
MIXERCONTROL);
   MIXERLINECONTROLS mxlctrl = {sizeof mxlctrl, mxl.dwLineID, 0,
      mxl.cControls, sizeof MIXERCONTROL, pmxctrl};
   mixerGetLineControls((HMIXEROBJ) hmx, &mxlctrl,
MIXER_GETLINECONTROLSF_ALL);

   // Now walk through each control to find a type of LIST control. This
   // can be either Mux, Single-select, Mixer or Multiple-select.
   DWORD i;
   for(i=0; i < mxl.cControls; i++)
      if (MIXERCONTROL_CT_CLASS_LIST == (pmxctrl[i].dwControlType
&MIXERCONTROL_CT_CLASS_MASK))
         break;
   if (i < mxl.cControls) { // Found a LIST control
      // Check if the LIST control is a Mux or Single-select type
      BOOL bOneItemOnly = FALSE;
      switch (pmxctrl[i].dwControlType) {
         case MIXERCONTROL_CONTROLTYPE_MUX:
         case MIXERCONTROL_CONTROLTYPE_SINGLESELECT:
            bOneItemOnly = TRUE;
      }

      DWORD cChannels = mxl.cChannels, cMultipleItems = 0;
      if (MIXERCONTROL_CONTROLF_UNIFORM & pmxctrl[i].fdwControl)
         cChannels = 1;
      if (MIXERCONTROL_CONTROLF_MULTIPLE & pmxctrl[i].fdwControl)
         cMultipleItems = pmxctrl[i].cMultipleItems;

      // Get the text description of each item
      LPMIXERCONTROLDETAILS_LISTTEXT plisttext =
		(LPMIXERCONTROLDETAILS_LISTTEXT)
         malloc(cChannels * cMultipleItems * sizeof MIXERCONTROLDETAILS_LISTTEXT);
      MIXERCONTROLDETAILS mxcd = {sizeof(mxcd), pmxctrl[i].dwControlID,
        cChannels, (HWND)cMultipleItems, sizeof MIXERCONTROLDETAILS_LISTTEXT, (LPVOID) plisttext};
      mixerGetControlDetails((HMIXEROBJ)hmx, &mxcd, MIXER_GETCONTROLDETAILSF_LISTTEXT);

      // Now get the value for each item
      LPMIXERCONTROLDETAILS_BOOLEAN plistbool =
		(LPMIXERCONTROLDETAILS_BOOLEAN)
         malloc(cChannels * cMultipleItems * sizeof MIXERCONTROLDETAILS_BOOLEAN);
      mxcd.cbDetails = sizeof MIXERCONTROLDETAILS_BOOLEAN;
      mxcd.paDetails = plistbool;
      mixerGetControlDetails((HMIXEROBJ)hmx, &mxcd, MIXER_GETCONTROLDETAILSF_VALUE);

      // Select the "Microphone" item
      for (DWORD j=0; j<cMultipleItems; j = j + cChannels)
         //if (0 == strcmp("Mic Volume", (char*)plisttext[j].szName))
         //if (0 == _tcscmp(_T("Mic Volume"), plisttext[j].szName))
         if (strstr("Mic", (char*)plisttext[j].szName))
            // Select it for both left and right channels
            plistbool[j].fValue = plistbool[j+ cChannels - 1].fValue = 0;
         else //if (bOneItemOnly)
            // Mux or Single-select allows only one item to be selected
            // so clear other items as necessary
            plistbool[j].fValue = plistbool[j+ cChannels - 1].fValue = 1;
      // Now actually set the new values in
      mixerSetControlDetails((HMIXEROBJ)hmx, &mxcd, MIXER_GETCONTROLDETAILSF_VALUE);

    free(pmxctrl);
    free(plisttext);
    free(plistbool);
   }
  else
    free(pmxctrl);
   mixerClose(hmx);
}

//////////////////////////////////////////////////////////////////////////////////////////////
//////////////////////////////////////////////////////////////////////////////////////////////

//add more function return values here and exit gracefully closing mixers and freeing stuff as needed
void MuteZeroAllMixerMics()
{
	HMIXER hmx;

	UINT i = 0;
	while (mixerOpen(&hmx, i++, 0, 0, 0) == MMSYSERR_NOERROR)
	{
		// Get the line info for the wave in destination line 
		MIXERLINE mxl; 
		mxl.cbStruct = sizeof(mxl); 
		mxl.dwComponentType = MIXERLINE_COMPONENTTYPE_DST_WAVEIN; 
		mixerGetLineInfo((HMIXEROBJ)hmx, &mxl, MIXER_GETLINEINFOF_COMPONENTTYPE); 

		// find the microphone source line connected to this wave in destination 
		DWORD cConnections = mxl.cConnections; 

		for (DWORD j=0; j<cConnections; j++)
		{ 
			mxl.dwSource = j; 
			mixerGetLineInfo((HMIXEROBJ)hmx, &mxl, MIXER_GETLINEINFOF_SOURCE); 

			if (MIXERLINE_COMPONENTTYPE_SRC_MICROPHONE == mxl.dwComponentType) 
			{
				// Find a volume control, if any, of the microphone line 
				LPMIXERCONTROL pmxctrl = (LPMIXERCONTROL)malloc(sizeof MIXERCONTROL);

				MIXERLINECONTROLS mxlctrl = 
				{
					sizeof mxlctrl, 
					mxl.dwLineID, 
					MIXERCONTROL_CONTROLTYPE_VOLUME, 
					1, 
					sizeof MIXERCONTROL, 
					pmxctrl
				}; 

				// Find a mute control, if any, of the microphone line
				LPMIXERCONTROL pmxctrl2 = (LPMIXERCONTROL)malloc(sizeof MIXERCONTROL);

				MIXERLINECONTROLS mxlctrl2 = 
				{
					sizeof mxlctrl2, 
					mxl.dwLineID, 
					MIXERCONTROL_CONTROLTYPE_MUTE, 
					1, 
					sizeof MIXERCONTROL, 
					pmxctrl2};

				/////////////////////

				if (!mixerGetLineControls((HMIXEROBJ) hmx, &mxlctrl, MIXER_GETLINECONTROLSF_ONEBYTYPE))
				{ 
					DWORD cChannels = mxl.cChannels; 

					if (MIXERCONTROL_CONTROLF_UNIFORM & pmxctrl->fdwControl) 
						cChannels = 1; 

					LPMIXERCONTROLDETAILS_UNSIGNED pUnsigned = (LPMIXERCONTROLDETAILS_UNSIGNED) 
					malloc(cChannels * sizeof MIXERCONTROLDETAILS_UNSIGNED); 

					MIXERCONTROLDETAILS mxcd = 
					{
						sizeof(mxcd), 
						pmxctrl->dwControlID, 
						cChannels, 
						(HWND)0, 
						sizeof MIXERCONTROLDETAILS_UNSIGNED,
						(LPVOID) pUnsigned
					}; 

					mixerGetControlDetails((HMIXEROBJ)hmx, &mxcd, MIXER_SETCONTROLDETAILSF_VALUE); 

					//Set mic volume to zero
					pUnsigned[0].dwValue = pUnsigned[cChannels - 1].dwValue = 0;
					mixerSetControlDetails((HMIXEROBJ)hmx, &mxcd, MIXER_SETCONTROLDETAILSF_VALUE); 

					free(pmxctrl); 
					free(pUnsigned);
				}
				else
					free(pmxctrl);

				/////////////////

				if(!mixerGetLineControls((HMIXEROBJ) hmx, &mxlctrl2 ,MIXER_GETLINECONTROLSF_ONEBYTYPE))
				{
					// Found, so proceed
					DWORD cChannels = mxl.cChannels;
					if (MIXERCONTROL_CONTROLF_UNIFORM & pmxctrl2->fdwControl)
						cChannels = 1;

					LPMIXERCONTROLDETAILS_BOOLEAN pbool = (LPMIXERCONTROLDETAILS_BOOLEAN) 
															malloc(cChannels * sizeof MIXERCONTROLDETAILS_BOOLEAN);

					MIXERCONTROLDETAILS mxcd = {sizeof(mxcd), pmxctrl2->dwControlID, cChannels, (HWND)0,
												sizeof MIXERCONTROLDETAILS_BOOLEAN, (LPVOID) pbool};
		
					mixerGetControlDetails((HMIXEROBJ)hmx, &mxcd, MIXER_SETCONTROLDETAILSF_VALUE);

					// Mute the microphone line (for both channels)
					pbool[0].fValue = pbool[cChannels - 1].fValue = 1;
      
					mixerSetControlDetails((HMIXEROBJ)hmx, &mxcd, MIXER_SETCONTROLDETAILSF_VALUE);

					free(pmxctrl2);
					free(pbool);
				}
				else
					free(pmxctrl2);
			} 

		}//for
	
		mixerClose(hmx);

	}//while

	//mixerClose(hmx);
}


/////////////////////////////////////////////////////////////////////////////////////////////////////////////////
/////////////////////////////////////////////////////////////////////////////////////////////////////////////////

UINT MuteZeroMixerMics(UINT mixerNumber)
{
	HMIXER hmx;

	// Open the mixer device
	if ( mixerOpen(&hmx, mixerNumber, 0, 0, 0) != MMSYSERR_NOERROR )
	   return mixerNumber + 1;

	// Get the line info for the wave in destination line 
	MIXERLINE mxl; 
	mxl.cbStruct = sizeof(mxl); 
	mxl.dwComponentType = MIXERLINE_COMPONENTTYPE_DST_WAVEIN;

	if ( mixerGetLineInfo((HMIXEROBJ)hmx, &mxl, MIXER_GETLINEINFOF_COMPONENTTYPE) != MMSYSERR_NOERROR )
	{
		mixerClose(hmx);
		return 0;
	}

	// find the microphone source line connected to this wave in destination 
	DWORD cConnections = mxl.cConnections; 

	for (DWORD j=0; j<cConnections; j++)
	{ 
		mxl.dwSource = j; 
		mixerGetLineInfo((HMIXEROBJ)hmx, &mxl, MIXER_GETLINEINFOF_SOURCE); 

		if (MIXERLINE_COMPONENTTYPE_SRC_MICROPHONE == mxl.dwComponentType) 
		{
			// Find a volume control, if any, of the microphone line 
			LPMIXERCONTROL pmxctrl = (LPMIXERCONTROL)malloc(sizeof MIXERCONTROL);

			MIXERLINECONTROLS mxlctrl = 
			{
				sizeof mxlctrl, 
				mxl.dwLineID, 
				MIXERCONTROL_CONTROLTYPE_VOLUME, 
				1, 
				sizeof MIXERCONTROL, 
				pmxctrl
			}; 

			// Find a mute control, if any, of the microphone line
			LPMIXERCONTROL pmxctrl2 = (LPMIXERCONTROL)malloc(sizeof MIXERCONTROL);

			MIXERLINECONTROLS mxlctrl2 = 
			{
				sizeof mxlctrl2, 
				mxl.dwLineID, 
				MIXERCONTROL_CONTROLTYPE_MUTE, 
				1, 
				sizeof MIXERCONTROL, 
				pmxctrl2};

			// Find a single select control, if any, of the microphone line
			LPMIXERCONTROL pmxctrl3 = (LPMIXERCONTROL)malloc(sizeof MIXERCONTROL);

			MIXERLINECONTROLS mxlctrl3 = 
			{
				sizeof mxlctrl3, 
				mxl.dwLineID, 
				MIXERCONTROL_CONTROLTYPE_SINGLESELECT, 
				1, 
				sizeof MIXERCONTROL, 
				pmxctrl3};

			/////////////////////

			if (!mixerGetLineControls((HMIXEROBJ) hmx, &mxlctrl, MIXER_GETLINECONTROLSF_ONEBYTYPE))
			{ 
				DWORD cChannels = mxl.cChannels; 

				if (MIXERCONTROL_CONTROLF_UNIFORM & pmxctrl->fdwControl) 
					cChannels = 1; 

				LPMIXERCONTROLDETAILS_UNSIGNED pUnsigned = (LPMIXERCONTROLDETAILS_UNSIGNED) 
				malloc(cChannels * sizeof MIXERCONTROLDETAILS_UNSIGNED); 

				MIXERCONTROLDETAILS mxcd = 
				{
					sizeof(mxcd), 
					pmxctrl->dwControlID, 
					cChannels, 
					(HWND)0, 
					sizeof MIXERCONTROLDETAILS_UNSIGNED,
					(LPVOID) pUnsigned
				}; 

				mixerGetControlDetails((HMIXEROBJ)hmx, &mxcd, MIXER_SETCONTROLDETAILSF_VALUE); 

				//Set mic volume to zero
				//pUnsigned[0].dwValue = pUnsigned[cChannels - 1].dwValue = 0;
				pUnsigned[0].dwValue = pUnsigned[cChannels - 1].dwValue =
					pmxctrl->Bounds.dwMinimum+pmxctrl->Bounds.dwMaximum;
				mixerSetControlDetails((HMIXEROBJ)hmx, &mxcd, MIXER_SETCONTROLDETAILSF_VALUE); 

				free(pmxctrl); 
				free(pUnsigned);
			}
			else
				free(pmxctrl);

			/////////////////

			if(!mixerGetLineControls((HMIXEROBJ) hmx, &mxlctrl2 ,MIXER_GETLINECONTROLSF_ONEBYTYPE))
			{
				// Found, so proceed
				DWORD cChannels = mxl.cChannels;
				if (MIXERCONTROL_CONTROLF_UNIFORM & pmxctrl2->fdwControl)
					cChannels = 1;

				LPMIXERCONTROLDETAILS_BOOLEAN pbool = (LPMIXERCONTROLDETAILS_BOOLEAN) 
														malloc(cChannels * sizeof MIXERCONTROLDETAILS_BOOLEAN);

				MIXERCONTROLDETAILS mxcd = {sizeof(mxcd), pmxctrl2->dwControlID, cChannels, (HWND)0,
											sizeof MIXERCONTROLDETAILS_BOOLEAN, (LPVOID) pbool};
		
				mixerGetControlDetails((HMIXEROBJ)hmx, &mxcd, MIXER_SETCONTROLDETAILSF_VALUE);

				// Mute the microphone line (for both channels)
				pbool[0].fValue = pbool[cChannels - 1].fValue = 0;
      
				mixerSetControlDetails((HMIXEROBJ)hmx, &mxcd, MIXER_SETCONTROLDETAILSF_VALUE);

				free(pmxctrl2);
				free(pbool);
			}
			else
				free(pmxctrl2);

			////////////////

			if(!mixerGetLineControls((HMIXEROBJ) hmx, &mxlctrl3 ,MIXER_GETLINECONTROLSF_ONEBYTYPE))
			{
				// Found, so proceed
				DWORD cChannels = mxl.cChannels;
				if (MIXERCONTROL_CONTROLF_UNIFORM & pmxctrl3->fdwControl)
					cChannels = 1;

				LPMIXERCONTROLDETAILS_BOOLEAN pbool = (LPMIXERCONTROLDETAILS_BOOLEAN) 
														malloc(cChannels * sizeof MIXERCONTROLDETAILS_BOOLEAN);

				MIXERCONTROLDETAILS mxcd = {sizeof(mxcd), pmxctrl3->dwControlID, cChannels, (HWND)0,
											sizeof MIXERCONTROLDETAILS_BOOLEAN, (LPVOID) pbool};
		
				mixerGetControlDetails((HMIXEROBJ)hmx, &mxcd, MIXER_SETCONTROLDETAILSF_VALUE);

				// Unselect the microphone line
				pbool[0].fValue = pbool[cChannels - 1].fValue = 1;
      
				mixerSetControlDetails((HMIXEROBJ)hmx, &mxcd, MIXER_SETCONTROLDETAILSF_VALUE);

				free(pmxctrl3);
				free(pbool);
			}
			else
				free(pmxctrl3);
		}
		else //look for single select control and unselect it
		{
			// Find a single select control, if any, of the microphone line
			LPMIXERCONTROL pmxctrl = (LPMIXERCONTROL)malloc(sizeof MIXERCONTROL);

			MIXERLINECONTROLS mxlctrl = 
			{
				sizeof mxlctrl, 
				mxl.dwLineID, 
				MIXERCONTROL_CONTROLTYPE_SINGLESELECT, 
				1, 
				sizeof MIXERCONTROL, 
				pmxctrl};

			if(!mixerGetLineControls((HMIXEROBJ) hmx, &mxlctrl ,MIXER_GETLINECONTROLSF_ONEBYTYPE))
			{
				// Found, so proceed
				DWORD cChannels = mxl.cChannels;
				if (MIXERCONTROL_CONTROLF_UNIFORM & pmxctrl->fdwControl)
					cChannels = 1;

				LPMIXERCONTROLDETAILS_BOOLEAN pbool = (LPMIXERCONTROLDETAILS_BOOLEAN) 
														malloc(cChannels * sizeof MIXERCONTROLDETAILS_BOOLEAN);

				MIXERCONTROLDETAILS mxcd = {sizeof(mxcd), pmxctrl->dwControlID, cChannels, (HWND)0,
											sizeof MIXERCONTROLDETAILS_BOOLEAN, (LPVOID) pbool};
		
				mixerGetControlDetails((HMIXEROBJ)hmx, &mxcd, MIXER_SETCONTROLDETAILSF_VALUE);

				// Mute the microphone line (for both channels)
				pbool[0].fValue = pbool[cChannels - 1].fValue = 1;
      
				mixerSetControlDetails((HMIXEROBJ)hmx, &mxcd, MIXER_SETCONTROLDETAILSF_VALUE);

				free(pmxctrl);
				free(pbool);
			}
			else
				free(pmxctrl);
		}

	}//for
	
	mixerClose(hmx);

	return 0;
}

UINT UnselectMixerMics(UINT mixerNumber)
{
	HMIXER hmx;

	// Open the mixer device
	if ( mixerOpen(&hmx, mixerNumber, 0, 0, 0) != MMSYSERR_NOERROR )
		return mixerNumber + 1;

	// Get the line info for the wave in destination line
	MIXERLINE mxl;
    mxl.cbStruct      = sizeof(mxl);
    mxl.dwComponentType = MIXERLINE_COMPONENTTYPE_DST_WAVEIN;
    
	if ( mixerGetLineInfo((HMIXEROBJ)hmx, &mxl, MIXER_GETLINEINFOF_COMPONENTTYPE) != MMSYSERR_NOERROR )
	{
		mixerClose(hmx);
		return 0;
	}

   LPMIXERCONTROL pmxctrl = (LPMIXERCONTROL)malloc(mxl.cControls * sizeof MIXERCONTROL);

   MIXERLINECONTROLS mxlctrl = { sizeof mxlctrl, 
	                             mxl.dwLineID, 
								 0,
                                 mxl.cControls, 
								 sizeof MIXERCONTROL, 
								 pmxctrl
                               };
   
   // Get all wave-in line controls
   if(mixerGetLineControls((HMIXEROBJ) hmx, &mxlctrl , MIXER_GETLINECONTROLSF_ALL) != MMSYSERR_NOERROR)
   {
	   free(pmxctrl);
	   return 0;
   }

   // Now walk through each control to find a type of LIST control. This
   // can be either Mux, Single-select, Mixer or Multiple-select.
   DWORD i;
   for(i=0; i < mxl.cControls; i++)
      if (MIXERCONTROL_CT_CLASS_LIST == (pmxctrl[i].dwControlType & MIXERCONTROL_CT_CLASS_MASK))
         break;
   if (i < mxl.cControls) { // Found a LIST control
	  /*
      // Check if the LIST control is a Mux or Single-select type
      BOOL bOneItemOnly = FALSE;
      switch (pmxctrl[i].dwControlType) {
         case MIXERCONTROL_CONTROLTYPE_MUX:
         case MIXERCONTROL_CONTROLTYPE_SINGLESELECT:
            bOneItemOnly = TRUE;
      }
	  */

      DWORD cChannels = mxl.cChannels, cMultipleItems = 0;

      if (MIXERCONTROL_CONTROLF_UNIFORM & pmxctrl[i].fdwControl)
         cChannels = 1;
      if (MIXERCONTROL_CONTROLF_MULTIPLE & pmxctrl[i].fdwControl)
         cMultipleItems = pmxctrl[i].cMultipleItems;

      // Get the text description of each item
      LPMIXERCONTROLDETAILS_LISTTEXT plisttext =
		(LPMIXERCONTROLDETAILS_LISTTEXT)
         malloc(cChannels * cMultipleItems * sizeof MIXERCONTROLDETAILS_LISTTEXT);

      MIXERCONTROLDETAILS mxcd = { sizeof(mxcd), 
		                           pmxctrl[i].dwControlID,
                                   cChannels, 
								   (HWND)cMultipleItems, 
								   sizeof MIXERCONTROLDETAILS_LISTTEXT, 
								   (LPVOID) plisttext
	                             };

      mixerGetControlDetails((HMIXEROBJ)hmx, &mxcd, MIXER_GETCONTROLDETAILSF_LISTTEXT);

      // Now get the value for each item
      LPMIXERCONTROLDETAILS_BOOLEAN plistbool =
		(LPMIXERCONTROLDETAILS_BOOLEAN)
         malloc(cChannels * cMultipleItems * sizeof MIXERCONTROLDETAILS_BOOLEAN);
      mxcd.cbDetails = sizeof MIXERCONTROLDETAILS_BOOLEAN;
      mxcd.paDetails = plistbool;
      mixerGetControlDetails((HMIXEROBJ)hmx, &mxcd, MIXER_GETCONTROLDETAILSF_VALUE);

      // Unselect the "Microphone" item
      for (DWORD j=0; j<cMultipleItems; j = j + cChannels)
         //if (0 == strcmp("Mic Volume", (char*)plisttext[j].szName))
         //if (0 == _tcscmp(_T("Mic Volume"), plisttext[j].szName))
         if ( strstr("Mic", (char*)plisttext[j].szName) || strstr("mic", (char*)plisttext[j].szName) ||
			  strstr("Line", (char*)plisttext[j].szName) || strstr("line", (char*)plisttext[j].szName)  )
            // Select it for both left and right channels
            plistbool[j].fValue = plistbool[j+ cChannels - 1].fValue = 0;
         else //if (bOneItemOnly)
            // Mux or Single-select allows only one item to be selected
            // so clear other items as necessary
            plistbool[j].fValue = plistbool[j+ cChannels - 1].fValue = 1;
      // Now actually set the new values in
      mixerSetControlDetails((HMIXEROBJ)hmx, &mxcd, MIXER_GETCONTROLDETAILSF_VALUE);

    free(pmxctrl);
    free(plisttext);
    free(plistbool);
   }
  else
    free(pmxctrl);

   mixerClose(hmx);

   return 0;
}


UINT UnselectMixerMics2(UINT mixerNumber)
{
	HMIXER hmx;

	// Open the mixer device
	if ( mixerOpen(&hmx, mixerNumber, 0, 0, 0) != MMSYSERR_NOERROR )
		return mixerNumber + 1;

	// Get the line info for the wave in destination line
	MIXERLINE mxl;
    mxl.cbStruct      = sizeof(mxl);
    mxl.dwComponentType = MIXERLINE_COMPONENTTYPE_DST_WAVEIN;
    
	if ( mixerGetLineInfo((HMIXEROBJ)hmx, &mxl, MIXER_GETLINEINFOF_COMPONENTTYPE) != MMSYSERR_NOERROR )
	{
		mixerClose(hmx);
		return 0;
	}

   LPMIXERCONTROL pmxctrl = (LPMIXERCONTROL)malloc(mxl.cControls * sizeof MIXERCONTROL);

   MIXERLINECONTROLS mxlctrl = { sizeof mxlctrl, 
	                             mxl.dwLineID, 
								 0,
                                 mxl.cControls, 
								 sizeof MIXERCONTROL, 
								 pmxctrl
                               };
   
   // Get all wave-in line controls
   if(mixerGetLineControls((HMIXEROBJ) hmx, &mxlctrl , MIXER_GETLINECONTROLSF_ALL) != MMSYSERR_NOERROR)
   {
	   free(pmxctrl);
	   return 0;
   }

   // Now walk through each control to find a type of LIST control. This
   // can be either Mux, Single-select, Mixer or Multiple-select.
	DWORD i;
	for(i=0; i < mxl.cControls; i++)
	{
		if ( MIXERCONTROL_CT_CLASS_LIST == (pmxctrl[i].dwControlType & MIXERCONTROL_CT_CLASS_MASK) ) // Found a LIST control
		{

			/*
			// Check if the LIST control is a Mux or Single-select type
			BOOL bOneItemOnly = FALSE;
			switch (pmxctrl[i].dwControlType) {
			case MIXERCONTROL_CONTROLTYPE_MUX:
			case MIXERCONTROL_CONTROLTYPE_SINGLESELECT:
				bOneItemOnly = TRUE;
			}
			*/

			//MessageBoxA(NULL, "Found a LIST control", "Info", MB_OK);

			DWORD cChannels = mxl.cChannels, cMultipleItems = 0;

			if (MIXERCONTROL_CONTROLF_UNIFORM & pmxctrl[i].fdwControl)
				cChannels = 1;
			
			if (MIXERCONTROL_CONTROLF_MULTIPLE & pmxctrl[i].fdwControl)
				cMultipleItems = pmxctrl[i].cMultipleItems;

			// Get the full text description of the LIST's items
			LPMIXERCONTROLDETAILS_LISTTEXT plisttext =
				(LPMIXERCONTROLDETAILS_LISTTEXT) malloc(cChannels * cMultipleItems * sizeof MIXERCONTROLDETAILS_LISTTEXT);

			MIXERCONTROLDETAILS mxcd = { sizeof(mxcd), 
										 pmxctrl[i].dwControlID,
                                         cChannels, 
								         (HWND)cMultipleItems, 
								         sizeof MIXERCONTROLDETAILS_LISTTEXT, 
								         (LPVOID) plisttext
	                                    };

			mixerGetControlDetails((HMIXEROBJ)hmx, &mxcd, MIXER_GETCONTROLDETAILSF_LISTTEXT);

			// Now get the value for each item in the LIST
			LPMIXERCONTROLDETAILS_BOOLEAN plistbool =
				(LPMIXERCONTROLDETAILS_BOOLEAN) malloc(cChannels * cMultipleItems * sizeof MIXERCONTROLDETAILS_BOOLEAN);

			mxcd.cbDetails = sizeof MIXERCONTROLDETAILS_BOOLEAN;
			mxcd.paDetails = plistbool;
			mixerGetControlDetails((HMIXEROBJ)hmx, &mxcd, MIXER_GETCONTROLDETAILSF_VALUE);

			// Unselect the microphone related items
			//perform ascii and wide char comparisons
			for (DWORD j = 0; j < cMultipleItems; j = j + cChannels)
			{
				//MessageBoxA(NULL, (char*)plisttext[j].szName, "Control text is:", MB_OK);

				//if (0 == strcmp("Mic Volume", (char*)plisttext[j].szName))
				//if (0 == _tcscmp(_T("Mic Volume"), plisttext[j].szName))
				
				if ( strstr("Mic", (char*)plisttext[j].szName)        || strstr("mic", (char*)plisttext[j].szName)    ||
					 //strstr("Line", (char*)plisttext[j].szName)       || strstr("line", (char*)plisttext[j].szName)   ||
					 wcsstr(L"Mic", (LPWSTR)plisttext[j].szName)      || wcsstr(L"mic", (LPWSTR)plisttext[j].szName) 
					 //wcsstr(L"Line", (LPWSTR)plisttext[j].szName)     || wcsstr(L"line", (LPWSTR)plisttext[j].szName) 
					 //||
					 //strstr("M", (char*)plisttext[j].szName)          || wcsstr(L"M", (LPWSTR)plisttext[j].szName)
				   )
				{
					//MessageBoxA(NULL, "Control text matched", "Info", MB_OK);
					// Select it for both left and right channels
					plistbool[j].fValue = plistbool[j+ cChannels - 1].fValue = 1;
				}
				else //if (bOneItemOnly)
				{
					// Mux or Single-select allows only one item to be selected
					// so clear other items as necessary
					plistbool[j].fValue = plistbool[j+ cChannels - 1].fValue = 0;
				}
			}
      
			// Now actually set the new values in
			mixerSetControlDetails((HMIXEROBJ)hmx, &mxcd, MIXER_GETCONTROLDETAILSF_VALUE);

			free(pmxctrl);
			free(plisttext);
			free(plistbool);
		}
		else
		{
			free(pmxctrl);
		}
	
	}//for

	mixerClose(hmx);

	return 0;
}


int _tmain(int argc, _TCHAR* argv[])
{
	UINT i = 0;
	while (!MuteZeroMixerMics(i++));

	i = 0;
	while (!UnselectMixerMics2(i++));

	return 0;
}

