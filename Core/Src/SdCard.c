/*
 * SdCard.c
 *
 *  Created on: Dec 5, 2024
 *      Author: Ankit
 */


#include"main.h"
#include"SdCard.h"
#include"fatfs.h"
#include"Daignostic.h"



/*<-------------------------------------------------------------------------------------------------------------------->*/
/*<-------------------------------------------------------------------------------------------------------------------->*/

UINT *bt;
uint8_t SDCardFlag;
uint32_t bytes;

FRESULT fresult;
UINT len, bw;
FILINFO fno;
FATFS *pfs, fs;
DWORD fre_clust;
uint32_t total, free_space;

/*<-------------------------------------------------------------------------------------------------------------------->*/
/*<-------------------------------------------------------------------------------------------------------------------->*/

uint8_t SDinitflag = 0;
char buffer[100];
uint8_t rtext[_MAX_SS];
uint16_t wbytecount;
char wtext[] = "File text testing......";
char LogFileName[12];





/***************************************************************************************************************************************/
/***************************************************************************************************************************************/
uint8_t ReadFData(char *filename)
{
	FRESULT res;
	char readdata[32];

	res = f_open(&SDFile, filename,FA_READ);
	if(res != FR_OK)
	{
		printf("<**** Error:%s ---->\r\n",GetErrorStr(res));
		f_close(&SDFile);
	}
	else
	{
		res = f_read(&SDFile,readdata,7,bt);
		//readdata[*bt] = '\0';

		if(res != FR_OK)  {	printf("<**** Error:%s ---->\n",GetErrorStr(res));  }
		else 	{	printf("<---- Read data from SD card = \"%s\" ---->\n",readdata); 	}
	}
	f_close(&SDFile);
	return 0;
}

/***************************************************************************************************************************************/
/***************************************************************************************************************************************/
uint8_t WriteFData(char *filename, char *data)
{
	FRESULT res;

	if(SDCardFlag == SET)
	{
		res = f_open(&SDFile, filename,FA_WRITE | FA_OPEN_APPEND);
		if(res != FR_OK)
		{
			printf("<**** Error:%s ---->\n",GetErrorStr(res));
		}
		else
		{
			printf("<---- SD Card :%s ---->\n",GetErrorStr(res));
			res = f_write(&SDFile, data, strlen((char *)data), (void *)&bytes);
			if( res != FR_OK) { 	printf("<**** Error:%s ---->\n",GetErrorStr(res));   }
			else {	/*printf("<---- File updated ---->\n");*/	}
		}
		f_close(&SDFile);
	}
	return 0;
}

/***************************************************************************************************************************************/
/***************************************************************************************************************************************/
uint8_t Test_SDFile(void)
{
    fresult = f_mount(&SDFatFS, "",0);
	if(fresult != FR_OK)
	{
		printf("\n<******** f_mount not okay, Error:%s ---->",GetErrorStr(fresult));
	}
	else
	{
		FIL filinfo = {0};

		fresult =  f_open(&filinfo, "Test.txt", FA_OPEN_ALWAYS | FA_READ | FA_WRITE);
		if(fresult != FR_OK)
		{
			printf("<******** Error:%s ---->\n",GetErrorStr(fresult));
			if(fresult == FR_NO_FILESYSTEM) {   return 0; }
			else if(fresult == FR_NOT_READY) {   return 0; }

			fresult =  f_open(&SDFile, "Test.txt", FA_CREATE_ALWAYS | FA_WRITE);
			if(fresult != FR_OK) { printf(buffer,"<******** File creat Error:%s ---->\n",GetErrorStr(fresult)); }

			else	{
				//Write to the text file
				printf(buffer,"<******** New File created, Error :%s ---->\n",GetErrorStr(fresult));

				fresult = f_write(&SDFile, wtext, strlen((char *)wtext), (void *)&wbytecount);
				if((wbytecount == 0) || (fresult != FR_OK)) { printf("<**** File update Error:%s ---->\n",GetErrorStr(fresult)); }
				else { printf("<******** New File created --------->\n"); }
			} f_close(&SDFile);
		}
		else
		{
			fresult = f_read(&filinfo,rtext,12,bt);
			if(fresult != FR_OK) {  printf("\n<******** File read Error:%s ---->\n",GetErrorStr(fresult));  }
			else
			{
				if(rtext[0] != 0)	{
					printf("\n<******** File data is :%s ---->\n",rtext);
					printf("\n<----- SD Card OK ----->\n");
				}
				else {  printf("\n<***** SD Card OK *****>\n");  }
				SDinitflag = SET;                                      // Set flag for SD card
			}
			f_close(&filinfo); //printf("<****************** Closing File ----------------->\n");
		}
	}
	f_mount(&SDFatFS, (TCHAR const*)NULL, 0);
	return 0;
}




/***************************************************************************************************************************************/
/***************************************************************************************************************************************/
char * GetErrorStr(uint8_t ErrorCode)
{
	if (ErrorCode != FR_OK) { SDinitflag = RESET; }

 switch(ErrorCode)
 {
 case FR_OK:
	 return "Succeeded";
 case FR_DISK_ERR:
	 return " A hard error occurred in the low level disk I/O layer";
 case FR_INT_ERR:
	 return "Assertion failed";
 case FR_NOT_READY:
	 return "The physical drive cannot work ";
 case FR_NO_FILE:
	 return "Could not find the file";
 case FR_NO_PATH:
	 return "Could not find the path";
 case FR_INVALID_NAME:
	 return "The path name format is invalid";
 case FR_DENIED:
	 return "Access denied due to prohibited access or directory full";
 case FR_EXIST:
	 return "Access denied due to prohibited access";
 case FR_INVALID_OBJECT:
	 return "The file/directory object is invalid";
 case FR_WRITE_PROTECTED:
	 return "The physical drive is write protected";
 case FR_INVALID_DRIVE:
	 return "The logical drive number is invalid";
 case FR_NOT_ENABLED:
	 return "The volume has no work area";
 case FR_NO_FILESYSTEM:
	 return "There is no valid FAT volume";
 case FR_MKFS_ABORTED:
	 return "The f_mkfs() aborted due to any problem";
 case FR_TIMEOUT:
	 return "Could not get a grant to access the volume within defined period";
 case FR_LOCKED:
	 return "The operation is rejected according to the file sharing policy";
 case FR_NOT_ENOUGH_CORE:
	 return "LFN working buffer could not be allocated";
 case FR_TOO_MANY_OPEN_FILES:
	 return "Number of open files > _FS_LOCK";
 case FR_INVALID_PARAMETER:
	 return "Given parameter is invalid";
 }
 return "OtherError";
}


/****************************************************************************************************************************************/
/************************************************** Init logfile File *************************************************************/
/****************************************************************************************************************************************/
void InitLogsFile(void)
{
	/*Function first check the file availability else create the file*/
	/*-------------------------------------------------------------------------------------------------------*/
	CreateFile(LogsFile);
	/*-------------------------------------------------------------------------------------------------------*/
}


/***************************************************************************************************************************************/
/***************************************************************************************************************************************/
uint8_t initSD(void)
{
	 WatchDogRefresh();
	 Test_SDFile();

	if (SDinitflag == SET) {
		InitSDCardFile();
        InitDiagnosticsFile();
		InitLogsFile();
	}

	WatchDogRefresh();
	UpdateLogInSDCard("<*********************** Booting ***********************>");
	return 0;
}

/***************************************************************************************************************************************/
/***************************************************************************************************************************************/
uint8_t InitSDCardFile(void)
{
	RTC_DateTypeDef Date; RTC_TimeTypeDef Time;
	HAL_RTC_GetTime(&hrtc, &Time, RTC_FORMAT_BIN);
	HAL_RTC_GetDate(&hrtc, &Date, RTC_FORMAT_BIN);
	/*-------------------------------------------------------------------------------------------------------*/
	if (Date.Date != 0)
	{
		char filename[12] = {0};
	    sprintf(filename,"%u%u%u",Date.Date,Date.Month,Date.Year);
	    /*-------------------------------------------------------------------------------------------------------*/
	    if (strstr(LogFileName,filename) == 0)
	    {
			sprintf(LogFileName,"LogF%u.TXT",Date.Date);         // Max file length 8 char
			CreateFile(LogFileName);
	    }
	    /*-------------------------------------------------------------------------------------------------------*/
	    else if (strstr(LogFileName,filename) != 0)
	    {
	    	//printf("<---- File name %s ---->\n",DiagFileName);
		}
	}
	return 0;
}

/***************************************************************************************************************************************/
/***************************************************************************************************************************************/
uint8_t CreateFile(char *name)
{
	if (SDinitflag == SET)
	{
	    fresult = f_mount(&SDFatFS, "",0);
		if(fresult != FR_OK)
		{ printf("<***** f_mount not okay, Error:%s ---->\n",GetErrorStr(fresult)); }
		else
		{
			FIL filinfo = {0};

			fresult =  f_open(&filinfo, name, FA_OPEN_ALWAYS | FA_READ | FA_WRITE);
			if(fresult != FR_OK)
			{
				printf("<***** File open Error:%s *****>\n",GetErrorStr(fresult));
				if(fresult == FR_NO_FILESYSTEM) {   return 0; }

				fresult =  f_open(&SDFile, name, FA_CREATE_ALWAYS | FA_WRITE);
				if(fresult != FR_OK)
				{  printf(buffer,"<***** File Create Error:%s *****>\n",GetErrorStr(fresult));  PlayBuzzer(3); }
				else  { printf("<---- New Diagnostics File Created *****>\n"); }

				f_close(&SDFile);
			}
			else
			{ f_close(&filinfo);  printf("<***** %s file OK *****>\n",name);  }
		}
		f_mount(&SDFatFS, (TCHAR const*)NULL, 0);
		return 1;
	}
	return 0;
}


/***************************************************************************************************************************************/
/***************************************************************************************************************************************/
RTC_DateTypeDef Old_Date; RTC_TimeTypeDef Old_Time;
void UpdateLogInSDCard(char *data)
{
	char WrBuff[32] = {0};

	RTC_DateTypeDef Date; RTC_TimeTypeDef Time;
	HAL_RTC_GetTime(&hrtc, &Time, RTC_FORMAT_BIN);
	HAL_RTC_GetDate(&hrtc, &Date, RTC_FORMAT_BIN);

	/*-------------------------------------------------------------------------------------------------------*/
	if (Old_Date.Date != Date.Date)
	{
		sprintf(WrBuff,"\n20%u-%u-%uT%u:%u:%u :",Date.Year,Date.Date,Date.Month,Time.Hours,Time.Minutes,Time.Seconds);
		if(SDinitflag == SET) {
			Update_File(LogsFile,(char *)WrBuff);
			Update_File(LogsFile,(char *)data);
		}
	}
	/*-------------------------------------------------------------------------------------------------------*/
	else
	{
		sprintf(WrBuff,"\n%u:%u:%u :",Time.Hours,Time.Minutes,Time.Seconds);
		if(SDinitflag == SET) {
			Update_File(LogsFile,(char *)WrBuff);
			Update_File(LogsFile,(char *)data);
		}
	}
	Old_Date = Date;
	Old_Time = Time;
	/*-------------------------------------------------------------------------------------------------------*/
}



/***************************************************************************************************************************************/
/***************************************************************************************************************************************/
FRESULT Update_File (char *name, char *data)
{
	fresult = f_stat (name, &fno);
	if (fresult != FR_OK)	{
		printf("<**** Error:%s ---->\r\n",GetErrorStr(fresult));
		return fresult;
	}
	else
	{
		fresult = f_open(&SDFile, name, FA_OPEN_APPEND | FA_WRITE);
		if (fresult != FR_OK)	    {
			char *buf = malloc(100*sizeof(char));
			printf("<**** Error:%s ---->\r\n",GetErrorStr(fresult));
	        free(buf); return fresult;
	    }

	    fresult = f_write(&SDFile, data, strlen (data), &bw);
	    if (fresult != FR_OK)  { printf("<**** Error:%s ---->\r\n",GetErrorStr(fresult)); }
	    else  { /*printf("<--- File Updated --->\n");*/ }

	    fresult = f_close(&SDFile);
	    if (fresult != FR_OK)   { printf("<**** Error:%s ---->\r\n",GetErrorStr(fresult)); }
	    else	{ /*printf("<---- File Closed ---->\r\n");*/ }
	}
    return fresult;
}

/***************************************************************************************************************************************/
/***************************************************************************************************************************************/
void UpdateSDCard(char *filename, char *data)
{
	fresult = f_mount(&SDFatFS, (TCHAR const*)SDPath, 0);
	if(fresult != FR_OK)
	{
		printf("<**** Error:%s ---->\n",GetErrorStr(fresult));
	}
	else
	{
		fresult = f_open(&SDFile, filename, FA_OPEN_APPEND | FA_WRITE);
		if(fresult != FR_OK)
		{
			printf("<**** ERROR :%s ---->\n",GetErrorStr(fresult));
		}
		else
		{
			//Write to the text file
			fresult = f_write(&SDFile, data, strlen((char *)data), (void *)&wbytecount);
			if((wbytecount == 0) || (fresult != FR_OK))
			{
				printf("<**** Error:%s ---->\n",GetErrorStr(fresult));
			}
			else
			{
				printf("<----- Updated data is :%s ---->\n",data);
				printf("<----- Closing File :%s ---->\n",GetErrorStr(fresult));
			}
		}
		f_close(&SDFile);
	}
	f_mount(&SDFatFS, (TCHAR const*)NULL, 0);
}

/***************************************************************************************************************************************/
/***************************************************************************************************************************************/
void Mount_SD (const TCHAR* path)
{
	fresult = f_mount(&fs, path, 1);
	if (fresult != FR_OK)  {  printf("<**** SD Card Error:%s ---->\n",GetErrorStr(fresult));  }
	else { printf("<---- SD Card Mount :%s ---->\r\n",GetErrorStr(fresult)); }
}

/***************************************************************************************************************************************/
/***************************************************************************************************************************************/
void Unmount_SD (const TCHAR* path)
{
	fresult = f_mount(NULL, path, 1);
	if (fresult == FR_OK) {}
	else {}
}

/***************************************************************************************************************************************/
/***************************************************************************************************************************************/
FRESULT Scan_SD (char* pat)
{
    DIR dir;
    UINT i;
    char *path = malloc(20*sizeof (char));
    sprintf (path, "%s",pat);

    fresult = f_opendir(&dir, path);
    if (fresult == FR_OK)
    {
        for (;;)
        {
            fresult = f_readdir(&dir, &fno);
            if (fresult != FR_OK || fno.fname[0] == 0) break;
            if (fno.fattrib & AM_DIR)
            {
            	if (!(strcmp ("SYSTEM~1", fno.fname))) continue;
            	char *buf = malloc(30*sizeof(char));
            	sprintf (buf, "Dir: %s\r\n", fno.fname);
            	free(buf);
                i = strlen(path);
                sprintf(&path[i], "/%s", fno.fname);
                fresult = Scan_SD(path);
                if (fresult != FR_OK) break;
                path[i] = 0;
            }
            else
            {
           	   char *buf = malloc(30*sizeof(char));
               sprintf(buf,"File: %s/%s\n", path, fno.fname);
               free(buf);
            }
        }
        f_closedir(&dir);
    }
    free(path);
    return fresult;
}

/***************************************************************************************************************************************/
/***************************************************************************************************************************************/
FRESULT Format_SD (void)
{
    DIR dir;
    char *path = malloc(20*sizeof (char));
    sprintf (path, "%s","/");

    fresult = f_opendir(&dir, path);
    if (fresult == FR_OK)
    {
        while(1)
        {
            fresult = f_readdir(&dir, &fno);
            if (fresult != FR_OK || fno.fname[0] == 0) break;
            if (fno.fattrib & AM_DIR)     {
            	if (!(strcmp ("SYSTEM~1", fno.fname))) continue;
            	fresult = f_unlink(fno.fname);
            	if (fresult == FR_DENIED) continue;
            }
            else     {
               fresult = f_unlink(fno.fname);
            }
        }
        f_closedir(&dir);
    }
    free(path);
    return fresult;
}

/***************************************************************************************************************************************/
/***************************************************************************************************************************************/
FRESULT Write_File (char *name, char *data)
{

	fresult = f_stat (name, &fno);
	if (fresult != FR_OK)	{
		char *buf = malloc(100*sizeof(char));
		printf("<**** Error:%s ---->\r\n",GetErrorStr(fresult));
	    free(buf);
	    return fresult;
	}

	else
	{
	    fresult = f_open(&SDFile, name, FA_OPEN_EXISTING | FA_WRITE);
	    if (fresult != FR_OK)	    {
	    	char *buf = malloc(100*sizeof(char));
	    	printf("<**** Error:%s ---->\r\n",GetErrorStr(fresult));
	        free(buf);
	        return fresult;
	    }

	    else
	    {
	    	fresult = f_write(&SDFile, data, strlen(data), &bw);
	    	if (fresult != FR_OK)    	{
	    		char *buf = malloc(100*sizeof(char));
	    		printf("<**** Error:%s ---->\r\n",GetErrorStr(fresult));
	    		free(buf);
	    	}

	    	fresult = f_close(&SDFile);
	    	if (fresult != FR_OK)    	{
	    		char *buf = malloc(100*sizeof(char));
	    		printf("<**** Error:%s ---->\r\n",GetErrorStr(fresult));
	    		free(buf);
	    	}
	    	else   	{
	    		char *buf = malloc(100*sizeof(char));
	    		printf("<**** Error:%s ---->\r\n",GetErrorStr(fresult));
	    		free(buf);
	    	}
	    }
	    return fresult;
	}
}
/***************************************************************************************************************************************/
/***************************************************************************************************************************************/
char * Read_File (char *fname,uint16_t * length)
{
	char *buffer = malloc(sizeof(f_size(&SDFile)));

	fresult = f_stat (fname, &fno);
	if (fresult != FR_OK)	{
		printf("<---- Error:%s ---->\r\n",GetErrorStr(fresult));   return 0;
	}
	else
	{
		fresult = f_open(&SDFile, fname, FA_READ);
		if (fresult != FR_OK)	{ printf("<**** Error:%s ---->\r\n",GetErrorStr(fresult)); return 0; }
		fresult = f_read (&SDFile, buffer, f_size(&SDFile), &len);
		*length = len;
		if (fresult != FR_OK)  { printf("<**** Error:%s ---->\r\n",GetErrorStr(fresult)); return 0;	}
		//else  { printf("<---- %s ---->\r\n",buffer); }

		fresult = f_close(&SDFile);
		if (fresult != FR_OK) {	printf("<**** Error:%s ---->\r\n",GetErrorStr(fresult)); return 0; }
		else  {	/*printf("<---- File Close %s ---->\r\n",GetErrorStr(fresult));*/ return buffer; }
	}
	return 0;
}
/***************************************************************************************************************************************/
/***************************************************************************************************************************************/
uint16_t Read_File_Length_Only (char *fname,uint32_t * length)
{
	fresult = f_stat (fname, &fno);
	if (fresult != FR_OK)	{  printf("<---- Error:%s ---->\r\n",GetErrorStr(fresult));   return 0; }
	else
	{
		fresult = f_open(&SDFile, fname, FA_READ);
		if (fresult != FR_OK)	{  printf("<**** Error:%s ---->\r\n",GetErrorStr(fresult)); return 0; }
		*length = len = f_size(&SDFile);
		printf("<**** File Size = %u ---->\r\n",len);
		fresult = f_close(&SDFile);
		if (fresult != FR_OK) { printf("<**** Error:%s ---->\r\n",GetErrorStr(fresult)); return 0; }
		else  { return 0; }
	}
	return 0;
}

/***************************************************************************************************************************************/
/***************************************************************************************************************************************/
uint8_t ClearDiagFile(char *name)
{
	fresult = f_unlink(name);
	if (fresult != FR_OK) {  printf("<**** Error:%s ---->\r\n",GetErrorStr(fresult)); }
	else { printf("<**** %s ---->\r\n",GetErrorStr(fresult)); } return fresult;
}

/***************************************************************************************************************************************/
/***************************************************************************************************************************************/
uint8_t CheckFileAvailbility(char *name)
{
	FRESULT res;
	char readdata[32];

	res = f_open(&SDFile, name,FA_READ);
	if(res != FR_OK)
	{
		printf("<**** Error:%s ---->\r\n",GetErrorStr(res));
		f_close(&SDFile);  return 0;
	}
	else
	{
		res = f_read(&SDFile,readdata,7,bt);
		if(res != FR_OK)  {	printf("<**** File Error : %s ---->\n",GetErrorStr(res));  }
		else 	{	printf("<---- File %s available ---->\n",name); return 1;	}
	}
	f_close(&SDFile);
	return 0;
}


/***************************************************************************************************************************************/
/***************************************************************************************************************************************/
uint32_t ReadDiagFileLength(void)
{
	uint32_t filesize = 0;  // 12 for testing only else -> 0
	if (SDinitflag == SET)
	{
		Read_File_Length_Only(LogsFile,&filesize);

		if(filesize != 0)		{
			GetDiagnostics.filelength = filesize;                                 // Get data length
			printf("<---- Diagnostic file length = %lu---->\n",GetDiagnostics.filelength);
			return GetDiagnostics.filelength;
		}
		else {
			printf("<---- Error: Diagnostic file length = %lu---->\n",GetDiagnostics.filelength);
			return 0;
		}
	}
	return 0;
}

/*-------------------------------------------------------------------------------------------------------*/
/*Read diagnostics file*/
/*-------------------------------------------------------------------------------------------------------*/
char *ReadDiagnosticsFile(uint16_t StartByte, uint16_t EndByte)
{
	uint16_t filesize = 0;
	char *data = {0};
	if (SDinitflag == SET)
	{
		Read_File(DiagFileName,&filesize);
		strcpy(GetDiagnostics.filedata,data);
		if(filesize != 0)		{
			GetDiagnostics.filelength = filesize;                                 // Get data length
			GetDiagnostics.filedata[filesize] = 0;
			printf("<---- Diagnostic file length = %lu---->\n",GetDiagnostics.filelength);
			return data;
		}
		else {
			printf("<---- Diagnostic file length = %lu---->\n",GetDiagnostics.filelength);
			return 0;
		}
	}
	return 0;
}

/***************************************************************************************************************************************/
/***************************************************************************************************************************************/
char * Read_File_From_Ptr (char *fname, UINT *length, uint16_t StartLocation, uint16_t LenToBeRead)
{
	char *buffer = malloc(sizeof(LenToBeRead)); //malloc(sizeof(f_size(&SDFile)));
	FIL SDfile;       /* File object for SD */
//	UINT * br = {0};  // Pointer to number of bytes read

	fresult = f_stat (fname, &fno);
	if (fresult != FR_OK)	{
		printf("<---- Error:%s ---->\r\n",GetErrorStr(fresult));
		return 0;
	}
	else
	{
		fresult = f_open(&SDfile, fname, FA_READ);                    // File Open
		if (fresult != FR_OK)	{
			printf("<**** Error:%s ---->\r\n",GetErrorStr(fresult));
			f_close(&SDfile); return 0;
		}
		f_lseek(&SDfile,StartLocation); // Set pointer data to be read from

		fresult = f_read (&SDfile, buffer, LenToBeRead, length);    // File Read
		if (fresult != FR_OK)  {
			printf("<**** Error:%s ---->\r\n",GetErrorStr(fresult));
			f_close(&SDfile);
			return 0;
		}

		fresult = f_close(&SDfile);                                    // File Close
		if (fresult != FR_OK) { printf("<**** Error:%s ---->\r\n",GetErrorStr(fresult)); return 0; }
		else  {  return buffer;  }
	}
	return 0;
}


/****************************************************************************************************************************************/
/************************************************** Update Log File *************************************************************/
/****************************************************************************************************************************************/
//RTC_DateTypeDef Date; //RTC_TimeTypeDef R_Time;

void UpdateLogFile(char * data)
{
//	if((SDinitflag == SET)&& DEBUGMODE)
//	{
//		uint8_t timestamp[20] = {0};
//		RTC_DateTypeDef Date; RTC_TimeTypeDef Time;
//		HAL_RTC_GetTime(&hrtc, &Time, RTC_FORMAT_BIN);
//		HAL_RTC_GetDate(&hrtc, &Date, RTC_FORMAT_BIN);
//		/*-------------------------------------------------------------------------------------------------------*/
//	//	if (Date.Date != 0)
//	//	{
//	//		char filename[8] = {0};
//	//	    sprintf(filename,"%u%u%u",Date.Date,Date.Month,Date.Year);
//	//	    /*-------------------------------------------------------------------------------------------------------*/
//	//	    if (strstr(LogFileName,filename) == 0)
//	//	    {
//	//			sprintf(LogFileName,"LogF%u.TXT",Date.Date);         // Max file length 8 char
//	//			CreateFile(LogFileName);
//	//	    }
//	//	    /*-------------------------------------------------------------------------------------------------------*/
//	//	    else if (strstr(LogFileName,filename) != 0)
//	//	    {
//	//	    	//printf("<---- File name %s ---->\n",DiagFileName);
//	//		}
//	//	}
//		sprintf((char *)&timestamp, "\n%u-%u-%u,T%u:%u:%u\t",Date.Date, Date.Month, Date.Year, Time.Hours, Time.Minutes, Time.Seconds);
//		/*-------------------------------------------------------------------------------------------------------*/
//		for(uint8_t i = 0;i < DIAG_BUFF_COUNT;i++)
//		{
//			if(data != 0)
//			{
//				if (Update_File(LogFileName,(char *)timestamp) == 0)
//				{
//					if (Update_File(LogFileName,(char *)data) == 0) { break; }
//					else { printf("<<---- SD card Log File Data Update Failed\n"); }
//				}
//				else { printf("<<---- SD card Log File Data Update Failed\n"); }
//			}
//		}
//	}
	/*-------------------------------------------------------------------------------------------------------*/
}
