/*
 * LocalAuthList.h
 *
 *  Created on: Dec 5, 2024
 *      Author: Administrator
 */

#ifndef INC_LOCALAUTHLIST_H_
#define INC_LOCALAUTHLIST_H_




/*<--------------------Macros----------------------->*/
/*---------------------------------------------------------------------------------------------------------*/
#define CACHE_LIST_COUNT           200    //250
#define LOCAL_LIST_COUNT           200    //250
#define SEND_LOCAL_LIST_COUNT      5      //250


/*<----------------- Enumeration ----------------->*/

/*---------------------------------------------------------------------------------------------------------*/
enum
{
 	Accepted = 1, Blocked, Expired, Invalid, ConcurrentTx,

	Pending = 10, Rejected, NotSupported, RebootRequired, Unknown, Scheduled,

	Full = 1, Differential
};






/*------------------------Data Structure ------------------------*/

typedef struct
{
	uint8_t index;
	uint8_t status;

	char idTag[20];

	uint32_t ExpTime;
	uint32_t RecTime;


}TypedefRFIDInfoList;    // Size 30 byte

extern TypedefRFIDInfoList LocalAuthList[LOCAL_LIST_COUNT], CacheList[CACHE_LIST_COUNT];

typedef struct
{
	uint8_t updateType;
	uint32_t listVersion;

}TypedefLocalIDTagInfo;
extern TypedefLocalIDTagInfo LocalIDTagListInfo;





/*<-----------------Function & it's Prototypes ------------------------>*/
uint8_t UpdateInCache(char * rfidtag,uint8_t status,char *timeStr);
uint8_t CheckLocalList(char * rfidtag);
uint8_t CheckCashe(char * rfidtag);
uint8_t ClearCache(void);
uint8_t UpdateDifferentialAuthList(char *data);
uint8_t UpdateFullAuthList(char *data);
uint8_t UpdateIDTag(char *data);
uint8_t UpdateNewIdTagInAuthListe(char * rfidtag, uint8_t status, uint32_t timeStr);



#endif /* INC_LOCALAUTHLIST_H_ */
