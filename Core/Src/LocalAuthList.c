/*
 * LocalAuthList.c
 *
 *  Created on: Dec 5, 2024
 *      Author: Ankit
 */


#include"main.h"
#include"LocalAuthList.h"
#include"time.h"
#include"ExtFlash.h"


/*---------------------------------------------------------------------------------------------------------*/
TypedefRFIDInfoList LocalAuthList[LOCAL_LIST_COUNT], CacheList[CACHE_LIST_COUNT];
TypedefLocalIDTagInfo LocalIDTagListInfo;



/****************************************************************************************************************************************/
/*************************************************** Get Oldest RFID time ***************************************************************/
/****************************************************************************************************************************************/
time_t GetOldestRFIDtime(time_t buffer[],uint16_t count)
{
    time_t oldesttime = buffer[0];  uint16_t i;
	for(i = 0;i<count;i++)
	{ if(difftime(buffer[i],oldesttime)<0)  { oldesttime = buffer[i];  } }
	return oldesttime;
}

/****************************************************************************************************************************************/
/****************************************************** Update Cache ********************************************************************/
/****************************************************************************************************************************************/
uint8_t UpdateInCache(char * rfidtag,uint8_t status,char *timeStr)
{
	struct tm stime,extime;          // Unix time structure
	time_t exptime;
	uint8_t ret = 0;

	/*----------------------------------------------------------------------------------------------------------*/
	for (uint8_t i = 0;i<=CACHE_LIST_COUNT;i++) {
		if(strstr(CacheList[i].idTag,rfidtag))
		{
			printf("<--- RFID Tag Already Updated In Cache List --->\n");
			printf("<--- RFID Tag Index[%u] = '%s' --->\n",i,CacheList[i].idTag);
			ret = 4;
			return 4;
		}
	}
	/*----------------------------------------------------------------------------------------------------------*/
	if(sscanf(timeStr,"%2d-%2d-%2dT%2d:%2d:%2d",&extime.tm_year,&extime.tm_mon,&extime.tm_mday,&extime.tm_hour,&extime.tm_min,&extime.tm_sec) == 6)
	{
		extime.tm_year = extime.tm_year+100;
		extime.tm_mon = extime.tm_mon-1;
	    exptime = mktime(&extime);
		char * unixtime = ctime(&exptime);
		printf("<--- Exp Date And Time = %s --->\n",unixtime);
	}
	/*----------------------------------------------------------------------------------------------------------*/
	else
	{
		extime.tm_year = 0; extime.tm_mon = 0; extime.tm_mday = 0; extime.tm_hour = 0; extime.tm_min = 0; extime.tm_sec = 0;
		exptime = mktime(&extime);
		printf("<--- No Exp Date And Time --->\n");
	}
	/*----------------------------------------------------------------------------------------------------------*/
	RTC_DateTypeDef Date; RTC_TimeTypeDef Time;
	HAL_RTC_GetTime(&hrtc, &Time, RTC_FORMAT_BIN);
	HAL_RTC_GetDate(&hrtc, &Date, RTC_FORMAT_BIN);
	/*----------------------------------------------------------------------------------------------------------*/
	/*----------------------------------------------------------------------------------------------------------*/
	for (uint8_t i = 0;i<=CACHE_LIST_COUNT;i++)
	{
		/*----------------------------------------------------------------------------------------------------------*/
//		if ((CacheList[0].status < 10) && (CacheList[0].status > 0))
//		{	ClearCache();
//		    UpdateCacheList();	// Update in Flash
//		}
		/*----------------------------------------------------------------------------------------------------------*/

		if ((CacheList[i].idTag[0] == 255)||(CacheList[i].idTag[0] == 0))
		{
			/*----------------------------------------------------------------------------------------------------------*/
			sprintf(CacheList[i].idTag,"%s",rfidtag);
			CacheList[i].status = status;
			CacheList[i].index = i;
			CacheList[i].ExpTime = exptime;   // Update expire date and time

			/*---------------------------------Current date and time ---------------------------------------------------*/
			stime.tm_year = Date.Year+100;
			stime.tm_mon = Date.Month-1;
			stime.tm_mday = Date.Date;
			stime.tm_hour = Time.Hours;
			stime.tm_min = Time.Minutes;
			stime.tm_sec = Time.Seconds;

			CacheList[i].RecTime = mktime(&stime);
			UpdateCacheList();

			time_t  timevar = CacheList[i].RecTime;
			char * unixtime = ctime(&timevar);
			printf("<--- Get Current Time = %s --->\n",unixtime);
			/*----------------------------------------------------------------------------------------------------------*/
			printf("<--- Updated CacheList[%d].idTag = %s --->\n",i,CacheList[i].idTag);
			ret = 1; break;
		}
		/*----------------------------------------------------------------------------------------------------------*/
        if (i == CACHE_LIST_COUNT)
        {
        	printf("<--- CacheList is full --->\n");    /**** Find oldest RFID and replace with new one ****/
        	printf("<--- Finding the oldest RFID to change with a new one --->\n");

        	time_t timesbuff[CACHE_LIST_COUNT];

        	for(uint16_t a=0;a<CACHE_LIST_COUNT;a++)
        	{
        		timesbuff[a] = CacheList[a].RecTime;
            	printf("<--- CacheList index num = %d Updated IDTag = %s --->\n",CacheList[a].index,CacheList[a].idTag);
        	}

            time_t oldesttime = GetOldestRFIDtime(timesbuff,CACHE_LIST_COUNT);
            /*----------------------------------------------------------------------------------------------------------*/
            for(uint16_t y=0;y<250;y++)
            {
            	if(CacheList[y].RecTime == oldesttime)
            	{
            		sprintf(CacheList[y].idTag,"%s",rfidtag);      // Store new ID Tag
            		CacheList[y].status = status;                  // Update status
        			CacheList[y].ExpTime = exptime;                // Update Expire date and time

        			/*-------------------------------- Update Current date and time ---------------------------------------------------*/
        			stime.tm_year = Date.Year+100;
        			stime.tm_mon = Date.Month-1;
        			stime.tm_mday = Date.Date;
        			stime.tm_hour = Time.Hours;
        			stime.tm_min = Time.Minutes;
        			stime.tm_sec = Time.Seconds;

        			CacheList[y].RecTime = mktime(&stime);
        			UpdateCacheList();                       // Update In Flash

        			time_t  timevar = CacheList[y].RecTime;
        			char * unixTime = ctime(&timevar);
        			printf("<--- GET UNIX Current Time = %s --->\n",unixTime);
        			/*----------------------------------------------------------------------------------------------------------*/
        			printf("<--- New Updated CacheList[%d].idTag = %s --->\n",y,CacheList[y].idTag);
        			ret = 2; break;
            	}
            }
            /*----------------------------------------------------------------------------------------------------------*/
        }
        /*----------------------------------------------------------------------------------------------------------*/
	}
	/*----------------------------------------------------------------------------------------------------------*/
	return ret;
}


/****************************************************************************************************************************************/
/*************************************************** Check Local List *******************************************************************/
/****************************************************************************************************************************************/
uint8_t CheckLocalList(char * rfidtag)
{
	for (uint8_t i = 0;i<LOCAL_LIST_COUNT;i++)
	{
		if (strstr(LocalAuthList[i].idTag,rfidtag))
		{
			if(LocalAuthList[i].status == Accepted) {
				printf("<---FLASH IdTag Found In Local List --->\n");
				printf("<---FLASH IdTag = '%s' --->\n",rfidtag);
				printf("<---FLASH IdTag[%u] = '%s' --->\n",i,LocalAuthList[i].idTag);
				return 1;
			}
		}
	}
	printf("<---FLASH IdTag Not Found In Local List --->\n");
	return 0;
}

/****************************************************************************************************************************************/
/****************************************************** Check Cache *********************************************************************/
/****************************************************************************************************************************************/
uint8_t CheckCashe(char * rfidtag)
{
	for (uint8_t i = 0;i<=CACHE_LIST_COUNT;i++)
	{
		if (strstr(CacheList[i].idTag,rfidtag))
		{
			if(CacheList[i].status == Accepted)
			{
				printf("<---FLASH IdTag Found In Cache List --->\n"); return 1;
			}
			else { return 0;}
		}
	}
	printf("<----FLASH IdTag Not Found In Cache List ---->\n");
	//for(uint8_t i=0;i<CACHE_LIST_COUNT;i++) { printf("<---- Cache List[%u] = %s ---->\n",i,CacheList[i].idTag); }
	return 0;
}
/****************************************************************************************************************************************/
/****************************************************** Clear Cache *********************************************************************/
/****************************************************************************************************************************************/
uint8_t ClearCache(void)
{
	ClearFlashCacheList();    // Clear Authentication List From Flash
	for (uint8_t i = 0;i<=CACHE_LIST_COUNT;i++)
	{
	 if (CacheList[i].idTag[0] != 0)
	 {
	  memset(CacheList[i].idTag,0,20);
	  CacheList[i].status = 0;
	 }
	}
    printf("<--- Cache List Cleared --->\n");
    return 0;
}
/*---------------------------------------------------------------------------------------------------------*/
uint8_t UpdateFullAuthList(char *data);
uint8_t ClearAuthList(void);
uint8_t SearchInAuthList(char *IdTag);
uint8_t UpdateDifferentialAuthList(char *data);
uint8_t UpdateNewIdTagInAuthListe(char * rfidtag, uint8_t status, uint32_t timeStr);


/*---------------------------------------------------------------------------------------------------------*/
/*---------------------------------------------------------------------------------------------------------*/
int FindMini(uint8_t array[],int length)
{
	int min = array[0];
	for(uint16_t y = 0;y < length;y++)
	{
		if(array[y] < min)	{  min = array[y];  }
	}
	return min;
}
/*---------------------------------------------------------------------------------------------------------*/
int FindMax(uint8_t array[],int length)
{
	int max = array[0];
	for(uint16_t y = 1;y < length;y++)
	{
		if(array[y] > max)	{  max = array[y]; }
	}
	return max;
}
/*---------------------------------------------------------------------------------------------------------*/
/*---------------------------------------------------------------------------------------------------------*/

/****************************************************************************************************************************************/
/**************************************************** Update IDTag **********************************************************************/
/****************************************************************************************************************************************/
//{\"idTag\":\"0409DEEA075F81\",\"idTagInfo\":{\"expiryDate\":\"2024-04-17T09:17:40Z\",\"parentIdTag\":\"PTAG\",\"status\":\"Accepted\"}}],

uint8_t UpdateIDTag(char *data)   // update id tag is pending
{

	char * pstr = strstr(data,"idTag");   // ExpiryDate, parentIdTag, status

	/*---------------------------------------------------------------------------------------------------------*/
	if(strstr(data,"updateType") != 0)
	{
		char * pstr = strstr(data,"updateType");
		if(strstr(pstr,"Full") != 0)	{	LocalIDTagListInfo.updateType = Full;   }
		else if(strstr(pstr,"Differential") != 0)	{	LocalIDTagListInfo.updateType = Differential;   }
	}
	/*---------------------------------------------------------------------------------------------------------*/
	switch(LocalIDTagListInfo.updateType)
	{
	case Full:
		pstr = strstr(data,"localAuthorizationList");
		if(UpdateFullAuthList((char *)pstr))   {  return 1;  }
		else  { return 0; }

		break;
	case Differential:
		pstr = strstr(data,"localAuthorizationList");
		if(UpdateDifferentialAuthList((char *)pstr))   {  return 1;  }
		else  { return 0; }

		break;
	default :  break;

	}
	/*---------------------------------------------------------------------------------------------------------*/
	return 0;
}
/****************************************************************************************************************************************/
/********************************************** Update Full Authentication List *********************************************************/
/****************************************************************************************************************************************/
uint8_t UpdateFullAuthList(char *data)
{
	time_t exptime;
	uint8_t len = 0, count = 0;

	//for (index = 0;index < LOCAL_LIST_COUNT ;index++)   {  pstr = pstr+5;  }

	ClearAuthList();       //First Clear Full List From Flash
	/*----------------------------------------------------------------------------------------------------------*/
	char *pstradd = strstr(data,"\"idTag\"");
    for(uint8_t z = 0; z < LOCAL_LIST_COUNT; z++)
    {
    	if (strstr(pstradd,"\"idTag\"") != 0)
    	{
    		count++;
        	pstradd = strstr(pstradd,"\"idTag\"");

        	pstradd += 9;
        	LocalAuthList[z].index = z;            // IdTag index Number
    		LocalAuthList[z].status = Accepted;    // IdTag Status update

    		sprintf(LocalAuthList[z].idTag,"%.19s",pstradd);     // Get RFID tag number
    		for (uint8_t x = 0;x<20;x++) { if(LocalAuthList[z].idTag[x] == '"') { LocalAuthList[z].idTag[x] = 0;   break;}  }
    		len = strlen(LocalAuthList[z].idTag);

    		if(len != 0)
    		{
    			if(strstr(pstradd,"\"expiryDate\"") != 0)                // Get RFID expiry date and time
    			{
    				pstradd = strstr(pstradd,"expiryDate");
    				struct tm extime;
    				pstradd = pstradd+15;
    				/*----------------------------------------------------------------------------------------------------------*/
    				if(sscanf(pstradd,"%2d-%2d-%2dT%2d:%2d:%2d",&extime.tm_year,&extime.tm_mon,&extime.tm_mday,&extime.tm_hour,&extime.tm_min,&extime.tm_sec) == 6)
    				{
    					/*----------------------------------------------------------------------------------------------------------*/
    					extime.tm_year = extime.tm_year+100;
    					extime.tm_mon = extime.tm_mon-1;
    				    exptime = mktime(&extime);
    				    LocalAuthList[z].ExpTime = exptime;     // IdTag Expiry Date Update

//    					char * unixtime = ctime(&exptime);
//    					printf("<---- Exp Date And Time = %s",unixtime);
//    		    		printf("<---- Auth List Index %u = %s ---->\n",z,LocalAuthList[z].idTag);
    					/*----------------------------------------------------------------------------------------------------------*/
    				}
    			}

    		}
    	}
    	/*----------------------------------------------------------------------------------------------------------*/
    	else   	{ break; }
    	/*----------------------------------------------------------------------------------------------------------*/
//    	if (strstr(pstradd,"\"idTag\"") != 0) {count++; pstradd += 9; }
//    	else {  break; }
    	/*----------------------------------------------------------------------------------------------------------*/
    }
    /*----------------------------------------------------------------------------------------------------------*/
    if(count != 0)
    {
    	// printf("\r\n<----Total RFID Found %u---->\r\n",count);
    	 return 1;
    }
    else { }
    /*----------------------------------------------------------------------------------------------------------*/
	return 0;
}
/****************************************************************************************************************************************/
/*******************************************Update Differential Authentication  List ****************************************************/
/****************************************************************************************************************************************/
uint8_t UpdateDifferentialAuthList(char *data)
{
	time_t exptime;
	uint8_t len = 0, rfidcount = 0, newrfidcount = 0, oldrfidcount = 0;

	/*----------------------------------------------------------------------------------------------------------*/
	char *pstradd = strstr(data,"\"idTag\"");

    for(uint8_t z = 0; z < LOCAL_LIST_COUNT; z++)
    {
    	char temprfidbuff[20] = {0};

    	/*----------------------------------------------------------------------------------------------------------*/
    	if (strstr(pstradd,"\"idTag\"") != 0)
    	{
    		rfidcount++;
        	pstradd = strstr(pstradd,"\"idTag\"");  pstradd += 9;
    		sprintf(temprfidbuff,"%.19s",pstradd);     // Get RFID tag number
    		for (uint8_t x = 0;x<20;x++) { if(temprfidbuff[x] == '"') { temprfidbuff[x]  = 0;   break; }  }
    		len = strlen(temprfidbuff);

    		/*----------------------------------------------------------------------------------------------------------*/
    		if(CheckLocalList((char *)temprfidbuff) == 0)
    		{
        		if(len != 0)
        		{
        			if(strstr(pstradd,"\"expiryDate\"") != 0)                // Get RFID expiry date and time
        			{
        				pstradd = strstr(pstradd,"expiryDate");
        				struct tm extime;
        				pstradd = pstradd+15;
        				/*----------------------------------------------------------------------------------------------------------*/
        				if(sscanf(pstradd,"%2d-%2d-%2dT%2d:%2d:%2d",&extime.tm_year,&extime.tm_mon,&extime.tm_mday,&extime.tm_hour,&extime.tm_min,&extime.tm_sec) == 6)
        				{
        					/*----------------------------------------------------------------------------------------------------------*/
        					extime.tm_year = extime.tm_year+100;
        					extime.tm_mon = extime.tm_mon-1;
        				    exptime = mktime(&extime);

        					char * unixtime = ctime(&exptime);
        					printf("<---- Exp Date And Time = %s",unixtime);
        					/*----------------------------------------------------------------------------------------------------------*/
        				}
        			}
//        			LocalAuthList[z].ExpTime = exptime;     // IdTag Expiry Date Update
//                	LocalAuthList[z].index = z;            // IdTag index Number
//            		LocalAuthList[z].status = Accepted;    // IdTag Status update
//            		strcpy(LocalAuthList[z].idTag,temprfidbuff);

            		if(UpdateNewIdTagInAuthListe((char *)temprfidbuff,Accepted,exptime))
            		{
            			printf("<---- New IdTag update %s ---->\n",temprfidbuff);
            			newrfidcount++;
            		}
            		else { printf("<---- IdTag list Full ---->\n"); }
        		}
    		}
    		/*----------------------------------------------------------------------------------------------------------*/
    		else
    		{
    			 printf("<---- IdTag already in authentication list %s ---->\n",temprfidbuff);
    			 oldrfidcount++;
    		}
    		/*----------------------------------------------------------------------------------------------------------*/
    	}
    	/*----------------------------------------------------------------------------------------------------------*/
    	else   	{	break;    	}
    	/*----------------------------------------------------------------------------------------------------------*/
//    	if (strstr(pstradd,"\"idTag\"") != 0) {count++; pstradd += 9; }
//    	else {  break; }
    	/*----------------------------------------------------------------------------------------------------------*/
    }
    /*----------------------------------------------------------------------------------------------------------*/
    printf("<----Total RFID  %u---->\r\n",rfidcount);
    printf("<----OLD RFID  %u---->\r\n",oldrfidcount);

    if(newrfidcount != 0) { return 1; }
    else { return 0; }
    /*----------------------------------------------------------------------------------------------------------*/
	return 0;
}
/****************************************************************************************************************************************/
/**************************************************** Update Authentication List ********************************************************/
/****************************************************************************************************************************************/
uint8_t UpdateNewIdTagInAuthListe(char * rfidtag, uint8_t status, uint32_t timeStr)
{
	for(uint8_t i =0;i<LOCAL_LIST_COUNT;i++)
	{
		if(LocalAuthList[i].status != Accepted)
		{
			LocalAuthList[i].status = status;
			LocalAuthList[i].ExpTime = status;
			strcpy(LocalAuthList[i].idTag,rfidtag);
			return 1;
		}
	}
	return 0;
}
/****************************************************************************************************************************************/
/**************************************************** Clear Auth List *******************************************************************/
/****************************************************************************************************************************************/
uint8_t ClearAuthList(void)
{
	ClearFlashAuthList();    // Clear Authentication List From Flash

	for (uint8_t i = 0;i<=LOCAL_LIST_COUNT;i++)
	{
	 if (LocalAuthList[i].idTag[0] != 0)
	 {
	  memset(LocalAuthList[i].idTag,0,20);
	  LocalAuthList[i].status = 0;
	  LocalAuthList[i].index = 0;
	  LocalAuthList[i].ExpTime = 0;
	 }
	}
    printf("<--- Authentication List Cleared --->\n");
    return 0;
}
