/*
 * Daignostic.c
 *
 *  Created on: Feb 4, 2025
 *      Author: Ankit
 */


#include"main.h"
#include"SdCard.h"
#include"fatfs.h"
#include"time.h"
#include"Daignostic.h"
#include"Gsm.h"


volatile uint16_t MSDTimer = 0, DSecTimer = 0;
uint8_t FTPcmd = 1;     // For Diagnostic file upload Function
uint8_t HTTPScmd = 1;     // For Diagnostic file upload Function
uint8_t FirmFTPCmd = 1;


extern RTC_HandleTypeDef hrtc;
RTC_DateTypeDef N_Date, R_Date; RTC_TimeTypeDef N_Time, R_Time;
char DiagFileName[32] = {0};
uint8_t FileName[32] = {0};
uint8_t ChN_LastState = 0, Ch1_LastState = 0, Ch2_LastState = 0,FirmStatus = 0, DiagStatus = 0;
uint8_t DaigWData[DIAG_BUFF_COUNT][DIAG_BUFF_LEN] = {0};
uint16_t DiagnosRetryInterval = 0;


/****************************************************************************************************************************************/
/***************************************************** Get Real Time Date ***************************************************************/
/****************************************************************************************************************************************/
uint8_t Get_Real_TimeDate(void)
{
	if ((R_Date.Date != N_Date.Date) || (R_Date.Month != N_Date.Month) || (R_Date.Year != N_Date.Year))
	{ R_Date = N_Date; }
	if ((R_Time.Hours != N_Time.Hours) || (R_Time.Minutes != N_Time.Minutes) || (R_Time.Seconds != N_Time.Seconds))
	{ R_Time = N_Time; }
	return 0;
}

/****************************************************************************************************************************************/
/************************************************** Init Diagnostics File *************************************************************/
/****************************************************************************************************************************************/
void InitDiagnosticsFile(void)
{
	Get_Real_TimeDate();
	/*-------------------------------------------------------------------------------------------------------*/
	if (R_Date.Date != 0)
	{
		char filename[8] = {0};

	    /*-------------------------------------------------------------------------------------------------------*/
	    if (strstr(DiagFileName,filename) == 0)
	    {
			sprintf(DiagFileName,"Z%u%u%u.TXT", R_Date.Date, R_Date.Month, R_Date.Year);
			CreateFile(DiagFileName);
			//printf("<---- New File name is = %s ---->\n",DiagFileName);
	    }
	    /*-------------------------------------------------------------------------------------------------------*/
	    else if (strstr(DiagFileName,filename) != 0)
	    {
	    	//printf("<---- File name %s ---->\n",DiagFileName);
		}
	}
	/*-------------------------------------------------------------------------------------------------------*/
}

/****************************************************************************************************************************************/
/***************************************************** Diagnostics Task *****************************************************************/
/****************************************************************************************************************************************/
void DiagnosTask(void)
{
	if(SDinitflag == SET)
	{
//		UpdateDiagFile();        // Update Data in Log File
		DiagFileUploadTask();    // Upload Diagnostics File If Requested
		Get_Real_TimeDate();     // Update Real Time
	}
}

/****************************************************************************************************************************************/
/************************************************** Update Diagnostics File *************************************************************/
/****************************************************************************************************************************************/
void UpdateDiagFile(void)
{
	char diagbuff[64] = {0};

	/*-------------------------------------------------------------------------------------------------------*/
//	if (R_Date.Date != 0)
//	{
//		char filename[8] = {0};
//	    sprintf(filename,"%ud%u%u", R_Date.Date, R_Date.Month, R_Date.Year);
//	    /*-------------------------------------------------------------------------------------------------------*/
//	    if (strstr(DiagFileName,filename) == 0)
//	    {
//			sprintf(DiagFileName,"Z%u%u%u.TXT", R_Date.Date, R_Date.Month, R_Date.Year);
//			CreateFile(DiagFileName);
////			printf("<---- No File name ---->\n");
////			printf("<---- New File name is = %s ---->\n",DiagFileName);
//	    }
//	    /*-------------------------------------------------------------------------------------------------------*/
//	    else if (strstr(DiagFileName,filename) != 0)
//	    {
//	    	//printf("<---- File name %s ---->\n",DiagFileName);
//		}
//	}
	/*-------------------------------------------------------------------------------------------------------*/
	for(uint8_t i = 0;i < DIAG_BUFF_COUNT;i++)
	{
		if(DaigWData[i][0] != 0)
		{
			Update_File(DiagFileName,(char *)DaigWData[i]);
			memset(DaigWData[i],0,sizeof(DaigWData[i]));
		}
	}
	/*-------------------------------------------------------------------------------------------------------*/
	if (ChN_LastState != ChrgNState.chargerstate)
	{
		if (PrimWebSock.Connid == 0)
		{
			sprintf((char *)diagbuff,"CH_N %s",GetStatusStr(ChrgNState.chargerstate,PrimWebSock.OcppPrt));
			UpdateLogInSDCard((char *)diagbuff);
		}
		else {
			sprintf((char *)diagbuff,"CH_N %s",GetStatusStr(ChrgNState.chargerstate,SecWebSock.OcppPrt));
			UpdateLogInSDCard((char *)diagbuff);
		}


		ChN_LastState = ChrgNState.chargerstate;
	}
	/*-------------------------------------------------------------------------------------------------------*/
	else if (Ch1_LastState != Chrg1State.chargerstate)
	{
		sprintf((char *)diagbuff,"CH_1 %s",GetStatusStr(Chrg1State.chargerstate,PrimWebSock.OcppPrt));
		UpdateLogInSDCard((char *)diagbuff);

		Ch1_LastState = Chrg1State.chargerstate;
	}
	/*-------------------------------------------------------------------------------------------------------*/
	else if (Ch2_LastState != Chrg2State.chargerstate)
	{
		sprintf((char *)diagbuff,"CH_2 %s",GetStatusStr(Chrg2State.chargerstate,PrimWebSock.OcppPrt));
		UpdateLogInSDCard((char *)diagbuff);

		Ch2_LastState = Chrg2State.chargerstate;
	}
	/*-------------------------------------------------------------------------------------------------------*/
	else if (FirmStatus != ChrgNState.FirmwareState)
	{
		sprintf((char *)diagbuff,"CH_2 %s",GetStatusStr(ChrgNState.FirmwareState,PrimWebSock.OcppPrt));
		UpdateLogInSDCard((char *)diagbuff);

		FirmStatus = ChrgNState.FirmwareState;
	}
	/*-------------------------------------------------------------------------------------------------------*/
//	else if (DiagStatus != ChrgNState.DiagnosState)
//	{
//		sprintf((char *)diagbuff,"CH_2 %s",GetStatusStr(ChrgNState.DiagnosState));
//		UpdateLogInSDCard((char *)diagbuff);
//
//		DiagStatus = ChrgNState.DiagnosState;
//	}
}

/****************************************************************************************************************************************/
/*********************************************** Diagnostics File Upload Task ***********************************************************/
/****************************************************************************************************************************************/
void DiagFileUploadTask(void)
{
	switch(GetDiagnostics.urltype)
	{
	case FTP:
		//DiagnFileFTPUpload();      /*Upload Diagnostics File via FTP*/
		FTP_Diag_File_Upload();
		break;
	case HTTPS:
		UploadDiagHTTPSFile();     /*Upload Diagnostics File via HTTPS*/
		break;
	default :
		break;
	}
}

/****************************************************************************************************************************************/
/*********************************************** Diagnostics File FTP Upload Set Root ************************************************************/
/****************************************************************************************************************************************/
void FTP_Diag_File_Upload(void)
{
	switch(FTPcmd)
	{
	case 1:
		/*---------------------------------------------------------------------------------------------------------*/
		if ((GetDiagnostics.retries < 10) && (GetDiagnostics.retries > 0))
		{
			if ((ChrgNState.DiagnosLastState == D_Uploading)&&(ChrgNStateSecSer.DiagnosLastState == D_Uploading))
			{ FTPcmd++; }
		}
		/*---------------------------------------------------------------------------------------------------------*/
		break;
	case 2:
		/*---------------------------------------------------------------------------------------------------------*/
		if(ChrgNState.DiagnosLastState == D_Uploading)     /*Open FTP Connection*/
		{
			if (UploadDiagFileToFTPServer(GetDiagnostics.location))
			{
				FTPcmd = 1;
				GetDiagnostics.retries = 0;
				GetDiagnostics.retryInterval = 0;
				ChrgNState.DiagnosState = D_Uploaded;
				ChrgNStateSecSer.DiagnosState = D_Uploaded;

				ClearDiagFile(LogsFile);                      // Clear FTP file
				CreateFile(LogsFile);
			}
			else
			{
				FTPcmd = 4;
				DiagnosRetryInterval = GetDiagnostics.retryInterval;
				ChrgNState.DiagnosState = D_UploadFailed;
				ChrgNStateSecSer.DiagnosState = D_UploadFailed;
				ChrgNStateSecSer.DiagnosState = D_UploadFailed;
			}
//			if (OpenFTPConnection(GetDiagnostics.location,2)) {  FTPcmd++; }
//			else  {
//				FTPcmd = 4;
//				DiagnosRetryInterval = GetDiagnostics.retryInterval;
//				ChrgNState.DiagnosState = D_UploadFailed;
//			}
		}
		/*---------------------------------------------------------------------------------------------------------*/
		break;
	case 3:
		/*---------------------------------------------------------------------------------------------------------*/
		if (ReadDiagnosticsFileNUpload())
		{
			printf("<--------- Uploaded Successfully \n");
			FTPcmd = 1;
			GetDiagnostics.retries = 0;
			GetDiagnostics.retryInterval = 0;
			ChrgNState.DiagnosState = D_Uploaded;
			ChrgNStateSecSer.DiagnosState = D_Uploaded;

			//			ClearDiagFile(DiagFileName);                      // Clear FTP file
			//			CreateFile(DiagFileName);
		}
		else
		{
			printf("<--------- Uploaded Unsuccessfully \n");
			FTPcmd++;
			DiagnosRetryInterval = GetDiagnostics.retryInterval;
			ChrgNState.DiagnosState = D_UploadFailed;
			ChrgNStateSecSer.DiagnosState = D_UploadFailed;
		}
		/*---------------------------------------------------------------------------------------------------------*/
		break;
	case 4:
		/*---------------------------------------------------------------------------------------------------------*/
		if(DiagnosRetryInterval <= 0)  {               // Retry FTP

			FTPcmd = 1;
			GetDiagnostics.retries--;
			if(GetDiagnostics.retries != 0) {
				ChrgNState.DiagnosState = D_Uploading;
				ChrgNStateSecSer.DiagnosState = D_Uploading;
			}
		}
		else {	/* Write code here */	}
		/*---------------------------------------------------------------------------------------------------------*/
		break;
	default :
		break;
	}
}

/****************************************************************************************************************************************/
/*********************************************** Upload Diagnostics HTTPS File **********************************************************/
/****************************************************************************************************************************************/
/*HTTPS diagnostics file upload function is in progress*/
uint8_t UploadDiagHTTPSFile(void)
{
	switch(ChrgNState.DiagnosState)
	{
	case D_Idle:


		break;
	case D_Uploading:

		if (ChrgNState.DiagnosLastState == D_Uploading)
		{
	        if (DiagnosticsFileUploadViaHTTPS())
	        {
	    		GetDiagnostics.retries = 0;
	    		GetDiagnostics.retryInterval = 0;
	    		ChrgNState.DiagnosState = D_Uploaded;
	    		ChrgNStateSecSer.DiagnosState = D_Uploaded;
	        }
	        else
	        {
	        	if (GetDiagnostics.retries) { DiagnosRetryInterval = GetDiagnostics.retryInterval; }
				ChrgNState.DiagnosState = D_UploadFailed;
				ChrgNStateSecSer.DiagnosState = D_UploadFailed;
	        }
		}
		break;
	case D_UploadFailed:
		/*---------------------------------------------------------------------------------------------------------*/
		if(DiagnosRetryInterval <= 0)
		{
			if (GetDiagnostics.retries) { GetDiagnostics.retries--; }
			if(GetDiagnostics.retries != 0) {
				ChrgNState.DiagnosState = D_Uploading;
				ChrgNStateSecSer.DiagnosState = D_Uploading;
			}
		}
		else if (GetDiagnostics.retries == 0)
		{
			if (ChrgNState.DiagnosLastState == D_UploadFailed)
			{
				ChrgNState.DiagnosState = D_Idle;
				ChrgNStateSecSer.DiagnosState = D_Idle;
			}
		}
		else {	/* Write code here */	}

		break;
	case D_Uploaded:

		if (ChrgNState.DiagnosLastState == D_Uploaded)
		{
			ChrgNState.DiagnosState = D_Idle;
			ChrgNStateSecSer.DiagnosState = D_Idle;
		}
		else { }

		break;

	default :  break;

	}
	return 0;
}

