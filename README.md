# Project README
## Overview
This project involves the development of a metering system that utilizes SPI communication and successfully integrates various components, including the AD9153, PWM control, ADCs, TFT display handling, GFCI functionality, GPIO input/output testing, OCPP 1.6 protocol, and GSM connectivity for remote operations.

## Features
### 1. Metering System
 **[Ad9153.c](./Core/App_Shasta80/Metering&TFT_Handling/Ad9153.c)**.: Implemented a metering solution with accurate packet reading from the AD9153.
Established reliable SPI communication for data transfer.
Capable of reading accurate current and voltage values.
### 2. OCPP 1.6 Integration
Successfully connected to OCPP 1.6.
 **[OcppApi.c](./Core/App_Shasta80/Ocpp&WebSocket/OcppApi.c)**: Implemented RFID card authentication, enabling the start and stop of transitions with RFID.
Remote start and stop functionality added through the OCPP API in **[OcppApi.c](./Core/App_Shasta80/Ocpp&WebSocket/OcppApi.c)**.
### 3. PWM and ADC Integration
Developed and tested PWM control mechanisms.
Integrated and validated nine ADC channels: six ADCs are used for temperature sensing, and the remaining three are used for other purposes.
### 4. TFT Display Handling
Successfully managed the TFT display for user interface and data visualization.
**[Dwin.c](./Core/App_Shasta80/Metering&TFT_Handling/Dwin.c)**: Implemented code to display ongoing data on the TFT screen.
### 5. GFCI Functionality
Implemented Ground Fault Circuit Interrupter (GFCI) functionalities to enhance system safety.
### 6. Relay and GPIO Testing
Completed basic tests for relay operations.
Validated GPIO inputs and outputs for robust interaction with other components.
### 7. OCPP Communication Via GSM 
Gsm.c: Established SSL connection with the GSM module to connect with OCPP URL for remote communication.
**[WebSocket.c](./Core/App_Shasta80/Ocpp&WebSocket/WebSocket.c)**: Implemented WebSocket communication for handling responses from OCPP.
### 8. Pilot States and Error Codes
**[interrupt.c](./Core/App_Shasta80/Configuration&Interrupt_Handling/Interrupt.c)**: Successfully managed the pilot states and error codes to monitor system status and ensure correct operation
