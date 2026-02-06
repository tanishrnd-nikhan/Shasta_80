/*
 * SdCard.h
 *
 *  Created on: Dec 5, 2024
 *      Author: Administrator
 */

#ifndef INC_SDCARD_H_
#define INC_SDCARD_H_

#include"fatfs.h"



/*<------------ Macro's ---------------->*/
/*---------------------------------------------------------------------------------------------------------*/
/*---------------------------------------------------------------------------------------------------------*/
#define TEST_FILE               "TFile.TXT"
#define LOG_FILE                "LogFile.TXT"
#define PriSerLogFile           "PLogFile.TXT"
#define SecSerLogFile           "SLogFile.TXT"
#define LogsFile                "LOGS.TXT"


/*<----------- Function & Prototypes ----------------->*/
uint8_t initSD(void);
char * GetErrorStr(uint8_t ErrorCode);
void UpdateLogFile(char *data);
uint8_t InitSDCardFile(void);
uint8_t CreateFile(char *name);
void InitDiagnosticsFile(void);
void UpdateLogInSDCard(char *data);
FRESULT Update_File (char *name, char *data);
uint32_t ReadDiagFileLength(void);
char * Read_File_From_Ptr (char *fname, UINT *length, uint16_t StartLocation, uint16_t LenToBeRead);
uint16_t Read_File_Length_Only (char *fname,uint32_t * length);
char * Read_File (char *fname,uint16_t * length);
uint8_t ClearDiagFile(char *name);


#endif /* INC_SDCARD_H_ */
