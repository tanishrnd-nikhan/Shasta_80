/*
 * Daignostic.h
 *
 *  Created on: Feb 18, 2025
 *      Author: Administrator
 */

#ifndef INC_DAIGNOSTIC_H_
#define INC_DAIGNOSTIC_H_


#define DIAG_BUFF_COUNT         32
#define DIAG_BUFF_LEN           64

/*<------------------------------------>*/
extern uint8_t FileName[32];
extern char DiagFileName[32];
extern uint8_t FileName[32];
extern uint8_t SDinitflag;

/***************  Function & Prototypes ******************/
void DiagnosTask(void);
void UpdateDiagFile(void);
void DiagFileUploadTask(void);
void FTP_Diag_File_Upload(void);
uint8_t UploadDiagHTTPSFile(void);

#endif /* INC_DAIGNOSTIC_H_ */
