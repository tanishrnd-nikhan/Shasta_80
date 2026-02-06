/*
 * Rfid&Comm.c
 *
 * Created on: Nov 27, 2024
 * Author: ANKIT
 */

#include "Variable.h"
#include "main.h"
#include "ChargerData.h"
#include "ChargState.h"
#include "usart.h"
#include "Dwin.h"


uint8_t U1Buff[U1BuffSize], U1Lrecv = 0; /* Buffer to store data of RFID TAG */
uint16_t U1ix = 0;
uint32_t RdId1Timer = 0, rfidtimer = 0;







/*---------------------------------------------------------------------------------------------*/
/*---------------------------------------------------------------------------------------------*/
/* Function to check for UART errors */
uint8_t CheckUartErrors(UART_HandleTypeDef * huart)
{
	uint32_t isrflags   = READ_REG(huart->Instance->ISR);
	uint32_t errorflags = (isrflags & (uint32_t)(USART_ISR_PE | USART_ISR_FE | USART_ISR_ORE | USART_ISR_NE | USART_ISR_RTOF));
	if (errorflags != 0U)
	{
		CLEAR_BIT(huart->Instance->CR1, (USART_CR1_RXNEIE | USART_CR1_PEIE));
		CLEAR_BIT(huart->Instance->CR3, USART_CR3_EIE);
		huart->RxState = HAL_UART_STATE_READY;    huart->RxISR = NULL;
		if (huart->ReceptionType == HAL_UART_RECEPTION_TOIDLE) { CLEAR_BIT(huart->Instance->CR1, USART_CR1_IDLEIE); }
		huart->ReceptionType = HAL_UART_RECEPTION_STANDARD;
		return 1;
	}
	return 0;
}

/*---------------------------------------------------------------------------------------------*/
/*---------------------------------------------------------------------------------------------*/
/* UART Interrupt Handler for processing received data */
static void Uart1_IRQHandler(UART_HandleTypeDef *huart)
{
	uint16_t uhMask = huart->Mask;	uint16_t  uhdata;	/* Check that a Rx process is ongoing */
	if (huart->RxState == HAL_UART_STATE_BUSY_RX)
	{
		uhdata = (uint16_t) READ_REG(huart->Instance->RDR);
		U1Buff[U1ix] = (uint8_t)(uhdata & (uint8_t)uhMask);
		if (U1Buff[U1ix] == '\r') {
		    U1Lrecv = 1;
		}
		U1ix++; if(U1ix >= U1BuffSize){ U1ix = U1BuffSize-1; } U1Buff[U1ix] = 0;
	}
	else
	{
	    __HAL_UART_SEND_REQ(huart, UART_RXDATA_FLUSH_REQUEST);/* Clear RXNE interrupt flag */
	}
}
/*---------------------------------------------------------------------------------------------------------*/
/*---------------------------------------------------------------------------------------------------------*/
/* Setup UART 1 to use interrupts */
void Uart1ISRSetup(void)
{
    if (HAL_UART_Receive_IT(&huart1, (uint8_t *)U1Buff, U1BuffSize) != HAL_OK) {
        Error_Handler();  // Handle error in UART setup
    }
    huart1.RxISR = Uart1_IRQHandler;
}

/*-----------------------------------------------------------------------------------------------------------*/
/*-----------------------------------------------------------------------------------------------------------*/
/* Initialize the NFC RFID module */
void NFC_RfidInit(void)
{
    uint8_t WakeupSeq[] = {0x55, 0x55, 0x00, 0x00, 0x00}; // Wake-up sequence for RFID module
    if ((HAL_UART_Transmit(&huart1, WakeupSeq, sizeof(WakeupSeq), 100)) != HAL_OK) {
        Error_Handler();  // Handle error if transmission fails
    }
    // Send a dummy byte to initialize the communication
    uint8_t ret;
    if ((HAL_UART_Transmit(&huart1, &ret, sizeof(ret), 100)) != HAL_OK) {
        Error_Handler();  // Handle error if transmission fails
    }
}

/*<--------------------------------------------------------------------------------------------------------->*/
void sendstruart1(char *ch)
{
	uint16_t i = 0;
	while(ch[i] > 0){ HAL_UART_Transmit(&huart1, (uint8_t *)&ch[i],1,10); i++; }
}


/*-----------------------------------------------------------------------------------------------------------*/
/*-----------------------------------------------------------------------------------------------------------*/
/* Process the RFID communication data */
void RfidCom(void)
{
	if(U1Lrecv && !authpass)
	{
		RFID1PacketCounter = 0;                 // Clear RFID_1 packet counter
		char * rfidstr = strstr((char *)U1Buff,"UID=");
		if((rfidstr)&&(!Chrg1State.RfidTag[0]))
        {

			 printf("the value of uid of tag is --------->> %s\n\r",rfidstr);
			 if(!Chrg1State.CardSensed){Chrg1State.rfiddisplayauthtime = 10;}
			 else{Chrg1State.rfiddisplayauthtime = 0;}



			if (CheckPlugStatusForIdTag(1) == 1)
			{
    			PlayBuzzer(1);
     			for(uint8_t i = 0;i<= sizeof(Chrg1State.RfidTag);i++)
    			{
    				if ((rfidstr[i+4] == 0x0D)||(rfidstr[i+4] == ';')) { break; }
    				else { Chrg1State.RfidTag[i] = rfidstr[i+4]; }
    			}
    			sendstruart1("error=001;\r\n");
    			RdId1Timer = NextRFIDReadDelay;                 // Delay in next RFID read
			}
            else
            {
            	/*PlayBuzzer(3)*/; printf("<---- TAG1 Please wait %lu Seconds or Check CH 1 Status --->\n",RdId1Timer);
            }
		}

		 if(strstr((char *)U1Buff,"enabled")){
		}
		U1Buff[0] = 0; U1ix = 0; U1Lrecv = 0;
	}



	if((HAL_GetTick() - rfidtimer) >= 3000)
	{

		if(!Chrg1State.RfidTag[0]){
			sendstruart1("error=001;\r\n");
			RFID1PacketCounter++;
		}
		if(CheckUartErrors(&huart1)){ Uart1ISRSetup(); }
		rfidtimer = HAL_GetTick();

	}
}

/*-----------------------------------------------------------------------------------------------------------*/
/*-----------------------------------------------------------------------------------------------------------*/
/* Check if there are any UART errors and handle them */
void CheckForUartErrors(void)
{
    if (CheckUartErrors(&huart1)) {
        printf("UART error detected! Resetting UART...\n");
    }
}



uint8_t CheckPlugStatusForIdTag(uint8_t conn)
{
	/*---------------------------------------------------------------------------------------------------------*/
	if (conn == 1)
	{
		if (RdId1Timer != 0)                               { return 0; }     /*Chrg1State.RfIdDataProcessFlag*/
		else if (Chrg1State.chargerstate == Available)     { return 1; }
		else if (Chrg1State.chargerstate == Preparing)     { return 1; }
		else if (Chrg1State.chargerstate == Charging)      { return 1; }
		else if (Chrg1State.chargerstate == SuspendedEVSE) { return 1; }
		else if (Chrg1State.chargerstate == SuspendedEV)   { return 1; }
	}
	return 0;
}



/*-----------------------------------------------------------------------------------------------------------------------------------*/
/*--------------------------------- To Configure Nfc532 RFID Module As HSU ----------------------------------------------------------*/
/*-----------------------------------------------------------------------------------------------------------------------------------*/






















/*-----------------------------------------------------------------------------------------------------------------------------------*/
/*-----------------------------------------------------------------------------------------------------------------------------------*/
