/*
 * ChargingProfile.c
 *
 *  Created on: Mar 30, 2023
 *      Author: Admin
 */
/*---------------------------------------------------------------------------------------------------------*/
/*---------------------------------------------------------------------------------------------------------*/
#include "main.h"
#include <time.h>

#define  NoProfile      255
#define  CLEAR          255

#define RS485LIMITDEBUG         1
#define PROFILE_FLAG_PRINTF     0     // 1->Print set un-set profile flag, 0->Do not Print set un-set profile flag
#define MINIMUM_CURRENT_LIM     0     // Before Suspended Ev it is 6
/*---------------------------------------------------------------------------------------------------------*/
/*---------------------------------------------------------------------------------------------------------*/



TypedefProfileFlags ProfileFlag;
TypedefProfileTimerFlags TimeFlag;
time_t realtime;  struct tm R_time;
/*---------------------------------------------------------------------------------------------------------*/
/*---------------------------------------------------------------------------------------------------------*/
uint32_t STimer = 0, SchedWait = 2000;   // Profile Schedule timer
uint32_t DisplayTimer = 0;

uint8_t ProfileCmd = 0;
uint8_t RS485AmpSetCmd = 0;
uint8_t LastCurrenLim = 0;
uint8_t Ch1TxProfileState = 0,Ch2TxProfileState = 0;
//uint32_t CH1TxProfileStartPeriodTimer = 0,CH2TxProfileStartPeriodTimer = 0;
/*---------------------------------------------------------------------------------------------------------*/
/*---------------------------------------------------------------------------------------------------------*/
uint8_t CPRunningProfile = NoProfile;
uint8_t Con0RunningProfile = NoProfile;
uint8_t Con1RunningProfile = NoProfile;
uint8_t Con2RunningProfile = NoProfile;

uint8_t Gun1TxProfile = NoProfile;
uint8_t Gun2TxProfile = NoProfile;

uint32_t PDTimer = 0, D0Timer = 0, D1Timer = 0, D2Timer = 0, TxPTimer1 = 0, TxPTimer2 = 0, TxTimer1 = 0, TxTimer2 = 0;

uint32_t CP_Duration = 0, PDurationGun0 = 0, PDurationGun1 = 0, PDurationGun2 = 0;  // TxdefaultProfile Duration Timer for connector 1 and 2

uint32_t CPMTimer = 0, SubCPMDuration;            // Charge Point Max profile Timer
uint32_t PeriodTimer0 = 0,StartPeriodDurConn_0;   // TxDefaultProfile Timer for Connector 0
uint32_t PeriodTimer1 = 0, StartPeriodDurConn_1;  // TxDefaultProfile Timer for Connector 1
uint32_t PeriodTimer2 = 0, StartPeriodDurConn_2;  // TxDefaultProfile Timer for Connector 2

uint8_t CPMStartPeriodCount = CLEAR, StartPeriodCount0 = CLEAR, StartPeriodCount1 = CLEAR, StartPeriodCount2 = CLEAR;
/*---------------------------------------------------------------------------------------------------------*/
/*---------------------------------------------------------------------------------------------------------*/

float L_Power = 0, CPMaxLimit = MAX_LIMIT, CPMinLimit = 1;     // Charge point max profile maximum and minimum limit
float Conn2MaxLimit = CONN2_MAX_LIMIT, Conn1MinLimit = 1, Conn2MinLimit = 1;    // Connector 1,2 default limit
extern float  Conn1MaxLimit;
float  TxDefCh0Limit = CONN1_MAX_LIMIT;    // Connector 0



/*******************************************************************************************************************/
/*************************************************** Get Total Seconds *********************************************/
/*******************************************************************************************************************/
uint32_t GetSec(char * unixtime)
{
	char strtime[25] = {0};
	char hstr[2] = {0}, mstr[2] = {0}, sstr[2] = {0};
	uint8_t hr = 0, min = 0, sec = 0;
	uint32_t totalsec = 0;

	sprintf(strtime,"%s",unixtime);

	hstr[0] = strtime[11];
	hstr[1] = strtime[12];
	mstr[0] = strtime[14];
    mstr[1] = strtime[15];
	sstr[0] = strtime[17];
    sstr[1] = strtime[18];
	hr = atoi(hstr); min = atoi(mstr); sec = atoi(sstr);
	totalsec = hr * 60;
	totalsec = totalsec+min;
	totalsec = totalsec * 60;
	totalsec = totalsec+sec;
	//printf("<--- Total Seconds = %lu, Time %u:%u:%u --->\n",totalsec,hr,min,sec);
	return totalsec;
}
/*******************************************************************************************************************/
/********************************************* Charging Profile Scheduler ******************************************/
/*******************************************************************************************************************/
void ProfileSchedulerTask(void)
{
	/*---------------------------------------------------------------------------------------------------------*/
	switch(ProfileCmd)
	{
	case CPMaxPro:                             // Connector 0 TxDefault Profile scheduler
		/*---------------------------------------------------------------------------------------------------------*/
		ChargePointMaxProfileScheduler();
		ProfileCmd = TxDefProGun0;
		/*---------------------------------------------------------------------------------------------------------*/
		break;
	case TxDefProGun0:                         // Connector 0 TxDefault Profile scheduler
		/*---------------------------------------------------------------------------------------------------------*/
		Conn0ProfileScheduler();
		ProfileCmd = TxDefProGun1;
		/*---------------------------------------------------------------------------------------------------------*/
		break;
	case TxDefProGun1:                         // Connector 1 TxDefault Profile + TxProfile scheduler
		/*---------------------------------------------------------------------------------------------------------*/
		Conn1ProfileScheduler();
		ProfileCmd = TxDefProGun2;
		/*---------------------------------------------------------------------------------------------------------*/
		break;
	case TxDefProGun2:                         // Connector 2 TxDefault Profile + TxProfile scheduler
		/*---------------------------------------------------------------------------------------------------------*/
		//Conn2ProfileScheduler();
		ProfileCmd = Chang_PWM;
		/*---------------------------------------------------------------------------------------------------------*/
		break;

	case Chang_PWM:                            // Change PWM Scheduler
		/*---------------------------------------------------------------------------------------------------------*/
		if ((HAL_GetTick() - STimer) >= 600)
		{
			SetCurrentLimitToTheAgentBoardScheduler();
			STimer = HAL_GetTick();
			ProfileCmd = 0;
		}
		ProfileCmd = CPMaxPro;
		/*---------------------------------------------------------------------------------------------------------*/
		break;
	default:  break;
	}
	/*---------------------------------------------------------------------------------------------------------*/
}
/*******************************************************************************************************************/
/************************************************* Conn0 Profile Scheduler *****************************************/
/*******************************************************************************************************************/
void Conn0ProfileScheduler(void)
{
	/*---------------------------------------------------------------------------------------------------------*/
	RTC_DateTypeDef Date; RTC_TimeTypeDef Time;                                                // Get Date And Time
	HAL_RTC_GetTime(&hrtc, &Time, RTC_FORMAT_BIN);
	HAL_RTC_GetDate(&hrtc, &Date, RTC_FORMAT_BIN);
	R_time.tm_hour = Time.Hours; R_time.tm_min = Time.Minutes; R_time.tm_sec = Time.Seconds;
	R_time.tm_mday = Date.Date; R_time.tm_mon = Date.Month; R_time.tm_year = Date.Year;
	/*---------------------------------------------------------------------------------------------------------*/
	R_time.tm_year = R_time.tm_year+100;
	R_time.tm_mon = R_time.tm_mon-1;

	realtime = mktime(&R_time);
	/*---------------------------------------------------------------------------------------------------------*/
	char * unixtime = ctime(&realtime);
	char strtime[25] = {0};
	sprintf(strtime,"%s",unixtime);
	//printf("<--- Current Date And Time = %s --->\n",strtime);
	/*---------------------------------------------------------------------------------------------------------*/
	/*Not in use right now*/
//	uint8_t weekday = 0;
//	if(strstr(strtime,"Mon") != 0){ weekday = 0;} if(strstr(strtime,"Tue") != 0){ weekday = 1;}
//	if(strstr(strtime,"Wed") != 0){ weekday = 2;} if(strstr(strtime,"Thu") != 0){ weekday = 3;}
//	if(strstr(strtime,"Fri") != 0){ weekday = 4;} if(strstr(strtime,"Sat") != 0){ weekday = 5;}
//	if(strstr(strtime,"Sun") != 0){ weekday = 6;}
	/*---------------------------------------------------------------------------------------------------------*/
	uint8_t Ch0index = 0;

	/*---------------------------------------------------------------------------------------------------------*/
//		char * unixtime = ctime(&realtime);
//		printf("<--- Profile Scheduler Current Date And Time = %s --->\n",unixtime);
	/*---------------------------------------------------------------------------------------------------------*/
	if ((Con0RunningProfile == NoProfile) && (Gun1TxProfile == NoProfile) && (Gun2TxProfile == NoProfile))      // Check TxProfile and TxDefaultProfile
	{
	    for (Ch0index = 0;Ch0index < TDPCountGun0; Ch0index++)
	    {
			switch(TxDefaultProfileCon0[Ch0index].chargingProfileKind)
			{
			case Absolute:
				/*---------------------------------------------------------------------------------------------------------*/
				uint32_t totalsec = 0; totalsec = Time.Hours * 60;  totalsec = totalsec + Time.Minutes;
				totalsec = totalsec * 60;  totalsec = totalsec + Time.Seconds;
				/*---------------------------------------------------------------------------------------------------------*/

				if (realtime >= TxDefaultProfileCon0[Ch0index].StartSchedule)
				{
					//printf("<--- TxDefaultConn0 Absolute profile %u --->\r\n",Ch2index);

					for (uint8_t i=0;i<=10;i++)
					{
						if(totalsec >= TxDefaultProfileCon0[Ch0index].StartPeriod[i])
						{
							if(TxDefaultProfileCon0[Ch0index].limit[i] == 0)  { break; }
							else {	TxDefCh0Limit = GetCurrentLimit(TxDefaultProfileCon0[Ch0index].limit[i],TxDefaultProfileCon0[Ch0index].chargingRateUnit);
							Conn2MaxLimit = Conn1MaxLimit = TxDefCh0Limit;
							}
						}
						else
						{
							printf("<--- TxDefaultConn0 Absolute profile %u, Limit = %f --->\r\n",Ch0index,Conn1MaxLimit);
						}
					}
					ProfileFlag.TxDeProConn0_Flag = SET;
				}
				/*---------------------------------------------------------------------------------------------------------*/

	    	break;
			case Recurring:

				break;
			case Relative:

				break;
			default:  break;
	    	}
	    }
	}
	/*---------------------------------------------------------------------------------------------------------*/
	if ((Con0RunningProfile != NoProfile) && (StartPeriodCount0 != CLEAR))
	{
		if ((HAL_GetTick() - D0Timer) >= (TxDefaultProfileCon0[Con0RunningProfile].duration * 1000))
		{
			/*---------------------------------------------------------------------------------------------------------*/
			Con0RunningProfile = NoProfile;    // Stop Profile
			PDurationGun1 = 0;                 // Clear Profile Duration
			StartPeriodCount0 = CLEAR;         // Clear Start Period Counter
			ProfileFlag.TxDeProConn0_Flag = RESET;

			/*---------------------------------------------------------------------------------------------------------*/
			printf("<--- Stop Connector One Profile = '%lu' --->\r\n",Ch1Req.uData);
			/*---------------------------------------------------------------------------------------------------------*/
	    }
	    /*---------------------------------------------------------------------------------------------------------*/

	    /*---------------------------------------------------------------------------------------------------------*/
	}
}
/*******************************************************************************************************************/
/************************************************* Conn1 Profile Scheduler *****************************************/
/*******************************************************************************************************************/
void Conn1ProfileScheduler(void)
{
	/*---------------------------------------------------------------------------------------------------------*/
	RTC_DateTypeDef Date; RTC_TimeTypeDef Time;                                                // Get Date And Time
	HAL_RTC_GetTime(&hrtc, &Time, RTC_FORMAT_BIN);
	HAL_RTC_GetDate(&hrtc, &Date, RTC_FORMAT_BIN);
	R_time.tm_hour = Time.Hours; R_time.tm_min = Time.Minutes; R_time.tm_sec = Time.Seconds;
	R_time.tm_mday = Date.Date; R_time.tm_mon = Date.Month; R_time.tm_year = Date.Year;
	/*---------------------------------------------------------------------------------------------------------*/
	R_time.tm_year = R_time.tm_year+100;
	R_time.tm_mon = R_time.tm_mon-1;

	realtime = mktime(&R_time);
	/*---------------------------------------------------------------------------------------------------------*/
	char * unixtime = ctime(&realtime);
	char strtime[25] = {0};
	sprintf(strtime,"%s",unixtime);
	/*---------------------------------------------------------------------------------------------------------*/
	//printf("<--- Current Date And Time = %s --->\n",strtime);
	/*---------------------------------------------------------------------------------------------------------*/
	uint8_t weekday = 0;
	if(strstr(strtime,"Mon") != 0){ weekday = 0;} if(strstr(strtime,"Tue") != 0){ weekday = 1;}
	if(strstr(strtime,"Wed") != 0){ weekday = 2;} if(strstr(strtime,"Thu") != 0){ weekday = 3;}
	if(strstr(strtime,"Fri") != 0){ weekday = 4;} if(strstr(strtime,"Sat") != 0){ weekday = 5;}
	if(strstr(strtime,"Sun") != 0){ weekday = 6;}
	/*---------------------------------------------------------------------------------------------------------*/

	if ((Con1RunningProfile == NoProfile) && (Gun1TxProfile == NoProfile))
	{
		for (uint8_t Ch1index = 0;Ch1index < TDPCountGun1;Ch1index++)
		{
			switch(TxDefaultProfileCon1[Ch1index].chargingProfileKind)
			{
			case Absolute:
				/*---------------------------------------------------------------------------------------------------------*/
				uint32_t totalsec = 0; totalsec = Time.Hours * 60;  totalsec = totalsec + Time.Minutes;
				totalsec = totalsec * 60;  totalsec = totalsec + Time.Seconds;
				/*---------------------------------------------------------------------------------------------------------*/
//				if((ProfileFlag.TxDeProConn1_Flag == SET)&&(TxDefaultProfileCon1[Ch1index].ConnectorId == 0)) {
//					ProfileFlag.TxDeProConn1_Flag = RESET;
//				}

				if (realtime >= TxDefaultProfileCon1[Ch1index].StartSchedule)
				{
					//printf("<--- TxDefaultConn1 Absolute profile %u --->\r\n",Ch2index);
					for (uint8_t i=0;i<=10;i++)
					{
						if(totalsec >= TxDefaultProfileCon1[Ch1index].StartPeriod[i])
						{
							if(TxDefaultProfileCon1[Ch1index].limit[i] == 0)  { break; }
							else {
								Conn1MaxLimit = GetCurrentLimit(TxDefaultProfileCon1[Ch1index].limit[i],TxDefaultProfileCon1[Ch1index].chargingRateUnit); }
						}
						else
						{
							//printf("<--- TxDefaultConn1 Absolute profile %u, Limit = %f --->\r\n",Ch1index,Conn1MaxLimit);
						}
					}
					ProfileFlag.TxDeProConn1_Flag = SET;
				}
				else  { }
				/*---------------------------------------------------------------------------------------------------------*/
				break;
			case Recurring:
				/*---------------------------------------------------------------------------------------------------------*/
				switch(TxDefaultProfileCon1[Ch1index].RecurrencyKind)
				{
				case Daily:

					uint32_t totalsec = 0; totalsec = Time.Hours * 60;  totalsec = totalsec + Time.Minutes;
					totalsec = totalsec * 60;  totalsec = totalsec + Time.Seconds;
					//printf("<--- TxDefaultConn1 Absolute profile %u --->\r\n",Ch2index);

					for (uint8_t i=0;i<=10;i++)
					{
						if(totalsec >= TxDefaultProfileCon1[Ch1index].StartPeriod[i])
						{
							if(TxDefaultProfileCon1[Ch1index].limit[i] == 0)  { break; }
							else {	Conn1MaxLimit = GetCurrentLimit(TxDefaultProfileCon1[Ch1index].limit[i],TxDefaultProfileCon1[Ch1index].chargingRateUnit); }
						}
						else
						{
							printf("<--- TxDefaultConn1 Absolute profile %u, Limit = %f --->\r\n",Ch1index,Conn1MaxLimit);
						}
					}
					ProfileFlag.TxDeProConn1_Flag = SET;
					/*---------------------------------------------------------------------------------------------------------*/
					break;
				case Weekly:

	    			if ((Time.Hours == 0) && (Time.Minutes == 0) && (weekday == 0))
	    			{
						/*---------------------------------------------------------------------------------------------------------*/
						PDurationGun1 = TxDefaultProfileCon1[Ch1index].duration * 1000;                 // Profile Duration
						StartPeriodCount1 = 0;                                                           // Start Schedule Period Counter
						StartPeriodDurConn_1 = TxDefaultProfileCon1[Ch1index].StartPeriod[0] * 1000;    // Get First Start Period Time
						Con1RunningProfile = Ch1index;                                                  // Current Running Profile
						D1Timer = HAL_GetTick();                                                         // For Profile Duration
						PeriodTimer1 = HAL_GetTick();                                                    // For Start Period
						ProfileFlag.TxDeProConn1_Flag = SET;                                             // Set Profile Flag
						/*---------------------------------------------------------------------------------------------------------*/
						printf("<--- Connector one TxDefault profile found   = '%u' --->\r\n",Ch1index);
						printf("<--- Current limit = '%.2f' --->\r\n",TxDefaultProfileCon1[Ch1index].limit[0]);
						break;
						/*---------------------------------------------------------------------------------------------------------*/
	    			}
	    			else
	    			{
	    				/* Write code here */

						uint32_t totalsec = 0; totalsec = Time.Hours * 60;  totalsec = totalsec + Time.Minutes;
						totalsec = totalsec * 60;  totalsec = totalsec + Time.Seconds;
						totalsec = totalsec + (weekday * 86400);
						uint32_t td = 0;
						/*---------------------------------------------------------------------------------------------------------*/
						for (uint8_t i = 0; i<SSPCount; i++)
						{
							if (TxDefaultProfileCon1[Ch1index].StartPeriod[i] < 518401) { td = TxDefaultProfileCon1[Ch1index].StartPeriod[i] + td; }
						}
						//td = td + (weekday * 86400);
						/*---------------------------------------------------------------------------------------------------------*/
						if(totalsec < td)
						{
							uint32_t pendingt = 0,killedtime = 0;  uint8_t pdcount = TxDefaultProfileCon1[Ch1index].MaxStartPeriodNum;
							pendingt = td - totalsec;
							killedtime = td - pendingt;
							for (uint8_t x = 0; x <= pdcount; x++)
							{
								/*---------------------------------------------------------------------------------------------------------*/
								if (killedtime < TxDefaultProfileCon1[Ch1index].StartPeriod[x])
								{
									uint32_t pendingstartperiodduration = TxDefaultProfileCon1[Ch1index].StartPeriod[x] - killedtime;
									uint32_t pendingduration = 0;
									if(TxDefaultProfileCon1[Ch1index].duration != 0) { pendingduration = TxDefaultProfileCon1[Ch1index].duration - killedtime;  }

									D1Timer = HAL_GetTick();                                                         // For Profile Duration
									PeriodTimer1 = HAL_GetTick();                                                    // For Start Period
									Con1RunningProfile = Ch1index;                                                  // Profile index
									ProfileFlag.TxDeProConn1_Flag = SET;                                             // Set Profile Flag
									StartPeriodCount1 = x;                                                           // Start period counter
									StartPeriodDurConn_1 = pendingstartperiodduration * 1000;                        // Complete pending duration
									PDurationGun1 = pendingduration * 1000;
									Ch1index = TDPCountGun1;

									printf("<---------------------------- Connector one start period index is = '%u'\r\n",StartPeriodCount1);
									printf("<---------------------------- Start period pending duration is = '%lu'\r\n",pendingstartperiodduration);
									printf("<---------------------------- Pending profile duration is = '%lu'\r\n",pendingduration);
									printf("<---------------------------- Profile start time = '%s'\r\n",unixtime);
									break;
								}
								/*---------------------------------------------------------------------------------------------------------*/
								else {  killedtime = killedtime - TxDefaultProfileCon1[Ch1index].StartPeriod[x];  }
								/*---------------------------------------------------------------------------------------------------------*/
							}
						}
						else  {  /*  Profile time completed */  }
	    			}
					break;
				}
				/*---------------------------------------------------------------------------------------------------------*/
				break;
			case Relative:
				/*---------------------------------------------------------------------------------------------------------*/

				/*---------------------------------------------------------------------------------------------------------*/
				break;
			default: break;
			}
			/*---------------------------------------------------------------------------------------------------------*/
			if ((realtime > TxDefaultProfileCon1[Ch1index].validTo) && (TxDefaultProfileCon1[Ch1index].validTo != 0))
			{  ClearTxDefProfile(&TxDefaultProfileCon1[Ch1index]);    printf("<---- ClearTxDefProfile Connector 1 ---->\n"); } // Clear profile

	    	/*---------------------------------------------------------------------------------------------------------*/
//		    	if ((TxDefaultProfileCon1[Ch1index].chargingProfileKind == Recurring) && (realtime >= TxDefaultProfileCon1[Ch1index].validFrom))
//		    	{  	}
	    	/*---------------------------------------------------------------------------------------------------------*/
		}
	}
	/*---------------------------------------------------------------------------------------------------------*/
	if ((Con1RunningProfile != NoProfile) && (ProfileFlag.TxDeProConn1_Flag == SET))  //(StartPeriodCount1 != CLEAR))
	{
		/*---------------------------------------------------------------------------------------------------------*/
		if (StartPeriodCount1 == CLEAR)
		{
			Conn1MaxLimit = GetCurrentLimit(CPMaxLimit/2,TxDefaultProfileCon1[Con1RunningProfile].chargingRateUnit); // CPMaxLimit/2; //TxDefaultProfileCon1[Con1RunningProfile].limit[StartPeriodCount1];
			Conn1MinLimit = GetCurrentLimit(TxDefaultProfileCon1[Con1RunningProfile].minChargingRate,TxDefaultProfileCon1[Con1RunningProfile].chargingRateUnit); // TxDefaultProfileCon1[Con1RunningProfile].minChargingRate;
		}
		/*---------------------------------------------------------------------------------------------------------*/
		else
		{
			Conn1MaxLimit = GetCurrentLimit(TxDefaultProfileCon1[Con1RunningProfile].limit[StartPeriodCount1],TxDefaultProfileCon1[Con1RunningProfile].chargingRateUnit); //TxDefaultProfileCon1[Con1RunningProfile].limit[StartPeriodCount1];
			Conn1MinLimit = GetCurrentLimit(TxDefaultProfileCon1[Con1RunningProfile].minChargingRate,TxDefaultProfileCon1[Con1RunningProfile].chargingRateUnit); //TxDefaultProfileCon1[Con1RunningProfile].minChargingRate;
		}
		/*---------------------------------------------------------------------------------------------------------*/
		if (TxDefaultProfileCon1[Con1RunningProfile].chargingRateUnit == Amp)
		{
			if (TxDefaultProfileCon1[Con1RunningProfile].limit[StartPeriodCount1] > CONN1_MAX_LIMIT)
			{
				Conn1MaxLimit = GetCurrentLimit(CPMaxLimit/2,TxDefaultProfileCon1[Con1RunningProfile].chargingRateUnit); //CPMaxLimit/2;
				Con1RunningProfile = NoProfile;    // Stop Profile
				PDurationGun1 = 0;                 // Clear Profile Duration
				StartPeriodCount1 = CLEAR;         // Clear Start Period Counter
				ProfileFlag.TxDeProConn1_Flag = RESET;
				printf("<--- Connector One Profile Cleared --->\r\n");
			}
		}
		else if (TxDefaultProfileCon1[Con1RunningProfile].chargingRateUnit == Watt)
		{
			if (TxDefaultProfileCon1[Con1RunningProfile].limit[StartPeriodCount1] > 20000)
			{
				Conn1MaxLimit = GetCurrentLimit(CPMaxLimit/2,TxDefaultProfileCon1[Con1RunningProfile].chargingRateUnit); //CPMaxLimit/2;
				Con1RunningProfile = NoProfile;    // Stop Profile
				PDurationGun1 = 0;                 // Clear Profile Duration
				StartPeriodCount1 = CLEAR;         // Clear Start Period Counter
				ProfileFlag.TxDeProConn1_Flag = RESET;
				printf("<--- Connector One Profile Cleared --->\r\n");
			}
		}

		/*---------------------------------------------------------------------------------------------------------*/
		if (((HAL_GetTick() - D1Timer) >= PDurationGun1) && (PDurationGun1 != 0))
		{
			if (StartPeriodCount1 == CLEAR)
			{
				Con1RunningProfile = NoProfile;    // Stop Profile
				PDurationGun1 = 0;                 // Clear Profile Duration
				StartPeriodCount1 = CLEAR;         // Clear Start Period Counter
				ProfileFlag.TxDeProConn1_Flag = RESET;
				printf("<---------------------------- Connector One Profile Duration completed --->\r\n");
				printf("<---------------------------- Profile End Time is = '%s' --->\r\n",unixtime);
			}
			else
			{
				PDurationGun1 = 0;                 // Clear Profile Duration
				printf("<---------------------------- Connector One Profile Duration completed --->\r\n");
			}

		}
		/*-----------------------------------------------------------*/
		if (((HAL_GetTick() - PeriodTimer1) >= StartPeriodDurConn_1) && (StartPeriodCount1 != CLEAR))
		{
			if (StartPeriodCount1 >= TxDefaultProfileCon1[Con1RunningProfile].MaxStartPeriodNum)
			{
				if (PDurationGun1 == 0)
				{
					Con1RunningProfile = NoProfile;    // Stop Profile
					PDurationGun1 = 0;                 // Clear Profile Duration
					ProfileFlag.TxDeProConn1_Flag = RESET;
				}
				StartPeriodCount1 = CLEAR;         // Clear Start Period Counter
				/*---------------------------------------------------------------------------------------------------------*/
				printf("<--- Connector One Profile Start Period End Here And The Time Is = '%s' --->\r\n",unixtime);
				/*---------------------------------------------------------------------------------------------------------*/
			}
			else
			{
				StartPeriodCount1++;
				PeriodTimer1 = HAL_GetTick();
				StartPeriodDurConn_1 = TxDefaultProfileCon1[Con1RunningProfile].StartPeriod[StartPeriodCount1] * 1000;
				/*---------------------------------------------------------------------------------------------------------*/
				printf("<--- Connector one Start Period Changed = '%u' --->\r\n",StartPeriodCount1);
				printf("<---------------------------- Profile Start Period Changed At = '%s' --->\r\n",unixtime);
				/*---------------------------------------------------------------------------------------------------------*/
			}
		}
	}
	/*---------------------------------------------------------------------------------------------------------*/
	/* Tx profile Connector 1 */
	/*---------------------------------------------------------------------------------------------------------*/
	if (Chrg1State.chargerstate == Charging)
	{
		/*---------------------------------------------------------------------------------------------------------*/
		switch(Ch1TxProfileState)
		{
		case 0:
			if (realtime >= TxProfileConn1.StartSchedule)
			{
				if ((Gun1TxProfile == NoProfile) && ((TxProfileConn1.chargingProfileKind == Relative)||(TxProfileConn1.chargingProfileKind == Absolute)))
				{
					Timers.T_CH1TxProfileStartPeriodTimer = 1;
					ProfileFlag.TxProConn1_Flag = SET;
					Gun1TxProfile = 1;
					Ch1TxProfileState++;
					printf("<---- TxProfile Start At = %s --->\n",strtime);

				}
			}
			break;
		case 1:

			if (Timers.T_CH1TxProfileStartPeriodTimer < TxProfileConn1.StartPeriod[1])
			{
				Conn1MaxLimit = GetCurrentLimit(TxProfileConn1.limit[0],TxProfileConn1.chargingRateUnit);
			}
			else if (Timers.T_CH1TxProfileStartPeriodTimer < TxProfileConn1.StartPeriod[2])
			{
				Conn1MaxLimit = GetCurrentLimit(TxProfileConn1.limit[1],TxProfileConn1.chargingRateUnit);
			}
			else if (Timers.T_CH1TxProfileStartPeriodTimer < TxProfileConn1.StartPeriod[3])
			{
				Conn1MaxLimit = GetCurrentLimit(TxProfileConn1.limit[2],TxProfileConn1.chargingRateUnit);
			}
			else if (Timers.T_CH1TxProfileStartPeriodTimer < TxProfileConn1.StartPeriod[4])
			{
				Conn1MaxLimit = GetCurrentLimit(TxProfileConn1.limit[3],TxProfileConn1.chargingRateUnit);
			}
			else if (Timers.T_CH1TxProfileStartPeriodTimer < TxProfileConn1.StartPeriod[5])
			{
				Conn1MaxLimit = GetCurrentLimit(TxProfileConn1.limit[4],TxProfileConn1.chargingRateUnit);
			}
			else if (Timers.T_CH1TxProfileStartPeriodTimer < TxProfileConn1.StartPeriod[6])
			{
				Conn1MaxLimit = GetCurrentLimit(TxProfileConn1.limit[5],TxProfileConn1.chargingRateUnit);
			}
			else if (Timers.T_CH1TxProfileStartPeriodTimer < TxProfileConn1.StartPeriod[7])
			{
				Conn1MaxLimit = GetCurrentLimit(TxProfileConn1.limit[6],TxProfileConn1.chargingRateUnit);
			}
			else if (Timers.T_CH1TxProfileStartPeriodTimer < TxProfileConn1.StartPeriod[8])
			{
				Conn1MaxLimit = GetCurrentLimit(TxProfileConn1.limit[7],TxProfileConn1.chargingRateUnit);
			}
			else
			{
				Conn1MaxLimit = GetCurrentLimit(TxProfileConn1.limit[TxProfileConn1.MaxStartPeriodNum],TxProfileConn1.chargingRateUnit);
			}


			if (TxProfileConn1.duration)
			{
				if (Timers.T_CH1TxProfileStartPeriodTimer > TxProfileConn1.duration)
				{
					Ch1TxProfileState++;
				}
			}
			break;

		case 2:
			if (Gun1TxProfile == 1) { Gun1TxProfile = NoProfile; }
			if (ProfileFlag.TxProConn1_Flag) { ProfileFlag.TxProConn1_Flag = RESET; }
			if (Timers.T_CH1TxProfileStartPeriodTimer) { Timers.T_CH1TxProfileStartPeriodTimer = 0; }

			break;

		default :
			break;

		}
		/*---------------------------------------------------------------------------------------------------------*/
		/*---------------------------------------------------------------------------------------------------------*/


//		if ((Gun1TxProfile == NoProfile) && ((TxProfileConn1.chargingProfileKind == Relative)||(TxProfileConn1.chargingProfileKind == Absolute)))
//		{
//			Gun1TxProfile = 1;
//	        Conn1MaxLimit = GetCurrentLimit(TxProfileConn1.limit[0],TxProfileConn1.chargingRateUnit);
//	        Conn1MinLimit = GetCurrentLimit(TxProfileConn1.minChargingRate,TxProfileConn1.chargingRateUnit);
//			ProfileFlag.TxProConn1_Flag = SET;
//		}
//		/*---------------------------------------------------------------------------------------------------------*/
////		else if ((Gun1TxProfile == SET) && (TxProfileConn1.limit[0] != 0))
////		{
////			//if (TxProfileConn1.limit[0] != 0)
////			{
////				Conn1MaxLimit = GetCurrentLimit(TxProfileConn1.limit[0],TxProfileConn1.chargingRateUnit); //TxProfileConn1.limit[0];
////			}
////		}
//		else if (Gun1TxProfile == SET)
//		{
//			if (TxProfileConn1.limit[0] != 0)
//			{
//
//			}
//			//if (TxProfileConn1.limit[0] != 0)
//			{
//				Conn1MaxLimit = GetCurrentLimit(TxProfileConn1.limit[0],TxProfileConn1.chargingRateUnit); //TxProfileConn1.limit[0];
//			}
//		}
//		/*---------------------------------------------------------------------------------------------------------*/
//		else if ((Gun1TxProfile == SET) && (TxProfileConn1.chargingRateUnit == 0))
//		{
//			Gun1TxProfile = NoProfile;
//			TxProfileConn1.StackLevel = 0;
//			TxProfileConn1.chargingProfileKind = 0;
//			TxProfileConn1.limit[0] = 0;
//			ProfileFlag.TxProConn1_Flag = RESET;
//		}
	}
	/*---------------------------------------------------------------------------------------------------------*/
	else if (Chrg1State.chargerstate != Charging)
	{
		if ((Gun1TxProfile != NoProfile)||(Ch1TxProfileState != 0))
		{
			Gun1TxProfile = NoProfile;
			ProfileFlag.TxProConn1_Flag = RESET;
			Ch1TxProfileState = 0;
			memset (&TxProfileConn1, 0, sizeof(TxProfileConn1));
			printf("<---- Clear TxProfile ---->");
		}
	}
}
/*******************************************************************************************************************/
/************************************************* Conn2 Profile Scheduler *****************************************/
/*******************************************************************************************************************/
//void Conn2ProfileScheduler(void)
//{
//	/*---------------------------------------------------------------------------------------------------------*/
//	RTC_DateTypeDef Date; RTC_TimeTypeDef Time;                                                // Get Date And Time
//	HAL_RTC_GetTime(&hrtc, &Time, RTC_FORMAT_BIN);
//	HAL_RTC_GetDate(&hrtc, &Date, RTC_FORMAT_BIN);
//	R_time.tm_hour = Time.Hours; R_time.tm_min = Time.Minutes; R_time.tm_sec = Time.Seconds;
//	R_time.tm_mday = Date.Date; R_time.tm_mon = Date.Month; R_time.tm_year = Date.Year;
//	/*---------------------------------------------------------------------------------------------------------*/
//	R_time.tm_year = R_time.tm_year+100;
//	R_time.tm_mon = R_time.tm_mon-1;
//
//	realtime = mktime(&R_time);
//	char * unixtime = ctime(&realtime);
//	/*---------------------------------------------------------------------------------------------------------*/
//	//printf("<--- Profile Scheduler Current Date And Time = %s --->\n",unixtime);
//	/*---------------------------------------------------------------------------------------------------------*/
//	uint8_t weekday = 0;
//	if(strstr(unixtime,"Mon") != 0){ weekday = 0;} if(strstr(unixtime,"Tue") != 0){ weekday = 1;}
//	if(strstr(unixtime,"Wed") != 0){ weekday = 2;} if(strstr(unixtime,"Thu") != 0){ weekday = 3;}
//	if(strstr(unixtime,"Fri") != 0){ weekday = 4;} if(strstr(unixtime,"Sat") != 0){ weekday = 5;}
//	if(strstr(unixtime,"Sun") != 0){ weekday = 6;}
//	/*---------------------------------------------------------------------------------------------------------*/
//
//	if ((Con2RunningProfile == NoProfile) && (Gun2TxProfile == NoProfile))
//	{
//		for (uint8_t Ch2index = 0; Ch2index < CPMPCount; Ch2index++)
//		{
//			/*---------------------------------------------------------------------------------------------------------*/
//			switch(TxDefaultProfileCon2[Ch2index].chargingProfileKind)
//			{
//			case Absolute:
//				/*---------------------------------------------------------------------------------------------------------*/
//				uint32_t totalsec = 0; totalsec = Time.Hours * 60;  totalsec = totalsec + Time.Minutes;
//				totalsec = totalsec * 60;  totalsec = totalsec + Time.Seconds;
//				/*---------------------------------------------------------------------------------------------------------*/
////				if((ProfileFlag.TxDeProConn0_Flag == SET)&&(TxDefaultProfileCon2[Ch2index].ConnectorId == 0)) {
////					ProfileFlag.TxDeProConn0_Flag = RESET;
////				}
//				if (realtime >= TxDefaultProfileCon2[Ch2index].StartSchedule)
//				{
//					//printf("<--- TxDefaultConn2 Absolute profile %u --->\r\n",Ch2index);
//					/*---------------------------------------------------------------------------------------------------------*/
//					for (uint8_t i=0;i<=10;i++)
//					{
//						if(totalsec >= TxDefaultProfileCon2[Ch2index].StartPeriod[i])
//						{
//							if(TxDefaultProfileCon2[Ch2index].limit[i] == 0)
//							{
//								break;
//							}
//							else {
//								Conn2MaxLimit = GetCurrentLimit(TxDefaultProfileCon2[Ch2index].limit[i],TxDefaultProfileCon2[Ch2index].chargingRateUnit);
//							}
//						}
//						else
//						{
//							//printf("<--- TxDefaultConn2 Absolute profile %u, Limit = %f --->\r\n",Ch2index,Conn2MaxLimit);
//						}
//					}
//					ProfileFlag.TxDeProConn2_Flag = SET;
//					/*---------------------------------------------------------------------------------------------------------*/
//				}
//				else
//				{
//
//				}
//				break;
//			case Recurring:
//				/*---------------------------------------------------------------------------------------------------------*/
//	    		switch(TxDefaultProfileCon2[Ch2index].RecurrencyKind)
//	    		{
//	    		case Daily:
//
//					if ((Time.Hours == 0) && (Time.Minutes == 0))
//					{
//						/*---------------------------------------------------------------------------------------------------------*/
//						PDurationGun2 = TxDefaultProfileCon2[Ch2index].duration * 1000;                 // Profile Duration
//						StartPeriodCount2 = 0;                                                           // Start Schedule Period Counter
//						StartPeriodDurConn_2 = TxDefaultProfileCon2[Ch2index].StartPeriod[0] * 1000;    // Get First Start Period Time
//						Con2RunningProfile = Ch2index;                                                  // Current Running Profile
//						D2Timer = HAL_GetTick();                                                         // For Profile Duration
//						PeriodTimer2 = HAL_GetTick();                                                    // For Start Period
//						ProfileFlag.TxDeProConn2_Flag = SET;                                             // Set Profile Flag
//						/*---------------------------------------------------------------------------------------------------------*/
//						printf("<--- Connector Two TxDefault profile found   = '%u' --->\r\n",Ch2index);
//						printf("<--- Current limit = '%.2f' --->\r\n",TxDefaultProfileCon2[Ch2index].limit[0]);
//						break;
//						/*---------------------------------------------------------------------------------------------------------*/
//					}
//					else
//					{
//						uint32_t totalsec = 0; totalsec = Time.Hours * 60;  totalsec = totalsec + Time.Minutes;
//						totalsec = totalsec * 60;  totalsec = totalsec + Time.Seconds;
//						uint32_t td = 0;
//						/*---------------------------------------------------------------------------------------------------------*/
//						for (uint8_t i = 0; i<SSPCount; i++)
//						{
//							if (TxDefaultProfileCon2[Ch2index].StartPeriod[i] < 86401) { td = TxDefaultProfileCon2[Ch2index].StartPeriod[i] + td; }
//						}
//
//						if(totalsec < td)
//						{
//							uint32_t pendingt = 0,killedtime = 0;  uint8_t pdcount = TxDefaultProfileCon2[Ch2index].MaxStartPeriodNum;
//							pendingt = td - totalsec;
//							killedtime = td - pendingt;
//							for (uint8_t x = 0; x <= pdcount; x++)
//							{
//								/*---------------------------------------------------------------------------------------------------------*/
//								if (killedtime < TxDefaultProfileCon2[Ch2index].StartPeriod[x])
//								{
//									uint32_t pendingstartperiodduration = TxDefaultProfileCon2[Ch2index].StartPeriod[x] - killedtime;
//									uint32_t pendingduration = 0;
//									if(TxDefaultProfileCon2[Ch2index].duration != 0) { pendingduration = TxDefaultProfileCon2[Ch2index].duration - killedtime;  }
//
//									D2Timer = HAL_GetTick();                                                         // For Profile Duration
//									PeriodTimer2 = HAL_GetTick();                                                    // For Start Period
//									Con2RunningProfile = Ch2index;                                                  // Profile index
//									ProfileFlag.TxDeProConn2_Flag = SET;                                             // Set Profile Flag
//									StartPeriodCount2 = x;                                                           // Start period counter
//									StartPeriodDurConn_2 = pendingstartperiodduration * 1000;                        // Complete pending duration
//									PDurationGun2 = pendingduration * 1000;
//									Ch2index = TDPCountGun2;
//
//									printf("<---------------------------- Connector two start period index is = '%u'\r\n",StartPeriodCount2);
//									printf("<---------------------------- Start period pending duration is = '%lu'\r\n",pendingstartperiodduration);
//									printf("<---------------------------- Pending profile duration is = '%lu'\r\n",pendingduration);
//									printf("<---------------------------- Profile start time = '%s'\r\n",unixtime);
//									break;
//								}
//								/*---------------------------------------------------------------------------------------------------------*/
//								else {  killedtime = killedtime - TxDefaultProfileCon2[Ch2index].StartPeriod[x];  }
//								/*---------------------------------------------------------------------------------------------------------*/
//							}
//						}
//						else  {  /*  Profile time completed */  }
//					}
//					/*---------------------------------------------------------------------------------------------------------*/
//	    			break;
//	    		case Weekly:
//
//					if ((Time.Hours == 0) && (Time.Minutes == 0) && (weekday == 0))
//					{
//						/*---------------------------------------------------------------------------------------------------------*/
//						PDurationGun2 = TxDefaultProfileCon2[Ch2index].duration * 1000;                 // Profile Duration
//						StartPeriodCount2 = 0;                                                           // Start Schedule Period Counter
//						StartPeriodDurConn_2 = TxDefaultProfileCon2[Ch2index].StartPeriod[0] * 1000;    // Get First Start Period Time
//						Con2RunningProfile = Ch2index;                                                  // Current Running Profile
//						D2Timer = HAL_GetTick();                                                         // For Profile Duration
//						PeriodTimer2 = HAL_GetTick();                                                    // For Start Period
//						ProfileFlag.TxDeProConn2_Flag = SET;                                             // Set Profile Flag
//						/*---------------------------------------------------------------------------------------------------------*/
//						printf("<--- Connector Two TxDefault profile found   = '%u' --->\r\n",Ch2index);
//						printf("<--- Current limit = '%.2f' --->\r\n",TxDefaultProfileCon2[Ch2index].limit[0]);
//						break;
//						/*---------------------------------------------------------------------------------------------------------*/
//					}
//					else
//					{
//						uint32_t totalsec = 0; totalsec = Time.Hours * 60;  totalsec = totalsec + Time.Minutes;
//						totalsec = totalsec * 60;  totalsec = totalsec + Time.Seconds; totalsec = totalsec + (weekday * 86400);
//						uint32_t td = 0;
//						/*---------------------------------------------------------------------------------------------------------*/
//						for (uint8_t i = 0; i<SSPCount; i++)
//						{
//							if (TxDefaultProfileCon2[Ch2index].StartPeriod[i] < 518401) { td = TxDefaultProfileCon2[Ch2index].StartPeriod[i] + td; }
//						}
//
//						if(totalsec < td)
//						{
//							uint32_t pendingt = 0,killedtime = 0;  uint8_t pdcount = TxDefaultProfileCon2[Ch2index].MaxStartPeriodNum;
//							pendingt = td - totalsec;
//							killedtime = td - pendingt;
//							for (uint8_t x = 0; x <= pdcount; x++)
//							{
//								/*---------------------------------------------------------------------------------------------------------*/
//								if (killedtime < TxDefaultProfileCon2[Ch2index].StartPeriod[x])
//								{
//									uint32_t pendingstartperiodduration = TxDefaultProfileCon2[Ch2index].StartPeriod[x] - killedtime;
//									uint32_t pendingduration = 0;
//									if(TxDefaultProfileCon2[Ch2index].duration != 0) { pendingduration = TxDefaultProfileCon2[Ch2index].duration - killedtime;  }
//
//									D2Timer = HAL_GetTick();                                                         // For Profile Duration
//									PeriodTimer2 = HAL_GetTick();                                                    // For Start Period
//									Con2RunningProfile = Ch2index;                                                   // Profile index
//									ProfileFlag.TxDeProConn2_Flag = SET;                                             // Set Profile Flag
//									StartPeriodCount2 = x;                                                           // Start period counter
//									StartPeriodDurConn_2 = pendingstartperiodduration * 1000;                        // Complete pending duration
//									PDurationGun2 = pendingduration * 1000;
//									Ch2index = TDPCountGun2;
//
//									printf("<---------------------------- Connector two start period index is = '%u'\r\n",StartPeriodCount2);
//									printf("<---------------------------- Start period pending duration is = '%lu'\r\n",pendingstartperiodduration);
//									printf("<---------------------------- Pending profile duration is = '%lu'\r\n",pendingduration);
//									printf("<---------------------------- Profile start time = '%s'\r\n",unixtime);
//									break;
//								}
//								/*---------------------------------------------------------------------------------------------------------*/
//								else {  killedtime = killedtime - TxDefaultProfileCon2[Ch2index].StartPeriod[x];  }
//								/*---------------------------------------------------------------------------------------------------------*/
//							}
//						}
//						else  {  /*  Profile time completed */  }
//					}
//	    			break;
//	    		}
//				break;
//				/*---------------------------------------------------------------------------------------------------------*/
//			case Relative:
//				/*---------------------------------------------------------------------------------------------------------*/
//				totalsec = 0; totalsec = Time.Hours * 60;  totalsec = totalsec + Time.Minutes;
//				totalsec = totalsec * 60;  totalsec = totalsec + Time.Seconds;
//				/*---------------------------------------------------------------------------------------------------------*/
////				if((ProfileFlag.TxDeProConn0_Flag == SET)&&(TxDefaultProfileCon2[Ch2index].ConnectorId == 0)) {
////					ProfileFlag.TxDeProConn0_Flag = RESET;
////				}
//				if (realtime >= TxDefaultProfileCon2[Ch2index].StartSchedule)
//				{
//					//printf("<--- TxDefaultConn2 Absolute profile %u --->\r\n",Ch2index);
//					/*---------------------------------------------------------------------------------------------------------*/
//					for (uint8_t i=0;i<=10;i++)
//					{
//						if(totalsec >= TxDefaultProfileCon2[Ch2index].StartPeriod[i])
//						{
//							if(TxDefaultProfileCon2[Ch2index].limit[i] == 0)
//							{
//								break;
//							}
//							else {
//								Conn2MaxLimit = GetCurrentLimit(TxDefaultProfileCon2[Ch2index].limit[i],TxDefaultProfileCon2[Ch2index].chargingRateUnit);
//							}
//						}
//						else
//						{
//							//printf("<--- TxDefaultConn2 Absolute profile %u, Limit = %f --->\r\n",Ch2index,Conn2MaxLimit);
//						}
//					}
//					ProfileFlag.TxDeProConn2_Flag = SET;
//					/*---------------------------------------------------------------------------------------------------------*/
//				}
//				else
//				{
//
//				}
//				break;
//			default :  break;
//			}
//			/*---------------------------------------------------------------------------------------------------------*/
//			if ((realtime > TxDefaultProfileCon2[Ch2index].validTo) && (TxDefaultProfileCon2[Ch2index].validTo != 0))
//			{  ClearTxDefProfile(&TxDefaultProfileCon2[Ch2index]);  printf("<---- ClearTxDefProfile Connector 2 ---->\n"); }   // Clear profile
//			/*---------------------------------------------------------------------------------------------------------*/
//		}
//	}
//	/*---------------------------------------------------------------------------------------------------------*/
////	if ((Con2RunningProfile != NoProfile) && (StartPeriodCount2 != CLEAR))
////	{
////		/*---------------------------------------------------------------------------------------------------------*/
////		if (StartPeriodCount2 == CLEAR)
////		{
////			Conn2MaxLimit = GetCurrentLimit(CPMaxLimit/2,TxDefaultProfileCon2[Con2RunningProfile].chargingRateUnit);
////			Conn2MinLimit = GetCurrentLimit(TxDefaultProfileCon2[Con2RunningProfile].minChargingRate,TxDefaultProfileCon2[Con2RunningProfile].chargingRateUnit); //TxDefaultProfileCon2[Con2RunningProfile].minChargingRate;
////		}
////		/*---------------------------------------------------------------------------------------------------------*/
////		else
////		{
////			Conn2MaxLimit = GetCurrentLimit(TxDefaultProfileCon2[Con2RunningProfile].limit[StartPeriodCount2],TxDefaultProfileCon2[Con2RunningProfile].chargingRateUnit);
////			Conn2MinLimit = GetCurrentLimit(TxDefaultProfileCon2[Con2RunningProfile].minChargingRate,TxDefaultProfileCon2[Con2RunningProfile].chargingRateUnit);
////		}
////		/*---------------------------------------------------------------------------------------------------------*/
//////			if (TxDefaultProfileCon2[Con2RunningProfile].limit[StartPeriodCount2] > CONN2_MAX_LIMIT)
//////			{
//////				Conn2MaxLimit = GetCurrentLimit(CPMaxLimit/2,TxDefaultProfileCon2[Con2RunningProfile].chargingRateUnit);
//////				Con2RunningProfile = NoProfile;    // Stop Profile
//////				PDurationGun2 = 0;                 // Clear Profile Duration
//////				StartPeriodCount2 = CLEAR;         // Clear Start Period Counter
//////				ProfileFlag.TxDeProConn2_Flag = RESET;
//////				printf("<--- End of Connector Two Profile = '%lu' --->\r\n",Ch2Req.uData);
//////				printf("<--- Connector Two Profile Cleared --->\r\n");
//////			}
////		if (TxDefaultProfileCon2[Con2RunningProfile].chargingRateUnit == Amp)
////		{
////			if (TxDefaultProfileCon2[Con2RunningProfile].limit[StartPeriodCount2] > CONN1_MAX_LIMIT)
////			{
////				Conn2MaxLimit = GetCurrentLimit(CPMaxLimit/2,TxDefaultProfileCon2[Con2RunningProfile].chargingRateUnit);
////				Con2RunningProfile = NoProfile;    // Stop Profile
////				PDurationGun2 = 0;                 // Clear Profile Duration
////				StartPeriodCount2 = CLEAR;         // Clear Start Period Counter
////				ProfileFlag.TxDeProConn2_Flag = RESET;
////				printf("<--- End of Connector Two Profile = '%lu' --->\r\n",Ch2Req.uData);
////				printf("<--- Connector Two Profile Cleared --->\r\n");
////			}
////		}
////		else if (TxDefaultProfileCon2[Con2RunningProfile].chargingRateUnit == Watt)
////		{
////			if (TxDefaultProfileCon2[Con2RunningProfile].limit[StartPeriodCount2] > 20000)
////			{
////				Conn2MaxLimit = GetCurrentLimit(CPMaxLimit/2,TxDefaultProfileCon2[Con2RunningProfile].chargingRateUnit);
////				Con2RunningProfile = NoProfile;    // Stop Profile
////				PDurationGun2 = 0;                 // Clear Profile Duration
////				StartPeriodCount2 = CLEAR;         // Clear Start Period Counter
////				ProfileFlag.TxDeProConn2_Flag = RESET;
////				printf("<--- End of Connector Two Profile = '%lu' --->\r\n",Ch2Req.uData);
////				printf("<--- Connector Two Profile Cleared --->\r\n");
////			}
////		}
////		/*---------------------------------------------------------------------------------------------------------*/
////		if (((HAL_GetTick() - D2Timer) >= PDurationGun2) && (PDurationGun2 != 0))
////		{
////			Conn2MaxLimit = DefaultPWMGun2;
////			Con2RunningProfile = NoProfile;    // Stop Profile
////			PDurationGun2 = 0;                 // Clear Profile Duration
////			StartPeriodCount2 = CLEAR;         // Clear Start Period Counter
////			ProfileFlag.TxDeProConn2_Flag = RESET;
////			printf("<--- End of Connector Two Profile = '%lu' --->\r\n",Ch2Req.uData);
////			printf("<--- Connector One Profile Duration completed --->\r\n");
////		}
////		/*---------------------------------------------------------------------------------------------------------*/
////		else if (((HAL_GetTick() - PeriodTimer2) >= StartPeriodDurConn_2) && (StartPeriodCount2 != CLEAR))
////		{
////			if (StartPeriodCount2 >= TxDefaultProfileCon2[Con2RunningProfile].MaxStartPeriodNum)
////			{
////				if (PDurationGun2 == 0)
////				{
////					Con2RunningProfile = NoProfile;    // Stop Profile
////					PDurationGun2 = 0;                 // Clear Profile Duration
////					ProfileFlag.TxDeProConn2_Flag = RESET;
////				}
////
////				StartPeriodCount2 = CLEAR;         // Clear Start Period Counter
////				printf("<--- Connector Two Profile End Here --->\r\n");
////			}
////			else
////			{
////				StartPeriodCount2++;
////				PeriodTimer2 = HAL_GetTick();
////				StartPeriodDurConn_2 = TxDefaultProfileCon2[Con2RunningProfile].StartPeriod[StartPeriodCount2] * 1000;
////				/*---------------------------------------------------------------------------------------------------------*/
////				printf("<--- Connector Two Start period  Changed = '%u' --->\r\n",StartPeriodCount2);
////				printf("<---------------------------- Profile Start Period Changed At = '%s' --->\r\n",unixtime);
////				/*---------------------------------------------------------------------------------------------------------*/
////			}
////		}
////	}
//	/*---------------------------------------------------------------------------------------------------------*/
//	/* Tx profile Connector 2 */
//	/*---------------------------------------------------------------------------------------------------------*/
//	if (Chrg2State.chargerstate == Charging)
//	{
//
//		switch(Ch2TxProfileState)
//		{
//		case 0:
//			if (realtime >= TxProfileConn2.StartSchedule)
//			{
//				if ((Gun2TxProfile == NoProfile) && ((TxProfileConn2.chargingProfileKind == Relative)||(TxProfileConn2.chargingProfileKind == Absolute)))
//				{
//					Timers.T_CH2TxProfileStartPeriodTimer = 1;
//					ProfileFlag.TxProConn2_Flag = SET;
//					Gun2TxProfile = 1;
//					Ch2TxProfileState++;
//					printf("<---- TxProfile Start At = %s --->\n",unixtime);
//
//				}
//			}
//			break;
//		case 1:
//
//			if (Timers.T_CH2TxProfileStartPeriodTimer < TxProfileConn2.StartPeriod[1])
//			{
//				Conn2MaxLimit = GetCurrentLimit(TxProfileConn2.limit[0],TxProfileConn2.chargingRateUnit);
//			}
//			else if (Timers.T_CH2TxProfileStartPeriodTimer < TxProfileConn2.StartPeriod[2])
//			{
//				Conn2MaxLimit = GetCurrentLimit(TxProfileConn2.limit[1],TxProfileConn2.chargingRateUnit);
//			}
//			else if (Timers.T_CH2TxProfileStartPeriodTimer < TxProfileConn2.StartPeriod[3])
//			{
//				Conn2MaxLimit = GetCurrentLimit(TxProfileConn2.limit[2],TxProfileConn2.chargingRateUnit);
//			}
//			else if (Timers.T_CH2TxProfileStartPeriodTimer < TxProfileConn2.StartPeriod[4])
//			{
//				Conn2MaxLimit = GetCurrentLimit(TxProfileConn2.limit[3],TxProfileConn2.chargingRateUnit);
//			}
//			else if (Timers.T_CH2TxProfileStartPeriodTimer < TxProfileConn2.StartPeriod[5])
//			{
//				Conn2MaxLimit = GetCurrentLimit(TxProfileConn2.limit[4],TxProfileConn2.chargingRateUnit);
//			}
//			else if (Timers.T_CH2TxProfileStartPeriodTimer < TxProfileConn2.StartPeriod[6])
//			{
//				Conn2MaxLimit = GetCurrentLimit(TxProfileConn2.limit[5],TxProfileConn2.chargingRateUnit);
//			}
//			else if (Timers.T_CH2TxProfileStartPeriodTimer < TxProfileConn2.StartPeriod[7])
//			{
//				Conn2MaxLimit = GetCurrentLimit(TxProfileConn2.limit[6],TxProfileConn2.chargingRateUnit);
//			}
//			else if (Timers.T_CH2TxProfileStartPeriodTimer < TxProfileConn2.StartPeriod[8])
//			{
//				Conn2MaxLimit = GetCurrentLimit(TxProfileConn2.limit[7],TxProfileConn2.chargingRateUnit);
//			}
//			else
//			{
//				Conn2MaxLimit = GetCurrentLimit(TxProfileConn2.limit[TxProfileConn2.MaxStartPeriodNum],TxProfileConn2.chargingRateUnit);
//			}
//
//
//			if (TxProfileConn2.duration)
//			{
//				if (Timers.T_CH2TxProfileStartPeriodTimer > TxProfileConn2.duration)
//				{
//					Ch2TxProfileState++;
//				}
//			}
//			break;
//
//		case 2:
//			if (Gun2TxProfile == 1) { Gun2TxProfile = NoProfile; }
//			if (ProfileFlag.TxProConn2_Flag) { ProfileFlag.TxProConn2_Flag = RESET; }
//			if (Timers.T_CH2TxProfileStartPeriodTimer) { Timers.T_CH2TxProfileStartPeriodTimer = 0; }
//
//			break;
//
//		default :
//			break;
//
//		}
////		if((Gun2TxProfile == NoProfile) && ((TxProfileConn2.chargingProfileKind == Relative) || (TxProfileConn2.chargingProfileKind == Absolute)))
////		{
////			Gun2TxProfile = 1;
////	        Conn2MaxLimit = GetCurrentLimit(TxProfileConn2.limit[0],TxProfileConn2.chargingRateUnit);
////	        Conn2MinLimit = GetCurrentLimit(TxProfileConn2.minChargingRate,TxProfileConn2.chargingRateUnit); //TxProfileConn2.minChargingRate;
////			ProfileFlag.TxProConn2_Flag = SET;
////		}
////		else if ((Gun2TxProfile == SET) && (TxProfileConn2.limit[0] != 0))    // (Conn2MaxLimit != TxProfileConn2.limit[0])
////		{
////			//if (TxProfileConn2.limit[0] != 0)
////			{
////				Conn2MaxLimit = GetCurrentLimit(TxProfileConn2.limit[0],TxProfileConn2.chargingRateUnit); // TxProfileConn2.limit[0];
////			}
////		}
////		else if ((Gun2TxProfile == SET) && (TxProfileConn2.chargingRateUnit == 0))
////		{
////			Gun2TxProfile = NoProfile;
////			TxProfileConn2.StackLevel = 0;
////			TxProfileConn2.chargingProfileKind = 0;
////			TxProfileConn2.limit[0] = 0;
////			ProfileFlag.TxProConn2_Flag = RESET;
////		}
//	}
//	/*---------------------------------------------------------------------------------------------------------*/
//	else if (Chrg2State.chargerstate != Charging)
//	{
//
//		if ((Gun2TxProfile != NoProfile)||(Ch2TxProfileState != 0))
//		{
//			Gun2TxProfile = NoProfile;
//			ProfileFlag.TxProConn2_Flag = RESET;
//			Ch2TxProfileState = 0;
//			memset (&TxProfileConn2, 0, sizeof(TxProfileConn2));
//			printf("<---- Clear TxProfile ---->");
//		}
////		Gun2TxProfile = NoProfile;
////		TxProfileConn2.StackLevel = 0;
////		TxProfileConn2.chargingProfileKind = 0;
////		TxProfileConn2.limit[0] = 0;
////
////		ProfileFlag.TxProConn2_Flag = RESET;
//	}
//	/*---------------------------------------------------------------------------------------------------------*/
//}
/*******************************************************************************************************************/
/******************************************* Charge PointMax Profile Scheduler *************************************/
/*******************************************************************************************************************/
void ChargePointMaxProfileScheduler(void)
{
	/*---------------------------------------------------------------------------------------------------------*/
	RTC_DateTypeDef Date; RTC_TimeTypeDef Time;                                                // Get Date And Time
	HAL_RTC_GetTime(&hrtc, &Time, RTC_FORMAT_BIN);
	HAL_RTC_GetDate(&hrtc, &Date, RTC_FORMAT_BIN);
	R_time.tm_hour = Time.Hours; R_time.tm_min = Time.Minutes; R_time.tm_sec = Time.Seconds;
	R_time.tm_mday = Date.Date; R_time.tm_mon = Date.Month; R_time.tm_year = Date.Year;
	/*---------------------------------------------------------------------------------------------------------*/
	R_time.tm_year = R_time.tm_year+100;
	R_time.tm_mon = R_time.tm_mon-1;

	realtime = mktime(&R_time);
	/*---------------------------------------------------------------------------------------------------------*/
	//uint8_t cpindex = 0;

	/*---------------------------------------------------------------------------------------------------------*/
	 char * unixtime = ctime(&realtime);
	//	 printf("<--- Current Date = %d/%d/%2d Time = %d:%d --->\r\n",Date.Date,Date.Month,Date.Year,Time.Hours,Time.Minutes);
	//	 printf("<--- Profile Scheduler Current Date And Time = %s",unixtime);
	/*---------------------------------------------------------------------------------------------------------*/
	uint8_t weekday = 0;
	if(strstr(unixtime,"Mon") != 0){ weekday = 0;} if(strstr(unixtime,"Tue") != 0){ weekday = 1;}
	if(strstr(unixtime,"Wed") != 0){ weekday = 2;} if(strstr(unixtime,"Thu") != 0){ weekday = 3;}
	if(strstr(unixtime,"Fri") != 0){ weekday = 4;} if(strstr(unixtime,"Sat") != 0){ weekday = 5;}
	if(strstr(unixtime,"Sun") != 0){ weekday = 6;}
	/*---------------------------------------------------------------------------------------------------------*/

	if (CPRunningProfile == NoProfile)
	{
		for (uint8_t cpindex = 0; cpindex < CPMPCount; cpindex++)
		{
			switch(CP_MaxProfile[cpindex].chargingProfileKind)
			{
			case Absolute:

				/*---------------------------------------------------------------------------------------------------------*/
				uint32_t totalsec = 0; totalsec = Time.Hours * 60;  totalsec = totalsec + Time.Minutes;
				totalsec = totalsec * 60;  totalsec = totalsec + Time.Seconds;
				/*---------------------------------------------------------------------------------------------------------*/
//				if((ProfileFlag.CPMPro_Flag == SET)&&(CP_MaxProfile[Ch2index].ConnectorId == 0)) {
//					ProfileFlag.CPMPro_Flag = RESET;
//				}
				if (realtime >= CP_MaxProfile[cpindex].StartSchedule)
				{
					//printf("<--- CP_MaxProfile Absolute profile %u --->\r\n",Ch2index);
					/*---------------------------------------------------------------------------------------------------------*/
					for (uint8_t i=0;i<=10;i++)
					{
						if(totalsec >= CP_MaxProfile[cpindex].StartPeriod[i])
						{
							if(CP_MaxProfile[cpindex].limit[i] == 0)
							{
								break;
							}
							else {
								CPMaxLimit = GetCurrentLimit(CP_MaxProfile[cpindex].limit[i],CP_MaxProfile[cpindex].chargingRateUnit);
							}
						}
						else
						{
							//printf("<--- CP_MaxProfile Absolute profile %u, Limit = %f --->\r\n",Ch2index,Conn2MaxLimit);
						}
					}
					ProfileFlag.CPMPro_Flag = SET;
					/*---------------------------------------------------------------------------------------------------------*/
				}
				else
				{

				}

//				////////////////////////////////////
//				if (realtime == CP_MaxProfile[cpindex].StartSchedule)
//				{
//					CP_Duration = 0; //CP_MaxProfile[cpindex].duration * 1000;
//					PDTimer = HAL_GetTick();
//					CPMTimer = HAL_GetTick();
//					CPRunningProfile = cpindex;
//					CPMStartPeriodCount = 0;
//					ProfileFlag.CPMPro_Flag = SET;
//
//					SubCPMDuration = CP_MaxProfile[cpindex].StartPeriod[CPMStartPeriodCount] * 1000;
//
//					printf("<--- Charge point max profile found = '%u' --->\r\n",cpindex);
//					printf("<--- Total power limit = '%f' --->\r\n",CP_MaxProfile[cpindex].limit[0]);
//					break;
//				}
//				else
//				{
//					uint32_t td = 0;
//					uint32_t temptd = 0;
//					for (uint8_t i = 0;i<SSPCount;i++)
//					{
//						if (CP_MaxProfile[cpindex].StartPeriod[i] < 86410)  //86410
//						{ td = CP_MaxProfile[cpindex].StartPeriod[i] + td;  }
//					}
//					temptd = CP_MaxProfile[cpindex].StartSchedule + td; // Get total time of all periods
//
//					if ((realtime > CP_MaxProfile[cpindex].StartSchedule) && (realtime < temptd))
//					{
//						uint32_t pendingtime = 0,killedtime = 0;
//						//uint8_t pdcount = CP_MaxProfile[cpindex].MaxStartPeriodNum;
//						pendingtime = temptd-realtime;
//						killedtime = td - pendingtime;
//						for (uint8_t x = 0; x<8; x++)
//						{
//							if (killedtime < CP_MaxProfile[cpindex].StartPeriod[x])
//							{
//
//								uint32_t pendingstartperiodduration = CP_MaxProfile[cpindex].StartPeriod[x] - killedtime;
//								uint32_t pendingduration = CP_MaxProfile[cpindex].StartSchedule - killedtime;
//
//								printf("<---------------------------- Max limit = '%.2f' --->\r\n",CP_MaxProfile[cpindex].limit[x]);
//								printf("<---------------------------- start period index is  = '%u' --->\r\n",x);
//								printf("<---------------------------- start period pending duration is  = '%lu' --->\r\n",pendingstartperiodduration);
//								//CP_Duration = CP_MaxProfile[cpindex].duration * 1000;
//								PDTimer = HAL_GetTick();
//								CPMTimer = HAL_GetTick();
//								CPRunningProfile = cpindex;               // Profile index
//								ProfileFlag.CPMPro_Flag = SET;
//								CPMStartPeriodCount = x;                  // Start period counter
//								SubCPMDuration = pendingstartperiodduration * 1000;  // Complete pending duration
//								CP_Duration = pendingduration * 1000;
//								cpindex = CPMPCount;
//								break;
//							}
//							else { killedtime = killedtime - CP_MaxProfile[cpindex].StartPeriod[x];	}
//						}
//					}
//					else
//					{
//						// Profile time completed
//					}
//				}
				break;
			case Recurring:
	    		if (CP_MaxProfile[cpindex].RecurrencyKind == Daily)
				{
	    			if ((Time.Hours == 0) && (Time.Minutes == 0))
	    			{
						CP_Duration = 0; //CP_MaxProfile[cpindex].duration * 1000;  // todo
						PDTimer = HAL_GetTick();
						CPMTimer = HAL_GetTick();
						CPRunningProfile = cpindex;
						CPMStartPeriodCount = 0;
						ProfileFlag.CPMPro_Flag = SET;

						SubCPMDuration = CP_MaxProfile[cpindex].StartPeriod[CPMStartPeriodCount] * 1000;

						printf("<--- Charge point max profile found = '%u' --->\r\n",cpindex);
						printf("<--- Total power limit = '%f' --->\r\n",CP_MaxProfile[cpindex].limit[0]);
						break;
	    			}
	    			else
	    			{
	    				uint32_t totalsec = 0; totalsec = Time.Hours * 60;  totalsec = totalsec + Time.Minutes;
	    				totalsec = totalsec * 60;  totalsec = totalsec + Time.Seconds;
	    				uint32_t td = 0;

						for (uint8_t i = 0;i<SSPCount;i++)
						{
							if (CP_MaxProfile[cpindex].StartPeriod[i] < 86410)    {
								td = CP_MaxProfile[cpindex].StartPeriod[i] + td;
							}
						}
						if (totalsec < td)
						{
							uint32_t pendingtime = 0,killedtime = 0;  //uint8_t pdcount = CP_MaxProfile[cpindex].MaxStartPeriodNum;

							pendingtime = td - totalsec;
							killedtime = td - pendingtime;
							for (uint8_t x = 0; x<8; x++)
							{
								if (killedtime < CP_MaxProfile[cpindex].StartPeriod[x])
								{

									uint32_t pendingstartperiodduration = CP_MaxProfile[cpindex].StartPeriod[x] - killedtime;
									uint32_t pendingduration = CP_MaxProfile[cpindex].StartSchedule - killedtime;

									printf("<---------------------------- Max limit = '%.2f' --->\r\n",CP_MaxProfile[cpindex].limit[x]);
									printf("<---------------------------- start period index is  = '%u' --->\r\n",x);
									printf("<---------------------------- start period pending duration is  = '%lu' --->\r\n",pendingstartperiodduration);
									//CP_Duration = CP_MaxProfile[cpindex].duration * 1000;
									PDTimer = HAL_GetTick();
									CPMTimer = HAL_GetTick();
									CPRunningProfile = cpindex;               // Profile index
									ProfileFlag.CPMPro_Flag = SET;
									CPMStartPeriodCount = x;                  // Start period counter
									SubCPMDuration = pendingstartperiodduration * 1000;  // Complete pending duration
									CP_Duration = pendingduration * 1000;
									cpindex = CPMPCount;
									break;
								}
								else { killedtime = killedtime - CP_MaxProfile[cpindex].StartPeriod[x]; }
							}
						}
						else  {  /*  Profile time completed */  }
	    			}
				}
	    		else if (CP_MaxProfile[cpindex].RecurrencyKind == Weekly)
				{
	    			if ((Time.Hours == 0) && (Time.Minutes == 0) && (weekday == 1))
	    			{
						CP_Duration = 0; //CP_MaxProfile[cpindex].duration * 1000;  // todo
						PDTimer = HAL_GetTick();
						CPMTimer = HAL_GetTick();
						CPRunningProfile = cpindex;
						CPMStartPeriodCount = 0;
						ProfileFlag.CPMPro_Flag = SET;

						SubCPMDuration = CP_MaxProfile[cpindex].StartPeriod[CPMStartPeriodCount] * 1000;

						printf("<--- Charge point max profile found = '%u' --->\r\n",cpindex);
						printf("<--- Total power limit = '%f' --->\r\n",CP_MaxProfile[cpindex].limit[0]);
						break;
	    			}
	    			else
	    			{
	    				uint32_t totalsec = 0; totalsec = Time.Hours * 60;  totalsec = totalsec + Time.Minutes;
	    				totalsec = totalsec * 60;  totalsec = totalsec + Time.Seconds; totalsec = totalsec + (weekday * 86400);
	    				uint32_t td = 0;

						for (uint8_t i = 0;i<SSPCount;i++)
						{
							if (CP_MaxProfile[cpindex].StartPeriod[i] < 518401)    {
								td = CP_MaxProfile[cpindex].StartPeriod[i] + td;
							}
						}
						if (totalsec < td)
						{
							uint32_t pendingtime = 0,killedtime = 0;  //uint8_t pdcount = CP_MaxProfile[cpindex].MaxStartPeriodNum;

							pendingtime = td - totalsec;
							killedtime = td - pendingtime;
							for (uint8_t x = 0; x<8; x++)
							{
								if (killedtime < CP_MaxProfile[cpindex].StartPeriod[x])
								{
									uint32_t pendingstartperiodduration = CP_MaxProfile[cpindex].StartPeriod[x] - killedtime;
									uint32_t pendingduration = CP_MaxProfile[cpindex].StartSchedule - killedtime;

									printf("<---------------------------- Max limit = '%.2f' --->\r\n",CP_MaxProfile[cpindex].limit[x]);
									printf("<---------------------------- start period index is  = '%u' --->\r\n",x);
									printf("<---------------------------- start period pending duration is  = '%lu' --->\r\n",pendingstartperiodduration);
									//CP_Duration = CP_MaxProfile[cpindex].duration * 1000;
									PDTimer = HAL_GetTick();
									CPMTimer = HAL_GetTick();
									CPRunningProfile = cpindex;               // Profile index
									ProfileFlag.CPMPro_Flag = SET;
									CPMStartPeriodCount = x;                  // Start period counter
									SubCPMDuration = pendingstartperiodduration * 1000;  // Complete pending duration
									CP_Duration = pendingduration * 1000;
									cpindex = CPMPCount;
									break;
								}
								else { killedtime = killedtime - CP_MaxProfile[cpindex].StartPeriod[x]; }
							}
						}
						else  {  /*  Profile time completed */  }
	    			}
				}
				break;

			case Relative:
				break;

			default :  break;
			}
			if ((realtime > CP_MaxProfile[cpindex].validTo) && (CP_MaxProfile[cpindex].validTo != 0))  // Delete profile if validity expired
			{
				 ClearTxDefProfile(&CP_MaxProfile[cpindex] );    // Clear profile
				 printf("<---- Clear CP_MaxProfile ---->\n");
			}
			/*---------------------------------------------------------------------------------------------------------*/
		}
	}
	/*---------------------------------------------------------------------------------------------------------*/
	if (CPRunningProfile != NoProfile)
	{
		if (CP_MaxProfile[CPRunningProfile].limit[CPMStartPeriodCount] > 20000)   // Max PWM for each connector 96
		{
			CPRunningProfile = NoProfile;
			CPMStartPeriodCount = CLEAR;
			CP_Duration = 0;
			ProfileFlag.CPMPro_Flag = RESET;

			printf("<--- Charge Point Max Profile End --->\r\n");
		}
		/*---------------------------------------------------------------------------------------------------------*/
		uint8_t templimitmax = 0,templimitmin = 0;

		templimitmax = CP_MaxProfile[CPRunningProfile].limit[CPMStartPeriodCount];  //GetCurrentLimit(CP_MaxProfile[CPRunningProfile].limit[CPMStartPeriodCount],CP_MaxProfile[CPRunningProfile].chargingRateUnit);
		templimitmin = CP_MaxProfile[CPRunningProfile].minChargingRate;  //GetCurrentLimit(CP_MaxProfile[CPRunningProfile].minChargingRate,CP_MaxProfile[CPRunningProfile].chargingRateUnit);

		Conn1MaxLimit = GetCurrentLimit(templimitmax/2,CP_MaxProfile[CPRunningProfile].chargingRateUnit);
		Conn2MaxLimit = GetCurrentLimit(templimitmax/2,CP_MaxProfile[CPRunningProfile].chargingRateUnit);

		Conn1MinLimit = GetCurrentLimit(templimitmin/2,CP_MaxProfile[CPRunningProfile].chargingRateUnit);
		Conn2MinLimit = GetCurrentLimit(templimitmin/2,CP_MaxProfile[CPRunningProfile].chargingRateUnit);

		//CPMinLimit = CP_MaxProfile[CPRunningProfile].minChargingRate;  //GetCurrentLimit(CP_MaxProfile[CPRunningProfile].minChargingRate,CP_MaxProfile[CPRunningProfile].chargingRateUnit);

		/*---------------------------------------------------------------------------------------------------------*/
		if (((HAL_GetTick() - PDTimer) >= CP_Duration) && (CPRunningProfile != NoProfile))               // Profile duration timer
		{
			CPRunningProfile = NoProfile;
			CPMStartPeriodCount = CLEAR;
			CP_Duration = 0;
			ProfileFlag.CPMPro_Flag = RESET;

			printf("<--- Charge Point Max Profile End --->\r\n");
		}
		/*---------------------------------------------------------------------------------------------------------*/
		if ((HAL_GetTick() - CPMTimer) >= SubCPMDuration)                                                // Start period timer
		{
			if (CPMStartPeriodCount < CP_MaxProfile[CPRunningProfile].MaxStartPeriodNum)
			CPMStartPeriodCount++;
			CPMTimer = HAL_GetTick();
			SubCPMDuration = CP_MaxProfile[CPRunningProfile].StartPeriod[CPMStartPeriodCount] * 1000;

			printf("<--- ChargePointMaxProfile start period changed  = '%u' --->\r\n",CPMStartPeriodCount);
			printf("<--- ChargePointMaxProfile start period limit is  = '%u' --->\r\n",CPMStartPeriodCount);
		}
		/*---------------------------------------------------------------------------------------------------------*/
	}
}
/*******************************************************************************************************************/
/************************************************ Change PWM Scheduler *********************************************/
/*******************************************************************************************************************/
void SetCurrentLimitToTheAgentBoardScheduler(void)
{
	/*---------------------------------------------------------------------------------------------------------*/
	RTC_DateTypeDef Date; RTC_TimeTypeDef Time;                                                // Get Date And Time
	HAL_RTC_GetTime(&hrtc, &Time, RTC_FORMAT_BIN);
	HAL_RTC_GetDate(&hrtc, &Date, RTC_FORMAT_BIN);
	R_time.tm_hour = Time.Hours; R_time.tm_min = Time.Minutes; R_time.tm_sec = Time.Seconds;
	R_time.tm_mday = Date.Date; R_time.tm_mon = Date.Month; R_time.tm_year = Date.Year;
	/*---------------------------------------------------------------------------------------------------------*/
	R_time.tm_year = R_time.tm_year+100;
	R_time.tm_mon = R_time.tm_mon-1;

	realtime = mktime(&R_time);
	/*---------------------------------------------------------------------------------------------------------*/
//	SetCurrentLimitToTheAgentBoard();                // Set PWM as per current profile

	if(LastCurrenLim != Conn1MaxLimit){

		if((Conn1MaxLimit <= ChargerCurrentLim) && (Conn1MaxLimit > MINIMUM_CURRENT_LIM)){
			CurrentAllocation_Lim = Conn1MaxLimit;
			LastCurrenLim = Conn1MaxLimit;
		}
		else if(Conn1MaxLimit <= MINIMUM_CURRENT_LIM){
			CurrentAllocation_Lim = MINIMUM_CURRENT_LIM;
			LastCurrenLim = Conn1MaxLimit;
		}
		else{
			CurrentAllocation_Lim = ChargerCurrentLim;
			LastCurrenLim = Conn1MaxLimit;
		}
	}




	char * unixtime = ctime(&realtime);
	GetSec((char *)unixtime);
	/*---------------------------------------------------------------------------------------------------------*/
	if ((HAL_GetTick() - DisplayTimer) >= 5000)
	{
		if(PROFILE_FLAG_PRINTF)
		{
			//printf("<---- SmartCharging CH0PWM = %0.2f, CH1PWM = %0.2f, CH2PWM = %0.2f ---->\n",CPMaxLimit,Conn1MaxLimit,Conn2MaxLimit);
			printf("<---- SC Profile.CPMPro_Flag       = %u ---->\n",ProfileFlag.CPMPro_Flag);
			printf("<---- SC Profile.TxDeProConn0_Flag = %u ---->\n",ProfileFlag.TxDeProConn0_Flag);
			printf("<---- SC Profile.TxDeProConn1_Flag = %u ---->\n",ProfileFlag.TxDeProConn1_Flag);
			printf("<---- SC Profile.TxDeProConn2_Flag = %u ---->\n",ProfileFlag.TxDeProConn2_Flag);
			printf("<---- SC Profile.TxProConn1_Flag   = %u ---->\n",ProfileFlag.TxProConn1_Flag);
			printf("<---- SC Profile.TxProConn2_Flag   = %u ---->\n",ProfileFlag.TxProConn2_Flag);
		}
		DisplayTimer = HAL_GetTick();
	}
	/*---------------------------------------------------------------------------------------------------------*/
}
/***************************************************************************************************************/
/************************************** Extract Charge Point Max Profile ***************************************/
/***************************************************************************************************************/
uint8_t GetChargePointMaxProfile(char * jsonstr)
{
	int index;
	uint8_t tempstacklevel = 0;
	uint8_t response = 0;

	TypedefProfileInfo profile = {0};
	char * pstr = strstr(jsonstr,"stackLevel");

	/*---------------------------------------------------------------------------------------------------------*/
	if (pstr) {
	    unsigned int sl = 0;
		sscanf(pstr+12,"%u",&sl);
		tempstacklevel = sl;
	}

	/*---------------------------------------------------------------------------------------------------------*/
    for (index = 0;index < CPMPCount;index++)    {
    	if ((CP_MaxProfile[index].chargingProfileId == 0xFFFF)||(CP_MaxProfile[index].StackLevel == tempstacklevel)) {
    		if(CPRunningProfile == index)  { return 0; }  break;
    	}
    }
	/*---------------------------------------------------------------------------------------------------------*/
	if (index < CPMPCount)
	{
		if (strstr(jsonstr,"Absolute")) { if(strstr(jsonstr,"startSchedule") == 0) { return 0; } }
		else if (strstr(jsonstr,"Relative")) { if(strstr(jsonstr,"transactionId") == 0) { return 0; } }
		else if (strstr(jsonstr,"Recurring")) { if(strstr(jsonstr,"recurrencyKind") == 0) { return 0; } }
		else { return 0; }

		pstr = strstr(jsonstr,"chargingProfileId"); //Required                  // Get charging profile kind
		if (pstr) {
		    unsigned int sl = 0;
			sscanf(pstr+19,"%u",&sl);
			profile.chargingProfileId = sl;
			response++;
  		}
		/*---------------------------------------------------------------------------*/

		pstr = strstr(jsonstr,"stackLevel"); //Required                          // Get stack level
		if (pstr) {
		    unsigned int sl = 0;
			sscanf(pstr+12,"%u",&sl);
			profile.StackLevel = sl;
			response++;
		}
		/*---------------------------------------------------------------------------*/

		char * pstr = strstr(jsonstr,"connectorId");  //Required
		if (pstr)
		{
		  pstr+=11;
  		  if (strstr(pstr,":0,"))  {  profile.ConnectorId = 0;  response++;  }
  		  else { return 0; }
  		}
		/*---------------------------------------------------------------------------*/

  		if (strstr(jsonstr,"chargingProfileKind"))     //Required
  		{
  			if (strstr(jsonstr,"Absolute"))        { profile.chargingProfileKind = Absolute; }             //
  			else if (strstr(jsonstr,"Recurring"))  { profile.chargingProfileKind = Recurring; }
  			else if (strstr(jsonstr,"Relative"))   { profile.chargingProfileKind = Relative; }
  			response++;
  		}
  		/*---------------------------------------------------------------------------*/

  		if (strstr(jsonstr,"recurrencyKind"))
  		{
  			if (strstr(jsonstr,"Daily"))  { profile.RecurrencyKind = Daily;	}
  			else if (strstr(jsonstr,"Weekly"))  { profile.RecurrencyKind = Weekly; }
  		}
  		else
  		{  profile.RecurrencyKind = 0;	  }
		/*---------------------------------------------------------------------------*/

  		if (strstr(jsonstr,"chargingSchedule") != 0)     //Required
  		{
  			/*---------------------------------------------------------------------------*/
  			pstr = strstr(jsonstr,"duration");
  			if (pstr) {
  	  		    unsigned int du = 0;
  	  			sscanf(pstr+10,"%u",&du);
  	  		    profile.duration = du;
  	  		}
  			/*---------------------------------------------------------------------------*/

  			pstr = strstr(jsonstr,"startSchedule");                 // Get profile start schedule
  			if (pstr) {
  				pstr = pstr+18; time_t exptime; struct tm extime;

  				if (sscanf(pstr,"%2d-%2d-%2dT%2d:%2d:%2d",&extime.tm_year,&extime.tm_mon,&extime.tm_mday,&extime.tm_hour,&extime.tm_min,&extime.tm_sec) == 6)
  				{
  					extime.tm_year = extime.tm_year+100;
  					extime.tm_mon = extime.tm_mon-1;

  				    exptime = mktime(&extime);
  				    profile.StartSchedule = exptime;

  					char * unixtime = ctime(&exptime);
  					printf("<--- CP_MaxProfile StartSchedule  = %s --->\n",unixtime);
  				}
  			}
  			/*---------------------------------------------------------------------------*/
  			pstr = strstr(jsonstr,"chargingRateUnit");   //Required          // Get charging rate unit
  			if (pstr) {
  				if (strstr(pstr,"\"W\""))  { profile.chargingRateUnit = Watt; }
  				else if (strstr(pstr,"\"A\""))  { profile.chargingRateUnit = Amp; }
  		        response++;
  	  		}
  	  		/*---------------------------------------------------------------------------*/
  			pstr = strstr(jsonstr,"minChargingRate");    //Required
  			if (pstr) {
  			    float mcr = 0;
  				sscanf(pstr+17,"%f",&mcr);
  				profile.minChargingRate = mcr;
  				response++;
  	  		}
  			/*---------------------------------------------------------------------------*/
  			if (strstr(jsonstr,"chargingSchedulePeriod") != 0)
  			{
  				if ((strstr(jsonstr,"startPeriod") != 0) && (strstr(jsonstr,"limit") != 0))
  				{
  					pstr = strstr(jsonstr,"startPeriod");   //Required
  					for (uint8_t x = 0;x < SSPCount;x++)
  					{
  						pstr = strstr(pstr,"startPeriod");     //Required
  						if (pstr)
  						{
  							uint32_t sp = 0;

  							sscanf(pstr+13,"%lu",&sp); pstr += 13;
  							profile.StartPeriod[x] = sp;
  							profile.MaxStartPeriodNum = x;

  							if (profile.RecurrencyKind == Daily) { if (profile.StartPeriod[x] > 86400) {  printf("<--- Error: StartPeriod %lu --->\n",(uint32_t )profile.StartPeriod); return 0;  } }
  							else if (profile.RecurrencyKind == Weekly) { if (profile.StartPeriod[x] > 604800) { printf("<--- Error: StartPeriod %lu --->\n",(uint32_t )profile.StartPeriod); return 0;  } }
  						}
  					}
  					pstr = strstr(jsonstr,"chargingSchedulePeriod");   //Required
  					for (uint8_t x = 0;x < SSPCount;x++)
  					{
  						pstr = strstr(pstr,"limit");     //Required
  						if (pstr)
  						{
  							float limit = 0;

  							pstr = strstr(pstr,"limit");
  							sscanf(pstr+7,"%f",&limit); pstr += 7;
  							profile.limit[x] = limit;

  							if(profile.chargingRateUnit == Amp)  { if(limit > 161)	{ printf("<--- Error: Profile limit %f --->\n",limit); return 0; }	}
  						}
  					}
  					if (profile.MaxStartPeriodNum >= SSPCount) 	{ printf("<--- Error: Profile.MaxStartPeriodNum %u --->\n",profile.MaxStartPeriodNum); return 0;	}
  					response++;
  				}
  			}
  			/*---------------------------------------------------------------------------*/
  		}
		/*---------------------------------------------------------------------------*/
		pstr = strstr(jsonstr,"validFrom");
		if (pstr) {
			pstr = pstr+14; time_t exptime; struct tm extime;

			if(sscanf(pstr,"%2d-%2d-%2dT%2d:%2d:%2d",&extime.tm_year,&extime.tm_mon,&extime.tm_mday,&extime.tm_hour,&extime.tm_min,&extime.tm_sec) == 6)
			{
				extime.tm_year = extime.tm_year+100;
				extime.tm_mon = extime.tm_mon-1;
				//extime.tm_sec = 0;

			    exptime = mktime(&extime);
			    profile.validFrom = exptime;

				char * unixtime = ctime(&exptime);
				printf("<--- Valid From  = %s --->\n",unixtime);
			}
  		}
		else
		{
			time_t validFrom; struct tm Rtime;

			RTC_DateTypeDef Date; RTC_TimeTypeDef Time;                                               // Get Date And Time
			HAL_RTC_GetTime(&hrtc, &Time, RTC_FORMAT_BIN);
			HAL_RTC_GetDate(&hrtc, &Date, RTC_FORMAT_BIN);
			Rtime.tm_hour = Time.Hours; Rtime.tm_min = Time.Minutes;
			Rtime.tm_mday = Date.Date; Rtime.tm_mon = Date.Month; Rtime.tm_year = Date.Year;
			/*---------------------------------------------------------------------------------------------------------*/
			Rtime.tm_year = Rtime.tm_year+100;
			Rtime.tm_mon = Rtime.tm_mon-1;
			//Rtime.tm_sec = 0;

			validFrom = mktime(&Rtime);
			profile.validFrom = validFrom;
			/*---------------------------------------------------------------------------------------------------------*/
//			char * unixtime = ctime(&validFrom);
//			printf("<--- Valid From  = %s --->\n",unixtime);
			/*---------------------------------------------------------------------------------------------------------*/
		}
		/*---------------------------------------------------------------------------*/
		pstr = strstr(jsonstr,"validTo");
		if (pstr) {
			pstr = pstr+12; time_t exptime; struct tm extime;

			if(sscanf(pstr,"%2d-%2d-%2dT%2d:%2d:%2d",&extime.tm_year,&extime.tm_mon,&extime.tm_mday,&extime.tm_hour,&extime.tm_min,&extime.tm_sec) == 6)
			{
				extime.tm_year = extime.tm_year+100;
				extime.tm_mon = extime.tm_mon-1;
				//extime.tm_sec = 0;

			    exptime = mktime(&extime);
			    profile.validTo = exptime;

//				char * unixtime = ctime(&exptime);
//				printf("<--- Valid Till = %s --->\n",unixtime);
			}
  		}
		/*---------------------------------------------------------------------------*/
		if (response >= 6)   {           // total required key 6
		    CP_MaxProfile[index] = profile;
		    printf("<---- Save CPMProfile ---->\n");
			UpdateProfile();
			return 1;
		}
		else { return 0; }
      }
	/*---------------------------------------------------------------------------------------------------------*/
	return 0;
}
/*******************************************************************************************************************/
/**************************************** Extract Channel 0 TxDefaultprofile  ******************************/
/*******************************************************************************************************************/
uint8_t GetConn0TxDefaultProfile(char * jsonstr)
{
	int index;
	uint8_t tempstacklevel = 0;
	uint8_t response = 0;  ProfileFlag.TxDeProConn0_Flag = RESET;

	TypedefProfileInfo profile = {0};
	char * pstr = strstr(jsonstr,"stackLevel");

	/*---------------------------------------------------------------------------------------------------------*/
	if (pstr) {
	    unsigned int sl = 0;
		sscanf(pstr+12,"%u",&sl);
		tempstacklevel = sl;
	}

	/*---------------------------------------------------------------------------------------------------------*/
    for (index = 0;index < CPMPCount;index++)    {
    	if ((TxDefaultProfileCon0[index].chargingProfileId == 0xFFFF)||(TxDefaultProfileCon0[index].StackLevel == tempstacklevel)||(TxDefaultProfileCon0[index].chargingProfileId == 0)) {
    		if(Con0RunningProfile == index)  { printf("<--- Error: TxDefaultProfileCon0 index %u --->\n",index); return 0; }
    		break;
    	}
    }

	/*---------------------------------------------------------------------------------------------------------*/
	if(index < CPMPCount)
	{
		if (strstr(jsonstr,"Absolute")) { if(strstr(jsonstr,"startSchedule") == 0) { printf("<--- Error: startSchedule Not Found --->\n"); return 0; } }
		else if (strstr(jsonstr,"Relative")) { if(strstr(jsonstr,"transactionId") == 0) { /*return 0;*/ } }
		else if (strstr(jsonstr,"Recurring")) { if(strstr(jsonstr,"recurrencyKind") == 0) { return 0; } }
		else { return 0; }

		pstr = strstr(jsonstr,"chargingProfileId"); //Required                  // Get charging profile kind
		if (pstr) {
		    unsigned int sl = 0;
			sscanf(pstr+19,"%u",&sl);
			profile.chargingProfileId = sl;
			response++;
  		}
		/*---------------------------------------------------------------------------*/

		pstr = strstr(jsonstr,"stackLevel"); //Required                          // Get stack level
		if(pstr) {
		    unsigned int sl = 0;
			sscanf(pstr+12,"%u",&sl);
			profile.StackLevel = sl;
			response++;
		}
		/*---------------------------------------------------------------------------*/

		char * pstr = strstr(jsonstr,"connectorId");  //Required
		if (pstr)
		{
		  pstr+=11;
  		  if (strstr(pstr,":0,"))  { profile.ConnectorId = 0; response++; }
  		  else if (strstr(pstr,":1,"))  { profile.ConnectorId = 1;  }
  		  else if (strstr(pstr,":2,"))  { profile.ConnectorId = 2;  }
  		}
		/*---------------------------------------------------------------------------*/

  		if (strstr(jsonstr,"chargingProfileKind"))     //Required
  		{
  			if (strstr(jsonstr,"Absolute"))  { profile.chargingProfileKind = Absolute; }
  			else if (strstr(jsonstr,"Recurring"))  { profile.chargingProfileKind = Recurring; }
  			else if (strstr(jsonstr,"Relative"))  { profile.chargingProfileKind = Relative; }
  			response++;
  		}
  		/*---------------------------------------------------------------------------*/

  		if (strstr(jsonstr,"recurrencyKind"))
  		{
  			if (strstr(jsonstr,"Daily"))  { profile.RecurrencyKind = Daily;	}
  			else if (strstr(jsonstr,"Weekly"))  { profile.RecurrencyKind = Weekly; }
  		}
		/*---------------------------------------------------------------------------*/

  		if (strstr(jsonstr,"chargingSchedule") != 0)     //Required
  		{
  			/*---------------------------------------------------------------------------*/
  			pstr = strstr(jsonstr,"duration");
  			if (pstr) {
  	  		    unsigned int du = 0;
  	  			sscanf(pstr+10,"%u",&du);
  	  		    profile.duration = du;
  	  		}
  			/*---------------------------------------------------------------------------*/
  			pstr = strstr(jsonstr,"startSchedule");                 // Get profile start schedule
  			if (pstr) {
  				pstr = pstr+18; time_t exptime; struct tm extime;

  				if (sscanf(pstr,"%2d-%2d-%2dT%2d:%2d:%2d",&extime.tm_year,&extime.tm_mon,&extime.tm_mday,&extime.tm_hour,&extime.tm_min,&extime.tm_sec) == 6)
  				{
  					extime.tm_year = extime.tm_year+100;
  					extime.tm_mon = extime.tm_mon-1;
  					//extime.tm_sec = 0;

  				    exptime = mktime(&extime);
  				    profile.StartSchedule = exptime;

  					//char * unixtime = ctime(&exptime);
  					//printf("<--- CP_MaxProfile StartSchedule  = %s --->\n",unixtime);
  				}
  			}
  			/*---------------------------------------------------------------------------*/
  			pstr = strstr(jsonstr,"chargingRateUnit");   //Required          // Get charging rate unit
  			if (pstr) {
  				if (strstr(pstr,"\"W\""))  { profile.chargingRateUnit = Watt; }
  				else if (strstr(pstr,"\"A\""))  { profile.chargingRateUnit = Amp; }
  		        response++;
  	  		}
  	  		/*---------------------------------------------------------------------------*/
  			pstr = strstr(jsonstr,"minChargingRate");    //Required
  			if (pstr) {
  			    float mcr = 0;
  				sscanf(pstr+17,"%f",&mcr);
  				profile.minChargingRate = mcr;
  				response++;
  	  		}
  			/*---------------------------------------------------------------------------*/
  			if (strstr(jsonstr,"chargingSchedulePeriod") != 0)
  			{
  				if ((strstr(jsonstr,"startPeriod") != 0) && (strstr(jsonstr,"limit") != 0))
  				{
  					pstr = strstr(jsonstr,"startPeriod");   //Required
  					for (uint8_t x = 0;x < SSPCount;x++)
  					{
  						pstr = strstr(pstr,"startPeriod");     //Required
  						if (pstr)
  						{
  							uint32_t sp = 0;

  							sscanf(pstr+13,"%lu",&sp); pstr += 13;
  							profile.StartPeriod[x] = sp;
  							profile.MaxStartPeriodNum = x;

  							if (profile.RecurrencyKind == Daily) { if (profile.StartPeriod[x] > 86400) {  printf("<--- Error: StartPeriod %lu --->\n",(uint32_t )profile.StartPeriod); return 0;  } }
  							else if (profile.RecurrencyKind == Weekly) { if (profile.StartPeriod[x] > 604800) { printf("<--- Error: StartPeriod %lu --->\n",(uint32_t )profile.StartPeriod); return 0;  } }
  						}
  					}
  					pstr = strstr(jsonstr,"chargingSchedulePeriod");   //Required
  					for (uint8_t x = 0;x < SSPCount;x++)
  					{
  						pstr = strstr(pstr,"limit");     //Required
  						if (pstr)
  						{
  							float limit = 0;

  							pstr = strstr(pstr,"limit");
  							sscanf(pstr+7,"%f",&limit); pstr += 7;
  							profile.limit[x] = limit;

  							if(profile.chargingRateUnit == Amp)  { if(limit > 80)	{ printf("<--- Error: Profile limit %f --->\n",limit); return 0; }	}
  						}
  					}
  					if (profile.MaxStartPeriodNum >= SSPCount) 	{ printf("<--- Error: Profile.MaxStartPeriodNum %u --->\n",profile.MaxStartPeriodNum); return 0;	}
  					response++;
  				}
  			}
  			/*---------------------------------------------------------------------------*/
  		}
  		/*---------------------------------------------------------------------------------------------------------*/
		pstr = strstr(jsonstr,"validFrom");
		if (pstr) {
			pstr = pstr+14; time_t exptime; struct tm extime;

			if (sscanf(pstr,"%2d-%2d-%2dT%2d:%2d:%2d",&extime.tm_year,&extime.tm_mon,&extime.tm_mday,&extime.tm_hour,&extime.tm_min,&extime.tm_sec) == 6)
			{
				extime.tm_year = extime.tm_year+100;
				extime.tm_mon = extime.tm_mon-1;
				//extime.tm_sec = 0;

			    exptime = mktime(&extime);
			    profile.validFrom = exptime;

				char * unixtime = ctime(&exptime);
				printf("<--- Valid From  = %s --->\n",unixtime);
			}
  		}
		/*---------------------------------------------------------------------------------------------------------*/
		else
		{
			time_t validFrom; struct tm Rtime;

			RTC_DateTypeDef Date; RTC_TimeTypeDef Time;                                               // Get Date And Time
			HAL_RTC_GetTime(&hrtc, &Time, RTC_FORMAT_BIN);
			HAL_RTC_GetDate(&hrtc, &Date, RTC_FORMAT_BIN);
			Rtime.tm_hour = Time.Hours; Rtime.tm_min = Time.Minutes; R_time.tm_sec = Time.Seconds;
			Rtime.tm_mday = Date.Date; Rtime.tm_mon = Date.Month; Rtime.tm_year = Date.Year;
			/*---------------------------------------------------------------------------------------------------------*/
			Rtime.tm_year = Rtime.tm_year+100;
			Rtime.tm_mon = Rtime.tm_mon-1;
			//Rtime.tm_sec = 0;

			validFrom = mktime(&Rtime);
			profile.validFrom = validFrom;
			/*---------------------------------------------------------------------------------------------------------*/
//			char * unixtime = ctime(&validFrom);
//			printf("<--- Valid From  = %s --->\n",unixtime);
			/*---------------------------------------------------------------------------------------------------------*/
		}
		/*---------------------------------------------------------------------------*/
		pstr = strstr(jsonstr,"validTo");

		if (pstr) {
			pstr = pstr+12; time_t exptime; struct tm extime;

			if (sscanf(pstr,"%2d-%2d-%2dT%2d:%2d:%2d",&extime.tm_year,&extime.tm_mon,&extime.tm_mday,&extime.tm_hour,&extime.tm_min,&extime.tm_sec) == 6)
			{
				extime.tm_year = extime.tm_year+100;
				extime.tm_mon = extime.tm_mon-1;
				//extime.tm_sec = 0;

			    exptime = mktime(&extime);
			    profile.validTo = exptime;

//				char * unixtime = ctime(&exptime);
//				printf("<--- Valid Till = %s --->\n",unixtime);
			}
  		}
		/*---------------------------------------------------------------------------*/
		if (response >= 4)   {           // total required key 6
			TxDefaultProfileCon0[index] = profile;
			printf("<---- Save TxDefaultProfileCon0 ---->\n");
			UpdateProfile();
			return 1;
		}
		else { printf("<--- Error: response %u --->\n",response); return 0; }
      }
	/*---------------------------------------------------------------------------------------------------------*/
	printf("<--- Error: Index %u --->\n",response);
	return 0;
}
/*******************************************************************************************************************/
/******************************************* Extract Channel one TxDefault Profile *************************************/
/*******************************************************************************************************************/
uint8_t GetConn1TxDefProfile(char * jsonstr)
{
	uint8_t index;
	uint8_t tempstacklevel = 0;
	uint8_t response = 0;   ProfileFlag.TxDeProConn1_Flag = RESET;

	TypedefProfileInfo profile = {0};
	char * pstr = strstr(jsonstr,"stackLevel");

	/*---------------------------------------------------------------------------------------------------------*/
	if (pstr) {
	    unsigned int sl = 0;
		sscanf(pstr+12,"%u",&sl);
		tempstacklevel = sl;
	}

	/*---------------------------------------------------------------------------------------------------------*/
    for (index = 0;index < CPMPCount;index++)    {
    	if ((TxDefaultProfileCon1[index].chargingProfileId == 0xFFFF)||(TxDefaultProfileCon1[index].StackLevel == tempstacklevel)) {
    		if(Con1RunningProfile == index)  { return 0; }
    		break;
    	}
    }

	/*---------------------------------------------------------------------------------------------------------*/
	if (index < CPMPCount)
	{
		if (strstr(jsonstr,"Absolute"))       { if(strstr(jsonstr,"startSchedule") == 0) { return 0; } }
		else if (strstr(jsonstr,"Relative"))  { if(strstr(jsonstr,"transactionId") == 0) { /*return 0; */} }
		else if (strstr(jsonstr,"Recurring")) { if(strstr(jsonstr,"recurrencyKind") == 0) { return 0; } }
		else { return 0; }
		/*---------------------------------------------------------------------------*/

		if (strstr(jsonstr,"Relative"))
		{
			pstr = strstr(jsonstr,"transactionId");
			if (pstr) {
				uint32_t sl = 0;
				sscanf(pstr+12,"%lu",&sl);
				profile.TransID = sl;
			}
		}
		/*---------------------------------------------------------------------------*/

		pstr = strstr(jsonstr,"chargingProfileId"); //Required                  // Get charging profile kind
		if (pstr) {
		    unsigned int sl = 0;
			sscanf(pstr+19,"%u",&sl);
			profile.chargingProfileId = sl;
			response++;
  		}
		/*---------------------------------------------------------------------------*/

		pstr = strstr(jsonstr,"stackLevel"); //Required                          // Get stack level
		if (pstr) {
		    unsigned int sl = 0;
			sscanf(pstr+12,"%u",&sl);
			profile.StackLevel = sl;
			response++;
		}
		/*---------------------------------------------------------------------------*/

		char * pstr = strstr(jsonstr,"connectorId");  //Required
		if (pstr)
		{
		  pstr+=11;
		  if (strstr(pstr,":1,"))       { profile.ConnectorId = 1; response++; }
//		  else if(strstr(pstr,":0,"))  { profile.ConnectorId = 0; }
//  	  else if(strstr(pstr,":2,"))  { profile.ConnectorId = 2;  }
  		}
		/*---------------------------------------------------------------------------*/

  		if (strstr(jsonstr,"chargingProfileKind"))     //Required
  		{
  			if (strstr(jsonstr,"Absolute"))        { profile.chargingProfileKind = Absolute; }
  			else if (strstr(jsonstr,"Recurring"))  { profile.chargingProfileKind = Recurring; }
  			else if (strstr(jsonstr,"Relative"))   { profile.chargingProfileKind = Absolute; /*Relative;*/ }
  			response++;
  		}
  		/*---------------------------------------------------------------------------*/

  		if (strstr(jsonstr,"recurrencyKind"))
  		{
  			if (strstr(jsonstr,"Daily"))        { profile.RecurrencyKind = Daily;	}
  			else if (strstr(jsonstr,"Weekly"))  { profile.RecurrencyKind = Weekly; }
  		}
		/*---------------------------------------------------------------------------*/

  		if (strstr(jsonstr,"chargingSchedule") != 0)     //Required
  		{
  			/*---------------------------------------------------------------------------*/
  			pstr = strstr(jsonstr,"duration");
  			if (pstr) {
  	  		    unsigned int du = 0;
  	  			sscanf(pstr+10,"%u",&du);
  	  		    profile.duration = du;
  	  		}
  			/*---------------------------------------------------------------------------*/
  			pstr = strstr(jsonstr,"startSchedule");                 // Get profile start schedule
  			if (pstr) {
  				pstr = pstr+18; time_t exptime; struct tm extime;

  				if (sscanf(pstr,"%2d-%2d-%2dT%2d:%2d:%2d",&extime.tm_year,&extime.tm_mon,&extime.tm_mday,&extime.tm_hour,&extime.tm_min,&extime.tm_sec) == 6)
  				{
  					extime.tm_year = extime.tm_year+100;
  					extime.tm_mon = extime.tm_mon-1;

  				    exptime = mktime(&extime);
  				    profile.StartSchedule = exptime;

  	//				char * unixtime = ctime(&exptime);
  	//				printf("<--- CP_MaxProfile StartSchedule  = %s --->\n",unixtime);
  				}
  			}
  			/*---------------------------------------------------------------------------*/
  			pstr = strstr(jsonstr,"chargingRateUnit");   //Required          // Get charging rate unit
  			if (pstr) {
  				if (strstr(pstr,"\"W\""))       { profile.chargingRateUnit = Watt; }
  				else if (strstr(pstr,"\"A\""))  { profile.chargingRateUnit = Amp; }
  		        response++;
  	  		}
  	  		/*---------------------------------------------------------------------------*/
  			pstr = strstr(jsonstr,"minChargingRate");    //Required
  			if (pstr) {
  				float mcr = 0;
  				sscanf(pstr+17,"%f",&mcr);
  				profile.minChargingRate = mcr;
  				response++;
  	  		}
  			/*---------------------------------------------------------------------------*/
  			if (strstr(jsonstr,"chargingSchedulePeriod") != 0)
  			{
  				if ((strstr(jsonstr,"startPeriod") != 0) && (strstr(jsonstr,"limit") != 0))
  				{
  					pstr = strstr(jsonstr,"startPeriod");   //Required
  					for (uint8_t x = 0;x < SSPCount;x++)
  					{
  						pstr = strstr(pstr,"startPeriod");     //Required
  						if (pstr)
  						{
  							uint32_t sp = 0;

  							sscanf(pstr+13,"%lu",&sp); pstr += 13;
  							profile.StartPeriod[x] = sp;
  							profile.MaxStartPeriodNum = x;

  							if (profile.RecurrencyKind == Daily) { if (profile.StartPeriod[x] > 86400) {  return 0;  } }
  							else if (profile.RecurrencyKind == Weekly) { if (profile.StartPeriod[x] > 604800) {  return 0;  } }
  						}
  					}
  					pstr = strstr(jsonstr,"chargingSchedulePeriod");   //Required
  					for (uint8_t x = 0;x < SSPCount;x++)
  					{
  						pstr = strstr(pstr,"limit");     //Required
  						if (pstr)
  						{
  							float limit = 0;

  							pstr = strstr(pstr,"limit");
  							sscanf(pstr+7,"%f",&limit); pstr += 7;
  							profile.limit[x] = limit;

  							if(profile.chargingRateUnit == Amp)  { if(limit > 80)	{ return 0; }	}
  						}
  					}
  					if (profile.MaxStartPeriodNum >= SSPCount) 	{ return 0;	}
  					response++;
  				}
  			}
  			/*---------------------------------------------------------------------------*/
  		}
		/*---------------------------------------------------------------------------*/
		pstr = strstr(jsonstr,"validFrom");
		if (pstr) {
			pstr = pstr+14; time_t exptime; struct tm extime;

			if (sscanf(pstr,"%2d-%2d-%2dT%2d:%2d:%2d",&extime.tm_year,&extime.tm_mon,&extime.tm_mday,&extime.tm_hour,&extime.tm_min,&extime.tm_sec) == 6)
			{
				extime.tm_year = extime.tm_year+100;
				extime.tm_mon = extime.tm_mon-1;

			    exptime = mktime(&extime);
			    profile.validFrom = exptime;

				//char * unixtime = ctime(&exptime);
				//printf("<--- Valid From  = %s --->\n",unixtime);
			}
  		}
		else
		{
			time_t validFrom; struct tm Rtime;

			RTC_DateTypeDef Date; RTC_TimeTypeDef Time;                                               // Get Date And Time
			HAL_RTC_GetTime(&hrtc, &Time, RTC_FORMAT_BIN);
			HAL_RTC_GetDate(&hrtc, &Date, RTC_FORMAT_BIN);
			Rtime.tm_hour = Time.Hours; Rtime.tm_min = Time.Minutes;
			Rtime.tm_mday = Date.Date; Rtime.tm_mon = Date.Month; Rtime.tm_year = Date.Year;
			/*---------------------------------------------------------------------------------------------------------*/
			Rtime.tm_year = Rtime.tm_year+100;
			Rtime.tm_mon = Rtime.tm_mon-1;

			validFrom = mktime(&Rtime);
			profile.validFrom = validFrom;
			/*---------------------------------------------------------------------------------------------------------*/
//			char * unixtime = ctime(&validFrom);
//			printf("<--- Valid From  = %s --->\n",unixtime);
			/*---------------------------------------------------------------------------------------------------------*/
		}
		/*---------------------------------------------------------------------------*/
		pstr = strstr(jsonstr,"validTo");

		if (pstr) {
			pstr = pstr+12; time_t exptime; struct tm extime;

			if (sscanf(pstr,"%2d-%2d-%2dT%2d:%2d:%2d",&extime.tm_year,&extime.tm_mon,&extime.tm_mday,&extime.tm_hour,&extime.tm_min,&extime.tm_sec) == 6)
			{
				extime.tm_year = extime.tm_year+100;
				extime.tm_mon = extime.tm_mon-1;

			    exptime = mktime(&extime);
			    profile.validTo = exptime;

				//char * unixtime = ctime(&exptime);
				//printf("<--- Valid Till = %s --->\n",unixtime);
			}
  		}
		/*---------------------------------------------------------------------------*/
		if (response >= 4)   {      // total required key 6

			TxDefaultProfileCon1[index] = profile;
			printf("<---- Save TxDefaultProfileCon1 ---->\n");
			UpdateProfile();     // Update in flash
			return 1;
		}
		else { return 0; }
      }
	return 0;
}
/*******************************************************************************************************************/
/******************************************** Extract Channel two TxDefaultprofile *************************************/
/*******************************************************************************************************************/
uint8_t GetConn2TxDefProfile(char * jsonstr)
{
	uint8_t index;
	uint8_t tempstacklevel = 0;
	uint8_t response = 0;   ProfileFlag.TxDeProConn2_Flag = RESET;
	TypedefProfileInfo profile = {0};

	char * pstr = strstr(jsonstr,"stackLevel");

	if (pstr) {
	    unsigned int sl = 0;
		sscanf(pstr+12,"%u",&sl);
		tempstacklevel = sl;
	}

    for (index = 0;index < CPMPCount;index++)    {
    	if ((TxDefaultProfileCon2[index].chargingProfileId == 0xFFFF)||(TxDefaultProfileCon2[index].StackLevel == tempstacklevel)) {
    		if(Con2RunningProfile == index)  { return 0; }
    		break;
    	}
    }
	/*---------------------------------------------------------------------------------------------------------*/
	if (index < CPMPCount)
	{
		if (strstr(jsonstr,"Absolute"))       { if(strstr(jsonstr,"startSchedule") == 0) { return 0; } }
		else if (strstr(jsonstr,"Relative"))  { if(strstr(jsonstr,"transactionId") == 0) { /*return 0;*/ } }
		else if (strstr(jsonstr,"Recurring")) { if(strstr(jsonstr,"recurrencyKind") == 0) { return 0; } }
		else { return 0; }
		/*---------------------------------------------------------------------------*/

		if (strstr(jsonstr,"Relative"))
		{
			pstr = strstr(jsonstr,"transactionId");
			if(pstr) {
				uint32_t sl = 0;
				sscanf(pstr+12,"%lu",&sl);
				profile.TransID = sl;
			}
		}
		/*---------------------------------------------------------------------------*/

		pstr = strstr(jsonstr,"chargingProfileId"); //Required                  // Get charging profile kind
		if (pstr) {
		    unsigned int sl = 0;
			sscanf(pstr+19,"%u",&sl);
			profile.chargingProfileId = sl;
			response++;
  		}
		/*---------------------------------------------------------------------------*/

		pstr = strstr(jsonstr,"stackLevel"); //Required                          // Get stack level
		if (pstr) {
		    unsigned int sl = 0;
			sscanf(pstr+12,"%u",&sl);
			profile.StackLevel = sl;
			response++;
		}
		/*---------------------------------------------------------------------------*/

		char * pstr = strstr(jsonstr,"connectorId");  //Required
		if (pstr)
		{
		  pstr+=11;
		  if (strstr(pstr,":2,"))  { profile.ConnectorId = 2;  response++; }
//		  else if(strstr(pstr,":0,"))  { profile.ConnectorId = 0; }
//  	  else if(strstr(pstr,":1,"))  { profile.ConnectorId = 1; }
  		}
		/*---------------------------------------------------------------------------*/

  		if (strstr(jsonstr,"chargingProfileKind"))     //Required
  		{
  			if(strstr(jsonstr,"Absolute"))        { profile.chargingProfileKind = Absolute; }
  			else if(strstr(jsonstr,"Recurring"))  { profile.chargingProfileKind = Recurring; }
  			else if(strstr(jsonstr,"Relative"))   { profile.chargingProfileKind = Absolute; /*Relative;*/ }
  			response++;
  		}
  		/*---------------------------------------------------------------------------*/

  		if (strstr(jsonstr,"recurrencyKind"))
  		{
  			if(strstr(jsonstr,"Daily"))        { profile.RecurrencyKind = Daily;	}
  			else if(strstr(jsonstr,"Weekly"))  { profile.RecurrencyKind = Weekly; }
  		}
		/*---------------------------------------------------------------------------*/

  		if (strstr(jsonstr,"chargingSchedule") != 0)     //Required
  		{
  			/*---------------------------------------------------------------------------*/
  			pstr = strstr(jsonstr,"duration");
  			if (pstr) {
  	  		    unsigned int du = 0;
  	  			sscanf(pstr+10,"%u",&du);
  	  		    profile.duration = du;
  	  		}
  			/*---------------------------------------------------------------------------*/
  			pstr = strstr(jsonstr,"startSchedule");                 // Get profile start schedule
  			if (pstr) {
  				pstr = pstr+18; time_t exptime; struct tm extime;

  				if (sscanf(pstr,"%2d-%2d-%2dT%2d:%2d:%2d",&extime.tm_year,&extime.tm_mon,&extime.tm_mday,&extime.tm_hour,&extime.tm_min,&extime.tm_sec) == 6)
  				{
  					extime.tm_year = extime.tm_year+100;
  					extime.tm_mon = extime.tm_mon-1;

  				    exptime = mktime(&extime);
  				    profile.StartSchedule = exptime;

  					//char * unixtime = ctime(&exptime);
  					//printf("<--- CP_MaxProfile StartSchedule  = %s --->\n",unixtime);
  				}
  			}
  			/*---------------------------------------------------------------------------*/
  			pstr = strstr(jsonstr,"chargingRateUnit");   //Required          // Get charging rate unit
  			if (pstr) {
  				if (strstr(pstr,"\"W\""))  { profile.chargingRateUnit = Watt; }
  				else if (strstr(pstr,"\"A\""))  { profile.chargingRateUnit = Amp; }
  		        response++;
  	  		}
  	  		/*---------------------------------------------------------------------------*/
  			pstr = strstr(jsonstr,"minChargingRate");    //Required
  			if (pstr) {
  			    float mcr = 0;
  				sscanf(pstr+17,"%f",&mcr);
  				profile.minChargingRate = mcr;
  				response++;
  	  		}
  			/*---------------------------------------------------------------------------*/
  			if (strstr(jsonstr,"chargingSchedulePeriod") != 0)
  			{
  				if ((strstr(jsonstr,"startPeriod") != 0) && (strstr(jsonstr,"limit") != 0))
  				{
  					pstr = strstr(jsonstr,"startPeriod");   //Required
  					for (uint8_t x = 0;x < SSPCount;x++)
  					{
  						pstr = strstr(pstr,"startPeriod");     //Required
  						if (pstr)
  						{
  							uint32_t sp = 0;

  							sscanf(pstr+13,"%lu",&sp); pstr += 13;
  							profile.StartPeriod[x] = sp;
  							profile.MaxStartPeriodNum = x;

  							if (profile.RecurrencyKind == Daily) { if (profile.StartPeriod[x] > 86400) {  return 0;  } }
  							else if (profile.RecurrencyKind == Weekly) { if (profile.StartPeriod[x] > 604800) {  return 0;  } }
  						}
  					}
  					pstr = strstr(jsonstr,"chargingSchedulePeriod");   //Required
  					for (uint8_t x = 0;x < SSPCount;x++)
  					{
  						pstr = strstr(pstr,"limit");     //Required
  						if (pstr)
  						{
  							float limit = 0;

  							pstr = strstr(pstr,"limit");
  							sscanf(pstr+7,"%f",&limit); pstr += 7;
  							profile.limit[x] = limit;

  							if(profile.chargingRateUnit == Amp)  { if(limit > 80)	{ return 0; }	}
  						}
  					}
  					if (profile.MaxStartPeriodNum >= SSPCount) 	{ return 0;	}
  					response++;
  				}
  			}
  			/*---------------------------------------------------------------------------*/
  		}
		/*---------------------------------------------------------------------------*/
		pstr = strstr(jsonstr,"validFrom");
		if (pstr) {
			pstr = pstr+14; time_t exptime; struct tm extime;

			if (sscanf(pstr,"%2d-%2d-%2dT%2d:%2d:%2d",&extime.tm_year,&extime.tm_mon,&extime.tm_mday,&extime.tm_hour,&extime.tm_min,&extime.tm_sec) == 6)
			{
				extime.tm_year = extime.tm_year+100;
				extime.tm_mon = extime.tm_mon-1;

			    exptime = mktime(&extime);
			    profile.validFrom = exptime;

				char * unixtime = ctime(&exptime);
				printf("<--- Valid From  = %s --->\n",unixtime);
			}
  		}
		else
		{
			time_t validFrom; struct tm Rtime;

			RTC_DateTypeDef Date; RTC_TimeTypeDef Time;                                               // Get Date And Time
			HAL_RTC_GetTime(&hrtc, &Time, RTC_FORMAT_BIN);
			HAL_RTC_GetDate(&hrtc, &Date, RTC_FORMAT_BIN);
			Rtime.tm_hour = Time.Hours; Rtime.tm_min = Time.Minutes;
			Rtime.tm_mday = Date.Date; Rtime.tm_mon = Date.Month; Rtime.tm_year = Date.Year;
			/*---------------------------------------------------------------------------------------------------------*/
			Rtime.tm_year = Rtime.tm_year+100;
			Rtime.tm_mon = Rtime.tm_mon-1;

			validFrom = mktime(&Rtime);
			profile.validFrom = validFrom;
			/*---------------------------------------------------------------------------------------------------------*/
//			char * unixtime = ctime(&validFrom);
//			printf("<--- Valid From  = %s --->\n",unixtime);
			/*---------------------------------------------------------------------------------------------------------*/
		}
		/*---------------------------------------------------------------------------*/
		pstr = strstr(jsonstr,"validTo");

		if (pstr) {
			pstr = pstr+12; time_t exptime; struct tm extime;

			if(sscanf(pstr,"%2d-%2d-%2dT%2d:%2d:%2d",&extime.tm_year,&extime.tm_mon,&extime.tm_mday,&extime.tm_hour,&extime.tm_min,&extime.tm_sec) == 6)
			{
				extime.tm_year = extime.tm_year+100;
				extime.tm_mon = extime.tm_mon-1;

			    exptime = mktime(&extime);
			    profile.validTo = exptime;

//				char * unixtime = ctime(&exptime);
//				printf("<--- Valid Till = %s --->\n",unixtime);
			}
  		}
		/*---------------------------------------------------------------------------*/
		if (response >= 4)   {           // total required key 6
			TxDefaultProfileCon2[index] = profile;
			printf("<--- Save TxDefaultProfileCon2 ---->\n");
			UpdateProfile();
			return 1;
		}
		/*---------------------------------------------------------------------------*/
		else { return 0; }
      }
	return 0;
}
/*******************************************************************************************************************/
/********************************************* Extract gun one TxProfile *******************************************/
/*******************************************************************************************************************/
uint8_t GetTxProfile(uint8_t ConnId, char * jsonstr)
{
	//int index; uint8_t tempstacklevel = 0;

	uint8_t response = 0;
	TypedefProfileInfo profile = {0};
	char * pstr = strstr(jsonstr,"csChargingProfiles");

	/*---------------------------------------------------------------------------------------------------------*/
	//		if(strstr(jsonstr,"transactionId") == 0) { return 0; }
	/*---------------------------------------------------------------------------*/
	pstr = strstr(jsonstr,"transactionId");
	if (pstr) {
		uint32_t sl = 0;
		sscanf(pstr+15,"%lu",&sl);
		if(Conn1OcppSes.transactionId != sl) { return 0; }
		profile.TransID = sl;
		response++;
	}
	else {	return 0;	}
	/*---------------------------------------------------------------------------*/

	pstr = strstr(jsonstr,"connectorId");  //Required
	if (pstr)
	{
	  pstr+=11;
	  if (strstr(pstr,":0,"))  { profile.ConnectorId = 0; }
	  else if (strstr(pstr,":1,"))  { profile.ConnectorId = 1;  }
	  else if (strstr(pstr,":2,"))  { profile.ConnectorId = 2;  response++; }
	}
	/*---------------------------------------------------------------------------*/

	pstr = strstr(jsonstr,"chargingProfileId"); //Required                  // Get charging profile kind
	if (pstr) {
		unsigned int sl = 0;
		sscanf(pstr+19,"%u",&sl);
		profile.chargingProfileId = sl;
		response++;
	}
	/*---------------------------------------------------------------------------*/

	pstr = strstr(jsonstr,"stackLevel"); //Required                          // Get stack level
	if (pstr) {
		unsigned int sl = 0;
		sscanf(pstr+12,"%u",&sl);
		profile.StackLevel = sl;
		response++;
	}
	/*---------------------------------------------------------------------------*/

	if(strstr(jsonstr,"chargingProfileKind"))     //Required
	{
		if (strstr(jsonstr,"Absolute"))  { profile.chargingProfileKind = Absolute; }
		else if (strstr(jsonstr,"Recurring"))  { profile.chargingProfileKind = Recurring; }
		else if (strstr(jsonstr,"Relative"))  { profile.chargingProfileKind = Relative; }
		response++;
	}
	/*---------------------------------------------------------------------------*/

	if (strstr(jsonstr,"recurrencyKind"))
	{
		if (strstr(jsonstr,"Daily"))  { profile.RecurrencyKind = Daily;	}
		else if (strstr(jsonstr,"Weekly"))  { profile.RecurrencyKind = Weekly; }
	}
	/*---------------------------------------------------------------------------*/

	if (strstr(jsonstr,"chargingSchedule") != 0)     //Required
	{
		/*---------------------------------------------------------------------------*/
		pstr = strstr(jsonstr,"duration");
		if (pstr) {
			unsigned int du = 0;
			sscanf(pstr+10,"%u",&du);
			profile.duration = du;
			if (profile.duration > 604800) { profile.duration = 0; }
		}
		/*---------------------------------------------------------------------------*/
		pstr = strstr(jsonstr,"startSchedule");                 // Get profile start schedule
		if (pstr) {
			pstr = pstr+18; time_t exptime; struct tm extime;

			if (sscanf(pstr,"%2d-%2d-%2dT%2d:%2d:%2d",&extime.tm_year,&extime.tm_mon,&extime.tm_mday,&extime.tm_hour,&extime.tm_min,&extime.tm_sec) == 6)
			{
				extime.tm_year = extime.tm_year+100;
				extime.tm_mon = extime.tm_mon-1;

				exptime = mktime(&extime);
				profile.StartSchedule = exptime;

				//char * unixtime = ctime(&exptime);
				//printf("<--- CP_MaxProfile StartSchedule  = %s --->\n",unixtime);
			}
		}
		/*---------------------------------------------------------------------------*/
		pstr = strstr(jsonstr,"chargingRateUnit");   //Required          // Get charging rate unit
		if (pstr) {
			if (strstr(pstr,"\"W\""))  { profile.chargingRateUnit = Watt; }
			else if (strstr(pstr,"\"A\""))  { profile.chargingRateUnit = Amp; }
			response++;
		}
		/*---------------------------------------------------------------------------*/
		pstr = strstr(jsonstr,"minChargingRate");    //Required
		if (pstr) {
			float mcr = 0;
			sscanf(pstr+17,"%f",&mcr);
			profile.minChargingRate = mcr;
			response++;
		}
		/*---------------------------------------------------------------------------*/
		if (strstr(jsonstr,"chargingSchedulePeriod") != 0)
		{
			if ((strstr(jsonstr,"startPeriod") != 0) && (strstr(jsonstr,"limit") != 0))
			{
				pstr = strstr(jsonstr,"startPeriod");   //Required
				for (uint8_t x = 0;x < SSPCount;x++)
				{
					pstr = strstr(pstr,"startPeriod");     //Required
					if (pstr)
					{
						uint32_t sp = 0;

						sscanf(pstr+13,"%lu",&sp); pstr += 13;
						profile.StartPeriod[x] = sp;
						profile.MaxStartPeriodNum = x;

						if (profile.RecurrencyKind == Daily) { if (profile.StartPeriod[x] > 86400) {  return 0;  } }
						else if (profile.RecurrencyKind == Weekly) { if (profile.StartPeriod[x] > 604800) {  return 0;  } }
					}
				}
				pstr = strstr(jsonstr,"chargingSchedulePeriod");   //Required
				for (uint8_t x = 0;x < SSPCount;x++)
				{
					pstr = strstr(pstr,"limit");     //Required
					if (pstr)
					{
						float limit = 0;

						pstr = strstr(pstr,"limit");
						sscanf(pstr+7,"%f",&limit); pstr += 7;
						profile.limit[x] = limit;

						if(profile.chargingRateUnit == Amp)  { if(limit > 80)	{ return 0; }	}
					}
				}
				if (profile.MaxStartPeriodNum >= SSPCount) 	{ return 0;	}
				response++;
			}
		}
		/*---------------------------------------------------------------------------*/
	}
	/*---------------------------------------------------------------------------*/
	pstr = strstr(jsonstr,"validFrom");
	if (pstr) {
		pstr = pstr+14; time_t exptime; struct tm extime;

		if (sscanf(pstr,"%2d-%2d-%2dT%2d:%2d:%2d",&extime.tm_year,&extime.tm_mon,&extime.tm_mday,&extime.tm_hour,&extime.tm_min,&extime.tm_sec) == 6)
		{
			extime.tm_year = extime.tm_year+100;
			extime.tm_mon = extime.tm_mon-1;

			exptime = mktime(&extime);
			profile.validFrom = exptime;

//			char * unixtime = ctime(&exptime);
//			printf("<--- Valid From  = %s --->\n",unixtime);
		}
	}
	/*---------------------------------------------------------------------------*/
	pstr = strstr(jsonstr,"validTo");

	if (pstr) {
		pstr = pstr+12; time_t exptime; struct tm extime;

		if (sscanf(pstr,"%2d-%2d-%2dT%2d:%2d:%2d",&extime.tm_year,&extime.tm_mon,&extime.tm_mday,&extime.tm_hour,&extime.tm_min,&extime.tm_sec) == 6)
		{
			extime.tm_year = extime.tm_year+100;
			extime.tm_mon = extime.tm_mon-1;

			exptime = mktime(&extime);
			TxProfileConn1.validTo = exptime;

//			char * unixtime = ctime(&exptime);
//			printf("<--- Valid Till = %s --->\n",unixtime);
		}
	}
	/*---------------------------------------------------------------------------*/
	if (response >= 3)   {           // total required key 6

		if (ConnId == 1) { TxProfileConn1 = profile; }
		else if (ConnId == 2) { TxProfileConn2 = profile; }

		printf("<--- TxProfileConn1.StartPeriod[0] = %lu --->\n",TxProfileConn1.StartPeriod[0]);
		printf("<--- TxProfileConn1.StartPeriod[1] = %lu --->\n",TxProfileConn1.StartPeriod[1]);
		printf("<--- TxProfileConn1.limit[0] = %f --->\n",TxProfileConn1.limit[0]);
		printf("<--- TxProfileConn1.limit[1] = %f --->\n",TxProfileConn1.limit[1]);
		return 1;
	}
	else { return 0; }
	/*---------------------------------------------------------------------------*/
	return 0;
	/*---------------------------------------------------------------------------*/
}
/*******************************************************************************************************************/
/********************************************* Extract gun one TxProfile *******************************************/
/*******************************************************************************************************************/
uint8_t GetConn1TxProfile(char * jsonstr)
{
	//int index; uint8_t tempstacklevel = 0;

	uint8_t response = 0;
	TypedefProfileInfo profile = {0};

	char * pstr = strstr(jsonstr,"csChargingProfiles");

	/*---------------------------------------------------------------------------------------------------------*/
	//		if(strstr(jsonstr,"transactionId") == 0) { return 0; }
	/*---------------------------------------------------------------------------*/
	pstr = strstr(jsonstr,"transactionId");
	if (pstr) {
		uint32_t sl = 0;
		sscanf(pstr+15,"%lu",&sl);
		if(Conn1OcppSes.transactionId != sl) { return 0; }
		profile.TransID = sl;
		response++;
	}
	else
	{
		return 0;
	}
	/*---------------------------------------------------------------------------*/

	pstr = strstr(jsonstr,"connectorId");  //Required
	if (pstr)
	{
	  pstr+=11;
	  if (strstr(pstr,":0,"))  { profile.ConnectorId = 0; }
	  else if (strstr(pstr,":1,"))  { profile.ConnectorId = 1;  }
	  else if (strstr(pstr,":2,"))  { profile.ConnectorId = 2;  response++; }
	}
	/*---------------------------------------------------------------------------*/

	pstr = strstr(jsonstr,"chargingProfileId"); //Required                  // Get charging profile kind
	if (pstr) {
		unsigned int sl = 0;
		sscanf(pstr+19,"%u",&sl);
		profile.chargingProfileId = sl;
		response++;
	}
	/*---------------------------------------------------------------------------*/

	pstr = strstr(jsonstr,"stackLevel"); //Required                          // Get stack level
	if (pstr) {
		unsigned int sl = 0;
		sscanf(pstr+12,"%u",&sl);
		profile.StackLevel = sl;
		response++;
	}
	/*---------------------------------------------------------------------------*/

	if(strstr(jsonstr,"chargingProfileKind"))     //Required
	{
		if (strstr(jsonstr,"Absolute"))  { profile.chargingProfileKind = Absolute; }
		else if (strstr(jsonstr,"Recurring"))  { profile.chargingProfileKind = Recurring; }
		else if (strstr(jsonstr,"Relative"))  { profile.chargingProfileKind = Relative; }
		response++;
	}
	/*---------------------------------------------------------------------------*/

	if (strstr(jsonstr,"recurrencyKind"))
	{
		if (strstr(jsonstr,"Daily"))  { profile.RecurrencyKind = Daily;	}
		else if (strstr(jsonstr,"Weekly"))  { profile.RecurrencyKind = Weekly; }
	}
	/*---------------------------------------------------------------------------*/

	if (strstr(jsonstr,"chargingSchedule") != 0)     //Required
	{
		/*---------------------------------------------------------------------------*/
		pstr = strstr(jsonstr,"duration");
		if (pstr) {
			unsigned int du = 0;
			sscanf(pstr+10,"%u",&du);
			profile.duration = du;
			if (profile.duration > 604800) { profile.duration = 0; }
		}
		/*---------------------------------------------------------------------------*/
		pstr = strstr(jsonstr,"startSchedule");                 // Get profile start schedule
		if (pstr) {
			pstr = pstr+18; time_t exptime; struct tm extime;

			if (sscanf(pstr,"%2d-%2d-%2dT%2d:%2d:%2d",&extime.tm_year,&extime.tm_mon,&extime.tm_mday,&extime.tm_hour,&extime.tm_min,&extime.tm_sec) == 6)
			{
				extime.tm_year = extime.tm_year+100;
				extime.tm_mon = extime.tm_mon-1;

				exptime = mktime(&extime);
				profile.StartSchedule = exptime;

				char * unixtime = ctime(&exptime);
				printf("<--- TxProfile CH_1 StartSchedule  = %s --->\n",unixtime);

			}
		}
		/*---------------------------------------------------------------------------*/
		pstr = strstr(jsonstr,"chargingRateUnit");   //Required          // Get charging rate unit
		if (pstr) {
			if (strstr(pstr,"\"W\""))  { profile.chargingRateUnit = Watt; }
			else if (strstr(pstr,"\"A\""))  { profile.chargingRateUnit = Amp; }
			response++;
		}
		/*---------------------------------------------------------------------------*/
		pstr = strstr(jsonstr,"minChargingRate");    //Required
		if (pstr) {
			float mcr = 0;
			sscanf(pstr+17,"%f",&mcr);
			profile.minChargingRate = mcr;
			response++;
		}
		/*---------------------------------------------------------------------------*/
		if (strstr(jsonstr,"chargingSchedulePeriod") != 0)
		{
			if ((strstr(jsonstr,"startPeriod") != 0) && (strstr(jsonstr,"limit") != 0))
			{
				pstr = strstr(jsonstr,"startPeriod");   //Required
				for (uint8_t x = 0;x < SSPCount;x++)
				{
					pstr = strstr(pstr,"startPeriod");     //Required
					if (pstr)
					{
						uint32_t sp = 0;

						sscanf(pstr+13,"%lu",&sp); pstr += 13;
						profile.StartPeriod[x] = sp;
						profile.MaxStartPeriodNum = x;

						if (profile.RecurrencyKind == Daily) { if (profile.StartPeriod[x] > 86400) {  return 0;  } }
						else if (profile.RecurrencyKind == Weekly) { if (profile.StartPeriod[x] > 604800) {  return 0;  } }
					}
				}
				pstr = strstr(jsonstr,"chargingSchedulePeriod");   //Required
				for (uint8_t x = 0;x < SSPCount;x++)
				{
					pstr = strstr(pstr,"limit");     //Required
					if (pstr)
					{
						float limit = 0;

						pstr = strstr(pstr,"limit");
						sscanf(pstr+7,"%f",&limit); pstr += 7;
						profile.limit[x] = limit;

						if(profile.chargingRateUnit == Amp)  { if(limit > 80)	{ return 0; }	}
					}
				}
				if (profile.MaxStartPeriodNum >= SSPCount) 	{ return 0;	}
				response++;
			}
		}
		/*---------------------------------------------------------------------------*/
	}
	/*---------------------------------------------------------------------------*/
	pstr = strstr(jsonstr,"validFrom");
	if (pstr) {
		pstr = pstr+14; time_t exptime; struct tm extime;

		if (sscanf(pstr,"%2d-%2d-%2dT%2d:%2d:%2d",&extime.tm_year,&extime.tm_mon,&extime.tm_mday,&extime.tm_hour,&extime.tm_min,&extime.tm_sec) == 6)
		{
			extime.tm_year = extime.tm_year+100;
			extime.tm_mon = extime.tm_mon-1;

			exptime = mktime(&extime);
			profile.validFrom = exptime;

//			char * unixtime = ctime(&exptime);
//			printf("<--- Valid From  = %s --->\n",unixtime);
		}
	}
	/*---------------------------------------------------------------------------*/
	pstr = strstr(jsonstr,"validTo");

	if (pstr) {
		pstr = pstr+12; time_t exptime; struct tm extime;

		if (sscanf(pstr,"%2d-%2d-%2dT%2d:%2d:%2d",&extime.tm_year,&extime.tm_mon,&extime.tm_mday,&extime.tm_hour,&extime.tm_min,&extime.tm_sec) == 6)
		{
			extime.tm_year = extime.tm_year+100;
			extime.tm_mon = extime.tm_mon-1;

			exptime = mktime(&extime);
			TxProfileConn1.validTo = exptime;

//			char * unixtime = ctime(&exptime);
//			printf("<--- Valid Till = %s --->\n",unixtime);
		}
	}
	/*---------------------------------------------------------------------------*/
	if (response >= 3)   {           // total required key 6
		ClearTxProfileOfCH_1();
		TxProfileConn1 = profile;
		printf("<--- TxProfileConn1.StartPeriod[0] = %lu --->\n",TxProfileConn1.StartPeriod[0]);
		printf("<--- TxProfileConn1.StartPeriod[1] = %lu --->\n",TxProfileConn1.StartPeriod[1]);
		printf("<--- TxProfileConn1.limit[0] = %f --->\n",TxProfileConn1.limit[0]);
		printf("<--- TxProfileConn1.limit[1] = %f --->\n",TxProfileConn1.limit[1]);
		printf("<--- TxProfileConn1.duration = %lu --->\n",TxProfileConn1.duration);
		return 1;
	}
	else { return 0; }
	/*---------------------------------------------------------------------------*/
	return 0;
	/*---------------------------------------------------------------------------*/
}
/*******************************************************************************************************************/
/********************************************* Extract gun two TxProfile *******************************************/
/*******************************************************************************************************************/
uint8_t GetConn2TxProfile(char * jsonstr)
{
	//int index;   uint8_t tempstacklevel = 0;
	uint8_t response = 0;
	TypedefProfileInfo profile = {0};

	char * pstr = strstr(jsonstr,"csChargingProfiles");

	/*---------------------------------------------------------------------------------------------------------*/
	//		if (strstr(jsonstr,"Relative")) { }  	else {  return 0; }

	if(strstr(jsonstr,"transactionId") == 0) { return 0; }
	/*---------------------------------------------------------------------------*/
	pstr = strstr(jsonstr,"transactionId");
	if (pstr) {
		uint32_t sl = 0;
		sscanf(pstr+15,"%lu",&sl);
		if (Conn2OcppSes.transactionId != sl) {
			printf("<---- Error Transaction Id not matched ---->\n");
			return 0; }
		profile.TransID = sl;
		response++;
	}
	else
	{
		printf("<---- Error Transaction Id not found ---->\n");
		return 0;
	}
	/*---------------------------------------------------------------------------*/

	pstr = strstr(jsonstr,"chargingProfileId"); //Required                  // Get charging profile kind
	if (pstr) {
		unsigned int sl = 0;
		sscanf(pstr+19,"%u",&sl);
		profile.chargingProfileId = sl;
		response++;
	}
	/*---------------------------------------------------------------------------*/

	pstr = strstr(jsonstr,"stackLevel"); //Required                          // Get stack level
	if (pstr) {
		unsigned int sl = 0;
		sscanf(pstr+12,"%u",&sl);
		profile.StackLevel = sl;
		response++;
	}
	/*---------------------------------------------------------------------------*/

	pstr = strstr(jsonstr,"connectorId");  //Required
	if (pstr)
	{
	  pstr+=11;
	  if (strstr(pstr,":0,"))  { profile.ConnectorId = 0; }
	  else if (strstr(pstr,":1,"))  { profile.ConnectorId = 1;  }
	  else if (strstr(pstr,":2,"))  { profile.ConnectorId = 2;  response++; }
	}
	/*---------------------------------------------------------------------------*/

	if (strstr(jsonstr,"chargingProfileKind"))     //Required
	{
		if (strstr(jsonstr,"Absolute"))  { profile.chargingProfileKind = Absolute; }
		else if (strstr(jsonstr,"Recurring"))  { profile.chargingProfileKind = Recurring; }
		else if (strstr(jsonstr,"Relative"))  { profile.chargingProfileKind = Relative; }
		response++;
	}
	/*---------------------------------------------------------------------------*/

	if (strstr(jsonstr,"recurrencyKind"))
	{
		if (strstr(jsonstr,"Daily"))  { profile.RecurrencyKind = Daily;	}
		else if (strstr(jsonstr,"Weekly"))  { profile.RecurrencyKind = Weekly; }
	}
	/*---------------------------------------------------------------------------*/

	if (strstr(jsonstr,"chargingSchedule") != 0)     //Required
	{
		/*---------------------------------------------------------------------------*/
		pstr = strstr(jsonstr,"duration");
		if (pstr) {
			unsigned int du = 0;
			sscanf(pstr+10,"%u",&du);
			profile.duration = du;
			if (profile.duration > 604800) { profile.duration = 0; }
		}
		/*---------------------------------------------------------------------------*/
		pstr = strstr(jsonstr,"startSchedule");                 // Get profile start schedule
		if (pstr) {
			pstr = pstr+18; time_t exptime; struct tm extime;

			if (sscanf(pstr,"%2d-%2d-%2dT%2d:%2d:%2d",&extime.tm_year,&extime.tm_mon,&extime.tm_mday,&extime.tm_hour,&extime.tm_min,&extime.tm_sec) == 6)
			{
				extime.tm_year = extime.tm_year+100;
				extime.tm_mon = extime.tm_mon-1;

				exptime = mktime(&extime);
				profile.StartSchedule = exptime;

//  					char * unixtime = ctime(&exptime);
//  					printf("<--- CP_MaxProfile StartSchedule  = %s --->\n",unixtime);
			}
		}

		/*---------------------------------------------------------------------------*/
		pstr = strstr(jsonstr,"chargingRateUnit");   //Required          // Get charging rate unit
		if (pstr) {
			if (strstr(pstr,"\"W\""))  { profile.chargingRateUnit = Watt; }
			else if (strstr(pstr,"\"A\""))  { profile.chargingRateUnit = Amp; }
			response++;
		}
		/*---------------------------------------------------------------------------*/
		pstr = strstr(jsonstr,"minChargingRate");    //Required
		if(pstr) {
			float mcr = 0;
			sscanf(pstr+17,"%f",&mcr);
			profile.minChargingRate = mcr;
			response++;
		}
		/*---------------------------------------------------------------------------*/
		if (strstr(jsonstr,"chargingSchedulePeriod") != 0)
		{
			if ((strstr(jsonstr,"startPeriod") != 0) && (strstr(jsonstr,"limit") != 0))
			{
				pstr = strstr(jsonstr,"startPeriod");   //Required
				for (uint8_t x = 0;x < SSPCount;x++)
				{
					pstr = strstr(pstr,"startPeriod");     //Required
					if (pstr)
					{
						uint32_t sp = 0;

						sscanf(pstr+13,"%lu",&sp); pstr += 13;
						profile.StartPeriod[x] = sp;
						profile.MaxStartPeriodNum = x;

						if (profile.RecurrencyKind == Daily) { if (profile.StartPeriod[x] > 86400) {  return 0;  } }
						else if (profile.RecurrencyKind == Weekly) { if (profile.StartPeriod[x] > 604800) {  return 0;  } }
					}
				}
				pstr = strstr(jsonstr,"chargingSchedulePeriod");   //Required
				for (uint8_t x = 0;x < SSPCount;x++)
				{
					pstr = strstr(pstr,"limit");     //Required
					if (pstr)
					{
						float limit = 0;

						pstr = strstr(pstr,"limit");
						sscanf(pstr+7,"%f",&limit); pstr += 7;
						profile.limit[x] = limit;

						if(profile.chargingRateUnit == Amp)  { if(limit > 80)	{ return 0; }	}
					}
				}
				if (profile.MaxStartPeriodNum >= SSPCount) 	{ return 0;	}
				response++;
			}
		}
		/*---------------------------------------------------------------------------*/
	}
	/*---------------------------------------------------------------------------*/
	pstr = strstr(jsonstr,"validFrom");
	if (pstr) {
		pstr = pstr+14; time_t exptime; struct tm extime;

		if (sscanf(pstr,"%2d-%2d-%2dT%2d:%2d:%2d",&extime.tm_year,&extime.tm_mon,&extime.tm_mday,&extime.tm_hour,&extime.tm_min,&extime.tm_sec) == 6)
		{
			extime.tm_year = extime.tm_year+100;
			extime.tm_mon = extime.tm_mon-1;

			exptime = mktime(&extime);
			profile.validFrom = exptime;

//			char * unixtime = ctime(&exptime);
//			printf("<--- Valid From  = %s --->\n",unixtime);
		}
	}
	/*---------------------------------------------------------------------------*/
	pstr = strstr(jsonstr,"validTo");
	if (pstr) {
		pstr = pstr+12; time_t exptime; struct tm extime;

		if (sscanf(pstr,"%2d-%2d-%2dT%2d:%2d:%2d",&extime.tm_year,&extime.tm_mon,&extime.tm_mday,&extime.tm_hour,&extime.tm_min,&extime.tm_sec) == 6)
		{
			extime.tm_year = extime.tm_year+100;
			extime.tm_mon = extime.tm_mon-1;

			exptime = mktime(&extime);
			profile.validTo = exptime;

//			char * unixtime = ctime(&exptime);
//			printf("<--- Valid Till = %s --->\n",unixtime);
		}
	}
	/*---------------------------------------------------------------------------*/
	if (response >= 3)   {           // total required key 6
		ClearTxProfileOfCH_2();
		TxProfileConn2 = profile;  return 1;
	}
	/*---------------------------------------------------------------------------*/
	else {printf("<--- Error: profile response  --->\n"); return 0; }
	/*---------------------------------------------------------------------------------------------------------*/
	return 0;
}
/*******************************************************************************************************************/
/****************************************** Clear Charge Point Max Profile *****************************************/
/*******************************************************************************************************************/
uint8_t ClearChargePointMaxProfile(char * jsonstr)
{
	uint8_t index = 0, tempstacklevel = 0;
	char * pstr = strstr(jsonstr,"stackLevel");

	if (pstr) {  unsigned int sl = 0;  sscanf(pstr+12,"%u",&sl);  tempstacklevel = sl;  }

	pstr = strstr(jsonstr,"connectorId");
	if (pstr)
	{
	  pstr+=11;
	  if (strstr(pstr,":0"))
	  {
		    for (index = 0;index < TDPCountGun1;index++)   {
		    	if (CP_MaxProfile[index].StackLevel == tempstacklevel) {

		    		ClearTxDefProfile(&CP_MaxProfile[index]); // Clear profile
		    		printf("<---- Clear CP_MaxProfile ---->\n");
		    		ProfileFlag.CPMPro_Flag = RESET;
		    		UpdateProfile();  return 1;
		    	}
		    }
	  } else {   return 0;   }
	}
	return 0;
}
/*******************************************************************************************************************/
/**************************************** Clear Transaction  Default Profile ***************************************/
/*******************************************************************************************************************/
uint8_t ClearTxDefaultProfile(char * jsonstr)
{
	uint8_t index = 0, tempstacklevel = 0;
	char * pstr = strstr(jsonstr,"stackLevel");

	if (pstr) {  unsigned int sl = 0;  sscanf(pstr+12,"%u",&sl);  tempstacklevel = sl; }

	pstr = strstr(jsonstr,"connectorId");
	if (pstr)
	{
	  pstr+=11;
	  if (strstr(pstr,":1,"))
	  {
		    for (index = 0;index < TDPCountGun1;index++)   {
		    	if (TxDefaultProfileCon1[index].StackLevel == tempstacklevel) {

		    		ClearTxDefProfile(&TxDefaultProfileCon1[index]); // Clear profile
		    		printf("<---- Clear TxDefaultProfileCon1 ---->\n");
		    		ProfileFlag.TxDeProConn1_Flag = RESET;
		    		UpdateProfile();  return 1;
		    	}
		    }
	  }
//	  else if (strstr(pstr,":2,"))
//	  {
//		    for (index = 0;index < TDPCountGun2;index++)   {
//		    	if (TxDefaultProfileCon2[index].StackLevel == tempstacklevel) {
//
//		    		ClearTxDefProfile(&TxDefaultProfileCon2[index]); // Clear profile
//		    		printf("<---- Clear TxDefaultProfileCon2 ---->\n");
//		    		ProfileFlag.TxDeProConn2_Flag = RESET;
//		    		UpdateProfile();  return 1;
//		    	}
//		    }
//	  }
	  if (strstr(pstr,":0,"))
	  {
		    for (index = 0;index < TDPCountGun0;index++)   {
		    	if (TxDefaultProfileCon0[index].StackLevel == tempstacklevel) {

		    		ClearTxDefProfile(&TxDefaultProfileCon0[index]); // Clear profile
		    		printf("<---- Clear TxDefaultProfileCon0 ---->\n");
		    		ProfileFlag.TxDeProConn0_Flag = RESET;
		    		UpdateProfile();  return 1;
		    	}
		    }
	  }
	  else { return 0; }
	}
	return 0;
}
/*******************************************************************************************************************/
/********************************************** Clear TxDefaulte Profile *******************************************/
/*******************************************************************************************************************/
uint8_t ClearTxDefProfile(TypedefProfileInfo * profile)
{
	profile->StackLevel = 0xFF;
	profile->ConnectorId = 0xFF;
	profile->RecurrencyKind = 0xFF;
	profile->chargingRateUnit = 0xFF;
	profile->MaxStartPeriodNum = 0xFF;
	profile->chargingProfileKind = 0xFF;
	profile->ChargingProfilePurpose = 0xFF;

	profile->duration = 0xFFFF;
	profile->chargingProfileId = 0xFFFF;

	profile->StartSchedule = 0xFFFFFFFF;
	profile->validFrom = 0xFFFFFFFF;
	profile->validTo = 0xFFFFFFFF;

	profile->minChargingRate = 0xFFFFFFFF;

	memset(profile->StartPeriod,0xFFFFFFFF,sizeof(profile->StartPeriod));
	for(uint8_t i = 0;i<SSPCount;i++) { profile->limit[i] = 0xFFFFFFFF; }

	printf("<---- Clear ClearTxDefProfile ---->\n");
	UpdateProfile();

	return 1;
}
/*******************************************************************************************************************/
/********************************************* Clear Transaction Profile *******************************************/
/*******************************************************************************************************************/
uint8_t ClearTxProfile(char * jsonstr)
{
	int index;
	uint8_t tempstacklevel = 0;
	char * pstr = strstr(jsonstr,"stackLevel");

	if (pstr) { unsigned int sl = 0;  sscanf(pstr+12,"%u",&sl); tempstacklevel = sl;  }

	pstr = strstr(jsonstr,"connectorId");
	if (pstr)
	{
	  pstr+=11;
	  if (strstr(pstr,":1,"))
	  {
		    for (index = 0;index < TDPCountGun1;index++)   {

		    	if (TxProfileConn1.StackLevel == tempstacklevel) {

		    		ProfileFlag.TxProConn1_Flag = RESET;

		    		TxProfileConn1.ChargingProfilePurpose = 0;
		    		TxProfileConn1.StackLevel = 0;
		    		TxProfileConn1.ConnectorId = 0;
		    		TxProfileConn1.chargingProfileId = 0;
		    		TxProfileConn1.chargingProfileKind = 0;
		    		TxProfileConn1.chargingRateUnit = 0;
		    		TxProfileConn1.duration = 0;
		    		TxProfileConn1.minChargingRate = 0;

		    		memset(TxProfileConn1.StartPeriod,0,sizeof(TxProfileConn1.StartPeriod));
		    		for(uint8_t i = 0;i<SSPCount;i++) { TxProfileConn1.limit[i] = 0; }

		    		if(Gun1TxProfile == 1) { Gun1TxProfile = NoProfile; }

		    		return 1;
		    	}
		    }
	  }
//	  else if (strstr(pstr,":2,"))
//	  {
//		    for (index = 0;index < TDPCountGun2;index++)   {
//
//		    	if (TxProfileConn2.StackLevel == tempstacklevel) {
//
//		    		ProfileFlag.TxProConn2_Flag = RESET;
//
//		    		TxProfileConn2.ChargingProfilePurpose = 0;
//		    		TxProfileConn2.StackLevel = 0;
//		    		TxProfileConn2.ConnectorId = 0;
//		    		TxProfileConn2.chargingProfileId = 0;
//		    		TxProfileConn2.chargingProfileKind = 0;
//		    		TxProfileConn2.chargingRateUnit = 0;
//		    		TxProfileConn2.duration = 0;
//		    		TxProfileConn2.minChargingRate = 0;
//
//		    		memset(TxProfileConn2.StartPeriod,0,sizeof(TxProfileConn2.StartPeriod));
//		    		for (uint8_t i = 0;i<SSPCount;i++) { TxProfileConn2.limit[i] = 0; }
//
//		    		//if(Gun2TxProfile == 1) { Gun2TxProfile = NoProfile; }
//
//		    		return 1;
//		    	}
//		    }
//	  }
	}
	return 1;
}

/*******************************************************************************************************************/
/**************************************** Set Current Limit To The Agent Board ********************************************/
/*******************************************************************************************************************/
uint8_t SetCurrentLimitToTheAgentBoard(void)                       // Function use to set PWM level into slave board
{

//	float Ch1Amp = 0, Ch2Amp = 0;
//	/*---------------------------------------------------------------------------------------------------------*/
//	/*TxProfile*/
//	/*---------------------------------------------------------------------------------------------------------*/
//	if ((ProfileFlag.TxProConn1_Flag == RESET) && (ProfileFlag.TxProConn2_Flag == SET))
//	{
//		if (Conn2MaxLimit <= CPMaxLimit) {
//			Ch2Amp = Conn2MaxLimit;
//			L_Power = CPMaxLimit - Conn2MaxLimit;
//			if (L_Power > 80)  {
//				if (TxDefCh0Limit){Ch1Amp = TxDefCh0Limit;}
//				else {Ch1Amp = 80; }
//				 }
//			else if (Conn1MaxLimit < L_Power){ Ch1Amp = Conn1MaxLimit; }
//		}
//		else {
//			Ch2Amp = 80;
//			L_Power = CPMaxLimit - Conn2MaxLimit;
//			if (L_Power > 80)  {  Ch1Amp = 80; }
//			else if (Conn1MaxLimit < L_Power){ Ch1Amp = Conn1MaxLimit; }
////			Ch2Amp = Conn2MinLimit;
//		}
//		/*---------------------------------------------------------------------------------------------------------*/
//		Ch2Amp = Ch2Amp; //CurrentLookUpTable(Ch2Amp);
//		Ch1Amp = Ch1Amp; //CurrentLookUpTable(Ch1Amp);
//		/*---------------------------------------------------------------------------------------------------------*/
//	}
//	/*---------------------------------------------------------------------------------------------------------*/
//	else if ((ProfileFlag.TxProConn1_Flag == SET) && (ProfileFlag.TxProConn2_Flag == RESET))
//	{
//		if (Conn1MaxLimit <= CPMaxLimit) {
//			Ch1Amp = Conn1MaxLimit;
//			L_Power = CPMaxLimit - Conn1MaxLimit;
//			if (L_Power > 80)  {
//				if (TxDefCh0Limit){ Ch2Amp = TxDefCh0Limit;  }
//				else {Ch2Amp = 80; }
//			}
//			else if (Conn2MaxLimit < L_Power){ Ch2Amp = Conn2MaxLimit; }
//		}
//		else {
//			Ch1Amp = 80;
//			L_Power = CPMaxLimit - Conn1MaxLimit;
//			if (L_Power > 80)  {  Ch2Amp = 80; }
//			else if (Conn2MaxLimit < L_Power){ Ch2Amp = Conn2MaxLimit; }
////			Ch1Amp = Conn1MinLimit;
//		}
//		/*---------------------------------------------------------------------------------------------------------*/
//		Ch2Amp = Ch2Amp; //CurrentLookUpTable(Ch2Amp);
//		Ch1Amp = Ch1Amp; //CurrentLookUpTable(Ch1Amp);
//		/*---------------------------------------------------------------------------------------------------------*/
//	}
//	/*---------------------------------------------------------------------------------------------------------*/
//	else if ((ProfileFlag.TxProConn1_Flag == SET) && (ProfileFlag.TxProConn2_Flag == SET))
//	{
//		uint8_t mlimit = Conn1MaxLimit + Conn2MaxLimit;
//		uint8_t llimit = Conn1MinLimit + Conn2MinLimit;
//
//		if (mlimit <= CPMaxLimit)
//		{
//			Ch1Amp = Conn1MaxLimit;
//			Ch2Amp = Conn2MaxLimit;
//		}
//		else
//		{
//			if (llimit > 2)
//			{
//				if ((llimit < CPMaxLimit)&&(Chrg1State.chargerstate == Charging) && (Chrg2State.chargerstate == Charging))
//				{  Ch1Amp = Conn1MinLimit; Ch2Amp = Conn2MinLimit;  }
//			}
//			else if (Chrg1State.chargerstate == Charging) { Ch1Amp = CPMaxLimit/2;  }
//			else if (Chrg2State.chargerstate == Charging) { Ch2Amp = CPMaxLimit/2;  }
//		}
//		/*---------------------------------------------------------------------------------------------------------*/
//		Ch2Amp = Ch2Amp; //CurrentLookUpTable(Ch2Amp);
//		Ch1Amp = Ch1Amp; //CurrentLookUpTable(Ch1Amp);
//		/*---------------------------------------------------------------------------------------------------------*/
//	}
//	/*---------------------------------------------------------------------------------------------------------*/
//	/*TxDefaultProfile*/
//	/*---------------------------------------------------------------------------------------------------------*/
//	else if ((ProfileFlag.TxDeProConn1_Flag == RESET) && (ProfileFlag.TxDeProConn2_Flag == SET))
//	{
//		uint8_t mlimit = Conn1MaxLimit + Conn2MaxLimit;
//		if (mlimit <= CPMaxLimit)
//		{
//			Ch2Amp = Conn2MaxLimit;
//			L_Power = CPMaxLimit - Conn2MaxLimit;
////			pwm1 = L_Power;
//			if (L_Power > 80) { Ch1Amp = 80; }
//			else { Ch1Amp = L_Power; }
//		}
//		else  {
//			Ch2Amp = Conn2MaxLimit;
//			L_Power = CPMaxLimit - Conn2MaxLimit;
//			Ch1Amp = L_Power;
//		}
//		/*---------------------------------------------------------------------------------------------------------*/
//		Ch2Amp = Ch2Amp; //CurrentLookUpTable(Ch2Amp);
//		Ch1Amp = Ch1Amp; //CurrentLookUpTable(Ch1Amp);
//		/*---------------------------------------------------------------------------------------------------------*/
//	}
//	/*---------------------------------------------------------------------------------------------------------*/
//	else if ((ProfileFlag.TxDeProConn1_Flag == SET) && (ProfileFlag.TxDeProConn2_Flag == RESET))
//	{
//		uint8_t mlimit = Conn1MaxLimit + Conn2MaxLimit;
//		if (mlimit <= CPMaxLimit)
//		{
//			Ch1Amp = Conn1MaxLimit;
//			L_Power = CPMaxLimit - Conn1MaxLimit;
//			if (L_Power > 80) { Ch2Amp = 80; }
//			else { Ch2Amp = L_Power; }
//		}
//		else  {
//			Ch1Amp = Conn1MaxLimit;
//			L_Power = CPMaxLimit - Conn1MaxLimit;
//			Ch2Amp = L_Power;
//		}
//		/*---------------------------------------------------------------------------------------------------------*/
//		Ch2Amp = Ch2Amp; //CurrentLookUpTable(Ch2Amp);
//		Ch1Amp = Ch1Amp; //CurrentLookUpTable(Ch1Amp);
//		/*---------------------------------------------------------------------------------------------------------*/
//	}
//	/*---------------------------------------------------------------------------------------------------------*/
//	else if ((ProfileFlag.TxDeProConn1_Flag == SET) && (ProfileFlag.TxDeProConn2_Flag == SET))
//	{
//		uint8_t mlimit = Conn1MaxLimit + Conn2MaxLimit;
//		//uint8_t llimit = Conn1MinLimit + Conn2MinLimit;
//		if (mlimit <= CPMaxLimit) {  Ch1Amp = Conn1MaxLimit; Ch2Amp = Conn2MaxLimit;  }
//		else if (mlimit > CPMaxLimit)
//		{
//			Ch1Amp = CPMaxLimit/2;   //GetCurrentLimit(CPMaxLimit/2,1); //CPMaxLimit/2;
//			Ch2Amp = CPMaxLimit/2;   //GetCurrentLimit(CPMaxLimit/2,1); //CPMaxLimit/2;
//		}
//		/*---------------------------------------------------------------------------------------------------------*/
//		Ch2Amp = Ch2Amp; //CurrentLookUpTable(Ch2Amp);
//		Ch1Amp = Ch1Amp; //CurrentLookUpTable(Ch1Amp);
//		/*---------------------------------------------------------------------------------------------------------*/
//	}
//	/*---------------------------------------------------------------------------------------------------------*/
//	else if (ProfileFlag.TxDeProConn0_Flag == SET)
//	{
//		if (Conn1MaxLimit > EEPROMConfiguration.CH1CurrentLimit) {
//			Ch1Amp = EEPROMConfiguration.CH1CurrentLimit;
//		}
//		else { Ch1Amp = Conn1MaxLimit;  }
//		if (Conn2MaxLimit > EEPROMConfiguration.CH2CurrentLimit) {
//			Ch2Amp = EEPROMConfiguration.CH2CurrentLimit;
//		}
//		else { Ch2Amp = Conn2MaxLimit; }
//	}
//	/*---------------------------------------------------------------------------------------------------------*/
//	/*ChargePointMaxProfile*/
//	/*---------------------------------------------------------------------------------------------------------*/
//	else if (ProfileFlag.CPMPro_Flag == SET)
//	{
//		Ch1Amp = CPMaxLimit/2;
//		Ch2Amp = CPMaxLimit/2;
//		//if (ChrgConfig.LoadBalancing == RESET) { ChrgConfig.LoadBalancing = SET; }
//	}
//	/*---------------------------------------------------------------------------------------------------------*/
//	else
//	{
//		//if (ChrgConfig.LoadBalancing == SET) { ChrgConfig.LoadBalancing = RESET; }
//		CPMaxLimit = (EEPROMConfiguration.CH1CurrentLimit + EEPROMConfiguration.CH2CurrentLimit);
//
//		Conn1MaxLimit = Ch1Amp = EEPROMConfiguration.CH1CurrentLimit;
//		Conn2MaxLimit = Ch2Amp = EEPROMConfiguration.CH2CurrentLimit;
//	}
//	/*---------------------------------------------------------------------------------------------------------*/
//
//	if (Ch1Amp > EEPROMConfiguration.CH1CurrentLimit) { Ch1Amp = GetCurrentLimit(EEPROMConfiguration.CH1CurrentLimit,1);  }  else if(Ch1Amp == 0) { Ch1Amp = EEPROMConfiguration.CH1CurrentLimit; }
//	if (Ch2Amp > EEPROMConfiguration.CH2CurrentLimit) { Ch2Amp = GetCurrentLimit(EEPROMConfiguration.CH2CurrentLimit,1);  }  else if(Ch2Amp == 0) { Ch2Amp = EEPROMConfiguration.CH1CurrentLimit; }
//	/*---------------------------------------------------------------------------------------------------------*/
//
//    if (Ch1Amp <= Ch2Amp)
//    {
//    	switch(RS485AmpSetCmd)
//    	{
//    	case 0:
//    		if (Connector1.current != (uint8_t)Ch1Amp)
//    		{
//        		Ch1Req.uData = Ch1Amp; CH1Request_new(SetPWMLvl1,0);
//        		if (RS485LIMITDEBUG){printf("<--- Set CH_1 Current Limit = '%.2f'--->\n",Ch1Amp);}
//    		}
//    		RS485AmpSetCmd++;
//    		break;
//    	case 1:
//    		if (Connector2.current != (uint8_t)Ch2Amp)
//    		{
//        		Ch2Req.uData = Ch2Amp; CH2Request_new(SetPWMLvl2,0);
//        		if (RS485LIMITDEBUG){printf("<--- Set CH_2 Current Limit = '%.2f'--->\n",Ch2Amp);}
//    		}
//    		RS485AmpSetCmd = 0;
//    		break;
//    	default :  break;
//    	}
//    }
//    /*---------------------------------------------------------------------------------------------------------*/
//    else
//    {
//    	switch(RS485AmpSetCmd)
//    	{
//    	case 0:
//    		if (Connector2.current != (uint8_t)Ch2Amp)
//    		{
//        		Ch2Req.uData = Ch2Amp; CH2Request_new(SetPWMLvl2,0);
//        		if (RS485LIMITDEBUG){printf("<--- Set CH_2 Current Limit = '%.2f'--->\n",Ch2Amp);}
//    		}
//    		RS485AmpSetCmd++;
//    		break;
//    	case 1:
//    		if (Connector1.current != (uint8_t)Ch1Amp)
//			{
//        		Ch1Req.uData = Ch1Amp; CH1Request_new(SetPWMLvl1,0);
//        		if (RS485LIMITDEBUG){printf("<--- Set CH_1 Current Limit = '%.2f'--->\n",Ch1Amp);}
//			}
//    		RS485AmpSetCmd = 0;
//    		break;
//    	default : break;
//    	}
//    }
	/*---------------------------------------------------------------------------------------------------------*/
    /*For Testing Only */
//	if((Chrg1State.chargerstate == Charging) || (Chrg2State.chargerstate == Charging))
//	{  printf("<--- Connector one and two PWM = '%.2f','%.2f'--->\n",pwm1,pwm2);  }
    /*---------------------------------------------------------------------------------------------------------*/
	return 0;
}
/*******************************************************************************************************************/
/*********************************************** Get PWM Value *****************************************************/
/*******************************************************************************************************************/
float GetCurrentLimit(float val,uint8_t type)
{
	float ret = 0;
	/*---------------------------------------------------------------------------------------------------------*/
	switch(type)
	{
	//Amp
	case 1: ret = val;     break;
	//Watt // Watt  //205; //val/Connector1.ACvoltage;
	case 2:  ret = val/175;   break;
	default : break;
	}
	/*---------------------------------------------------------------------------------------------------------*/
//	float repwm = 0;
//	if ((ret >= 1) && (ret <= 51)) {  repwm = ret/0.6;  }
//	else if ((ret > 51) && (ret <= 80)) {  repwm = (ret/2.5)+64;  }
	/*---------------------------------------------------------------------------------------------------------*/
	return ret;
}
/*******************************************************************************************************************/
/********************************************* CurrentLookUpTable **************************************************/
/*******************************************************************************************************************/
float CurrentLookUpTable(float val)
{
	float ret = 0;
	/*---------------------------------------------------------------------------------------------------------*/
	if ((val >= 10)&&(val < 11)) { val = 10; }
	else  { ret = val*11/100;  ret += 0.2;  val += ret; }
	/*---------------------------------------------------------------------------------------------------------*/
	return val;
}
/*******************************************************************************************************************/
/******************************************* ClearBothTransactionProfile *******************************************/
/*******************************************************************************************************************/
void ClearBothTransactionProfile(void)
{
	ProfileFlag.TxProConn1_Flag = RESET;
	TxProfileConn1.ChargingProfilePurpose = 0;
	TxProfileConn1.StackLevel = 0;
	TxProfileConn1.ConnectorId = 0;
	TxProfileConn1.chargingProfileId = 0;
	TxProfileConn1.chargingProfileKind = 0;
	TxProfileConn1.chargingRateUnit = 0;
	TxProfileConn1.duration = 0;
	TxProfileConn1.minChargingRate = 0;

	memset(TxProfileConn1.StartPeriod,0,sizeof(TxProfileConn1.StartPeriod));
	for(uint8_t i = 0;i<SSPCount;i++) { TxProfileConn1.limit[i] = 0; }
	if(Gun1TxProfile == 1) { Gun1TxProfile = NoProfile; }

}
/*******************************************************************************************************************/
/******************************************* ClearTxProfileOfCH_1 *******************************************/
/*******************************************************************************************************************/
void ClearTxProfileOfCH_1(void)
{
	ProfileFlag.TxProConn1_Flag = RESET;
	memset(&TxProfileConn1,0,sizeof(TxProfileConn1));
	if(Gun1TxProfile != NoProfile) { Gun1TxProfile = NoProfile; }
	Ch1TxProfileState = 0;

}
/*******************************************************************************************************************/
/******************************************* ClearTxProfileOfCH_2 *******************************************/
/*******************************************************************************************************************/
void ClearTxProfileOfCH_2(void)
{
	ProfileFlag.TxProConn2_Flag = RESET;
	memset(&TxProfileConn2,0,sizeof(TxProfileConn2));
	if(Gun2TxProfile == 1) { Gun2TxProfile = NoProfile; }

	ProfileFlag.TxProConn2_Flag = RESET;
	memset(&TxProfileConn2,0,sizeof(TxProfileConn2));
	if(Gun2TxProfile != NoProfile) { Gun2TxProfile = NoProfile; }
	Ch2TxProfileState = 0;

}

void ClearAllProfileFlag(void)
{
	ProfileFlag.CPMPro_Flag = 0;
	ProfileFlag.TxDeProConn0_Flag = 0;
	ProfileFlag.TxDeProConn1_Flag = 0;
	ProfileFlag.TxDeProConn2_Flag = 0;
	ProfileFlag.TxProConn1_Flag = 0;
	ProfileFlag.TxProConn2_Flag = 0;

	if (Gun1TxProfile == 1) { Gun1TxProfile = NoProfile; }
	if (Gun2TxProfile == 1) { Gun2TxProfile = NoProfile; }

	printf("<---- RS485: Gun1TxProfile = '%u' ---->\n",Gun1TxProfile);
	printf("<---- RS485: Gun2TxProfile = '%u' ---->\n",Gun2TxProfile);

	printf("<---- RS485: ProfileFlag.CPMPro_Flag = '%u' ---->\n",ProfileFlag.CPMPro_Flag);
	printf("<---- RS485: ProfileFlag.TxDeProConn0_Flag = '%u' ---->\n",ProfileFlag.TxDeProConn0_Flag);
	printf("<---- RS485: ProfileFlag.TxDeProConn1_Flag = '%u' ---->\n",ProfileFlag.TxDeProConn1_Flag);
	printf("<---- RS485: ProfileFlag.TxDeProConn2_Flag = '%u' ---->\n",ProfileFlag.TxDeProConn2_Flag);
	printf("<---- RS485: ProfileFlag.TxProConn1_Flag = '%u' ---->\n",ProfileFlag.TxProConn1_Flag);
	printf("<---- RS485: ProfileFlag.TxProConn2_Flag = '%u' ---->\n",ProfileFlag.TxProConn2_Flag);
}
/****************************************************************************************************************************************/
/************************************************* Parse ClearTransMessage **************************************************************/
/****************************************************************************************************************************************/
/**
 * [2,\"8853613884185691:CCP\0,\"ClearChargingProfile\",{\"connectorId\":1,\"chargingProfilePurpose\":\"TxDefaultProfile\",
 * \"stackLevel\":1,\"id\":9}]
 */
void ParseClearProfileMessage(char *jsonstr, WebSock * wsPack)
{
	char * pstr = strstr(jsonstr,"chargingProfilePurpose");
	/*---------------------------------------------------------------------------------------------------------*/
	if(strstr(pstr,"ChargePointMaxProfile"))
	{
		if(ClearChargePointMaxProfile(jsonstr)) {  SendResponse(wsPack,Accepted);	}
		else {  SendResponse(wsPack,Unknown);  }
	}
	/*---------------------------------------------------------------------------------------------------------*/
	else if(strstr(pstr,"TxDefaultProfile"))
	{
		if(ClearTxDefaultProfile(jsonstr)) {  SendResponse(wsPack,Accepted);  }
		else {	SendResponse(wsPack,Unknown);  }
	}
	/*---------------------------------------------------------------------------------------------------------*/
	else if(strstr(pstr,"TxProfile"))
	{
		if(ClearTxProfile(jsonstr))	{	SendResponse(wsPack,Accepted);	}
		else {  SendResponse(wsPack,Unknown);  }
	}
	/*---------------------------------------------------------------------------------------------------------*/
	else  // Clear all profile
	{
		if(strstr(jsonstr,"chargingProfilePurpose"))
		{

		}
		else if(strstr(jsonstr,"id"))
		{

		}
		if(strstr(jsonstr,"connectorId"))
		{

		}
		else if(strstr(jsonstr,"stackLevel"))
		{

		}
		printf("<----- Clear All Profile Command From Server ----->");
		ClearFlashProfileList();
		ReadProfile();
		ClearAllProfileFlag();
		ClearBothTransactionProfile();
		SendResponse(wsPack,Accepted);
	}
}

