/*
 * ocpp2.h
 *
 *  Created on: Jul 30, 2024
 *      Author: chirag
 */

#ifndef INC_OCPP2_H_
#define INC_OCPP2_H_

#define MAX_DATE_TIME_LENGTH 30             // example - 2019-12-19T16:39:57.222+01:00 - 29 + 1 (null terminator)

#include <stdint.h>

/****************************************************************************************************************************************/
/************************************************************* Enumerations *************************************************************/
/****************************************************************************************************************************************/

typedef enum    {
    APN_CHAP, APN_NONE, APN_PAP, APN_AUTO
} APNAuthenticationEnumType;                                                        // APN

typedef enum    {
    ATTR_Actual, ATTR_Target, ATTR_MinSet, ATTR_MaxSet
} AttributeEnumType;                                                                // ATTR

typedef enum    {
    AUTH_ST_Accepted, AUTH_ST_Blocked, AUTH_ST_ConcurrentTx, AUTH_ST_Expired, AUTH_ST_Invalid, AUTH_ST_NoCredit, AUTH_ST_NotAllowedTypeEVSE,
    AUTH_ST_NotAtThisLocation, AUTH_ST_NotAtThisTime, AUTH_ST_Unknown
} AuthorizationStatusEnumType;                                                      // AUTH_ST

typedef enum    {
    AUTH_CERT_Accepted, AUTH_CERT_SignatureError, AUTH_CERT_CertificateExpired, AUTH_CERT_CertificateRevoked, AUTH_CERT_NoCertificateAvailable,
    AUTH_CERT_CertChainError, AUTH_CERT_ContractCancelled
} AuthorizeCertificateStatusEnumType;                                               // AUTH_CERT

typedef enum    {
    BOOT_RSN_ApplicationReset, BOOT_RSN_FirmwareUpdate, BOOT_RSN_LocalReset, BOOT_RSN_PowerUp, BOOT_RSN_RemoteReset, BOOT_RSN_ScheduledReset,
    BOOT_RSN_Triggered, BOOT_RSN_Unknown, BOOT_RSN_Watchdog
} BootReasonEnumType;                                                               // BOOT_RSN

typedef enum    {
    CNCL_RES_ST_Accepted, CNCL_RES_ST_Rejected
} CancelReservationStatusEnumType;                                                  // CNCL_RES_ST

typedef enum    {
    CERT_ACT_Install, CERT_ACT_Update
} CertificateActionEnumType;                                                        // CERT_ACT

typedef enum    {
    CERT_SIGN_ST_Accepted, CERT_SIGN_ST_Rejected
} CertificateSignedStatusEnumType;                                                  // CERT_SIGN_ST

typedef enum    {
    CERT_SIGN_USE_ChargingStationCertificate, CERT_SIGN_USE_V2GCertificate
} CertificateSigningUseEnumType;                                                    // CERT_SIGN_USE

typedef enum    {
    CHNG_AVLB_ST_Accepted, CHNG_AVLB_ST_Rejected, CHNG_AVLB_ST_Scheduled
} ChangeAvailabilityStatusEnumType;                                                 // CHNG_AVLB_ST

typedef enum    {
    CHRG_LIM_SRC_EMS, CHRG_LIM_SRC_Other, CHRG_LIM_SRC_SO, CHRG_LIM_SRC_CSO
} ChargingLimitSourceEnumType;                                                      // CHRG_LIM_SRC

typedef enum    {
    CHRG_PROF_KND_Absolute, CHRG_PROF_KND_Recurring, CHRG_PROF_KND_Relative
} ChargingProfileKindEnumType;                                                      // CHRG_PROF_KND

typedef enum    {
    CHRG_PROP_PRPS_ChargingStationExternalConstraints, CHRG_PROP_PRPS_ChargingStationMaxProfile, CHRG_PROP_PRPS_TxDefaultProfile,
    CHRG_PROP_PRPS_TxProfile
} ChargingProfilePurposeEnumType;                                                   // CHRG_PROP_PRPS

typedef enum    {
    CHRG_PROF_ST_Accepted, CHRG_PROF_ST_Rejected
} ChargingProfileStatusEnumType;                                                    // CHRG_PROF_ST

typedef enum    {
    CHRG_RT_UNIT_W, CHRG_RT_UNIT_A
} ChargingRateUnitEnumType;                                                         // CHRG_RT_UNIT

typedef enum    {
    CHRG_ST_Charging, CHRG_ST_EVConnected, CHRG_ST_SuspendedEV, CHRG_ST_SuspendedEVSE, CHRG_ST_Idle
} ChargingStateEnumType;                                                            // CHRG_ST

typedef enum    {
    CLR_CACH_ST_Accepted, CLR_CACH_ST_Rejected
} ClearCacheStatusEnumType;                                                         // CLR_CACH_ST

typedef enum    {
    CLR_CHRG_PROF_ST_Accepted, CLR_CHRG_PROF_ST_Unknown
} ClearChargingProfileStatusEnumType;                                               // CLR_CHRG_PROF_ST

typedef enum    {
    CLR_MSG_ST_Accepted, CLR_MSG_ST_Unknown
} ClearMessageStatusEnumType;                                                       // CLR_MSG_ST

typedef enum    {
    CLR_MON_ST_Accepted, CLR_MON_ST_Rejected, CLR_MON_ST_NotFound
} ClearMonitoringStatusEnumType;                                                    // CLR_MON_ST

typedef enum    {
    COMP_CRT_Active, COMP_CRT_Available, COMP_CRT_Enabled, COMP_CRT_Problem
} ComponentCriterionEnumType;                                                       // COMP_CRT

typedef enum    {                                                           // s309_1P_16A is actually s309-1P-16A: all have - in place of _
    CONN_cCCS1, CONN_cCCS2, CONN_cG105, CONN_cTesla, CONN_cType1, CONN_cType2, CONN_s309_1P_16A, CONN_s309_1P_32A, CONN_s309_3P_16A,
    CONN_s309_3P_32A, CONN_sBS1361, CONN_sCEE_7_7, CONN_sType2, CONN_sType3, CONN_Other1PhMax16A, CONN_Other1PhOver16A, CONN_Other3Ph,
    CONN_Pan, CONN_wInductive, CONN_wResonant, CONN_Undetermined, CONN_Unknown
} ConnectorEnumType;                                                                // CONN

typedef enum    {
    CONN_ST_Available, CONN_ST_Occupied, CONN_ST_Reserved, CONN_ST_Unavailable, CONN_ST_Faulted
} ConnectorStatusEnumType;                                                          // CONN_ST

typedef enum    {
    CST_KND_CarbonDioxideEmission, CST_KND_RelativePricePercentage, CST_KND_RenewableGenerationPercentage
} CostKindEnumType;                                                                 // CST_KND

typedef enum    {
    CUST_INFO_ST_Accepted, CUST_INFO_ST_Rejected, CUST_INFO_ST_Invalid
} CustomerInformationStatusEnumType;                                                // CUST_INFO_ST

typedef enum    {
    DATA_string, DATA_decimal, DATA_integer, DATA_dateTime, DATA_boolean, DATA_OptionList, DATA_SequenceList, DATA_MemberList
} DataEnumType;                                                                     // DATA

typedef enum    {
    DATA_TRNS_ST_Accepted, DATA_TRNS_ST_Rejected, DATA_TRNS_ST_UnknownMessageId, DATA_TRNS_ST_UnknownVendorId
} DataTransferStatusEnumType;                                                       // DATA_TRNS_ST

typedef enum    {
    DEL_CERT_ST_Accepted, DEL_CERT_ST_Failed, DEL_CERT_ST_NotFound
} DeleteCertificateStatusEnumType;                                                  // DEL_CERT_ST

typedef enum    {
    DISP_MSG_ST_Accepted, DISP_MSG_ST_NotSupportedMessageFormat, DISP_MSG_ST_Rejected, DISP_MSG_ST_NotSupportedPriority,
    DISP_MSG_ST_NotSupportedState, DISP_MSG_ST_UnknownTransaction
} DisplayMessageStatusEnumType;                                                     // DISP_MSG_ST

typedef enum    {
    ENRG_TRNS_MD_DC, ENRG_TRNS_MD_AC_single_phase, ENRG_TRNS_MD_AC_two_phase, ENRG_TRNS_MD_AC_three_phase
} EnergyTransferModeEnumType;                                                       // ENRG_TRNS_MD

typedef enum    {
    EVNT_NOTI_HardWiredNotification, EVNT_NOTI_HardWiredMonitor, EVNT_NOTI_PreconfiguredMonitor, EVNT_NOTI_CustomMonitor
} EventNotificationEnumType;                                                        // EVNT_NOTI

typedef enum    {
    EVNT_TRIG_Alerting, EVNT_TRIG_Delta, EVNT_TRIG_Periodic
} EventTriggerEnumType;                                                             // EVNT_TRIG

typedef enum    {
    FIRM_ST_Downloaded, FIRM_ST_DownloadFailed, FIRM_ST_Downloading, FIRM_ST_DownloadScheduled, FIRM_ST_DownloadPaused, FIRM_ST_Idle,
    FIRM_ST_InstallationFailed, FIRM_ST_Installing, FIRM_ST_Installed, FIRM_ST_InstallRebooting, FIRM_ST_InstallScheduled,
    FIRM_ST_InstallVerificationFailed, FIRM_ST_InvalidSignature, FIRM_ST_SignatureVerified
} FirmwareStatusEnumType;                                                           // FIRM_ST

typedef enum    {
    GEN_DEVC_MODL_ST_Accepted, GEN_DEVC_MODL_ST_Rejected, GEN_DEVC_MODL_ST_NotSupported, GEN_DEVC_MODL_ST_EmptyResultSet
} GenericDeviceModelStatusEnumType;                                                 // GEN_DEVC_MODL_ST

typedef enum    {
    GEN_ST_Accepted, GEN_ST_Rejected
} GenericStatusEnumType;                                                            // GEN_ST

typedef enum    {
    GET_CERT_ID_USE_V2GRootCertificate, GET_CERT_ID_USE_MORootCertificate, GET_CERT_ID_USE_CSMSRootCertificate,
    GET_CERT_ID_USE_V2GCertificateChain, GET_CERT_ID_USE_ManufacturerRootCertificate
} GetCertificateIdUseEnumType;                                                      // GET_CERT_ID_USE

typedef enum    {
    GET_CERT_ST_Accepted, GET_CERT_ST_Failed
} GetCertificateStatusEnumType;                                                     // GET_CERT_ST

typedef enum    {
    GET_CHRG_PROF_ST_Accepted, GET_CHRG_PROF_ST_NoProfiles
} GetChargingProfileStatusEnumType;                                                 // GET_CHRG_PROF_ST

typedef enum    {
    GET_DISP_MSG_ST_Accepted, GET_DISP_MSG_ST_Unknown
} GetDisplayMessagesStatusEnumType;                                                 // GET_DISP_MSG_ST

typedef enum    {
    GET_INST_CERT_ST_Accepted, GET_INST_CERT_ST_NotFound
} GetInstalledCertificateStatusEnumType;                                            // GET_INST_CERT_ST

typedef enum    {
    GET_VAR_ST_Accepted, GET_VAR_ST_Rejected, GET_VAR_ST_UnknownComponent, GET_VAR_ST_UnknownVariable, GET_VAR_ST_NotSupportedAttributeType
} GetVariableStatusEnumType;                                                        // GET_VAR_ST

typedef enum    {
    HASH_ALGO_SHA256, HASH_ALGO_SHA384, HASH_ALGO_SHA512
} HashAlgorithmEnumType;                                                            // HASH_ALGO

typedef enum    {
    ID_TOKN_Central, ID_TOKN_eMAID, ID_TOKN_ISO14443, ID_TOKN_ISO15693, ID_TOKN_KeyCode, ID_TOKN_Local, ID_TOKN_MacAddress,
    ID_TOKN_NoAuthorization
} IdTokenEnumType;                                                                  // ID_TOKN

typedef enum    {
    INST_CERT_ST_Accepted, INST_CERT_ST_Rejected, INST_CERT_ST_Failed
} InstallCertificateStatusEnumType;                                                 // INST_CERT_ST

typedef enum    {
    INST_CERT_USE_V2GRootCertificate, INST_CERT_USE_MORootCertificate, INST_CERT_USE_CSMSRootCertificate,
    INST_CERT_USE_ManufacturerRootCertificate
} InstallCertificateUseEnumType;                                                    // INST_CERT_USE

typedef enum    {
    ISO_EV_CERT_ST_Accepted, ISO_EV_CERT_ST_Failed
} Iso15118EVCertificateStatusEnumType;                                              // ISO_EV_CERT_ST

typedef enum    {
    LOC_Body, LOC_Cable, LOC_EV, LOC_Inlet, LOC_Outlet
} LocationEnumType;                                                                 // LOC

typedef enum    {
    LOG_DiagnosticsLog, LOG_SecurityLog
} LogEnumType;                                                                      // LOG

typedef enum    {
    LOG_ST_Accepted, LOG_ST_Rejected, LOG_ST_AcceptedCanceled
} LogStatusEnumType;                                                                // LOG_ST

typedef enum    {                                   // all values actually have . in place of _
    MEASRND_Current_Export, MEASRND_Current_Import, MEASRND_Current_Offered, MEASRND_Energy_Active_Export_Register,
    MEASRND_Energy_Active_Import_Register, MEASRND_Energy_Reactive_Export_Register, MEASRND_Energy_Reactive_Import_Register,
    MEASRND_Energy_Active_Export_Interval, MEASRND_Energy_Active_Import_Interval, MEASRND_Energy_Active_Net,
    MEASRND_Energy_Reactive_Export_Interval, MEASRND_Energy_Reactive_Import_Interval, MEASRND_Energy_Reactive_Net, MEASRND_Energy_Apparent_Net,
    MEASRND_Energy_Apparent_Import, MEASRND_Energy_Apparent_Export, MEASRND_Frequency, MEASRND_Power_Active_Export, MEASRND_Power_Active_Import,
    MEASRND_Power_Factor, MEASRND_Power_Offered, MEASRND_Power_Reactive_Export, MEASRND_Power_Reactive_Import, MEASRND_SoC, MEASRND_Voltage
} MeasurandEnumType;                                                                // MEASRND

typedef enum    {
    MSG_FRMT_ASCII, MSG_FRMT_HTML, MSG_FRMT_URI, MSG_FRMT_UTF8
} MessageFormatEnumType;                                                            // MSG_FRMT

typedef enum    {
    MSG_PR_AlwaysFront, MSG_PR_InFront, MSG_PR_NormalCycle
} MessagePriorityEnumType;                                                          // MSG_PR

typedef enum    {
    MSG_ST_Charging, MSG_ST_Faulted, MSG_ST_Idle, MSG_ST_Unavailable
} MessageStateEnumType;                                                             // MSG_ST

typedef enum    {
    MSG_TRIG_BootNotification, MSG_TRIG_LogStatusNotification, MSG_TRIG_FirmwareStatusNotification, MSG_TRIG_Heartbeat, MSG_TRIG_MeterValues,
    MSG_TRIG_SignChargingStationCertificate, MSG_TRIG_SignV2GCertificate, MSG_TRIG_StatusNotification, MSG_TRIG_TransactionEvent,
    MSG_TRIG_SignCombinedCertificate, MSG_TRIG_PublishFirmwareStatusNotification
} MessageTriggerEnumType;                                                           // MSG_TRIG

typedef enum    {
    MNTR_UpperThreshold, MNTR_LowerThreshold, MNTR_Delta, MNTR_Periodic, MNTR_PeriodicClockAligned
} MonitorEnumType;                                                                  // MNTR

typedef enum    {
    MNTR_BASE_All, MNTR_BASE_FactoryDefault, MNTR_BASE_HardWiredOnly
} MonitoringBaseEnumType;                                                           // MNTR_BASE

typedef enum    {
    MNTR_CRT_ThresholdMonitoring, MNTR_CRT_DeltaMonitoring, MNTR_CRT_PeriodicMonitoring
} MonitoringCriterionEnumType;                                                      // MNTR_CRT

typedef enum    {
    MUT_ReadOnly, MUT_WriteOnly, MUT_ReadWrite
} MutabilityEnumType;                                                               // MUT

typedef enum    {
    NOTI_EV_CHRG_NEED_ST_Accepted, NOTI_EV_CHRG_NEED_ST_Rejected, NOTI_EV_CHRG_NEED_ST_Processing
} NotifyEVChargingNeedsStatusEnumType;                                              // NOTI_EV_CHRG_NEED_ST

typedef enum    {
    OCPP_INTR_Wired0, OCPP_INTR_Wired1, OCPP_INTR_Wired2, OCPP_INTR_Wired3, OCPP_INTR_Wireless0, OCPP_INTR_Wireless1, OCPP_INTR_Wireless2,
    OCPP_INTR_Wireless3
} OCPPInterfaceEnumType;                                                            // OCPP_INTR

typedef enum    {
    OCPP_TNSP_JSON, OCPP_TNSP_SOAP
} OCPPTransportEnumType;                                                            // OCPP_TNSP

typedef enum    {
    OCPP_VER_OCPP12, OCPP_VER_OCPP15, OCPP_VER_OCPP16, OCPP_VER_OCPP20
} OCPPVersionEnumType;                                                              // OCPP_VER

typedef enum    {
    OPR_ST_Inoperative, OPR_ST_Operative
} OperationalStatusEnumType;                                                        // OPR_ST

typedef enum    {                                       // _ are actually - in documentation
    PH_L1, PH_L2, PH_L3, PH_N, PH_L1_N, PH_L2_N, PH_L3_N, PH_L1_L2, PH_L2_L3, PH_L3_L1
} PhaseEnumType;                                                                    // PH

typedef enum    {
    PUBL_FIRM_ST_Idle, PUBL_FIRM_ST_DownloadScheduled, PUBL_FIRM_ST_Downloading, PUBL_FIRM_ST_Downloaded, PUBL_FIRM_ST_Published,
    PUBL_FIRM_ST_DownloadFailed, PUBL_FIRM_ST_DownloadPaused, PUBL_FIRM_ST_InvalidChecksum, PUBL_FIRM_ST_ChecksumVerified,
    PUBL_FIRM_ST_PublishFailed
} PublishFirmwareStatusEnumType;                                                    // PUBL_FIRM_ST

typedef enum    {                                       // _ are actually . in documentation
    RD_CONT_Interruption_Begin, RD_CONT_Interruption_End, RD_CONT_Other, RD_CONT_Sample_Clock, RD_CONT_Sample_Periodic,
    RD_CONT_Transaction_Begin, RD_CONT_Transaction_End, RD_CONT_Trigger
} ReadingContextEnumType;                                                           // RD_CONT

typedef enum    {
    RSN_DeAuthorized, RSN_EmergencyStop, RSN_EnergyLimitReached, RSN_EVDisconnected, RSN_GroundFault, RSN_ImmediateReset, RSN_Local,
    RSN_LocalOutOfCredit, RSN_MasterPass, RSN_Other, RSN_OvercurrentFault, RSN_PowerLoss, RSN_PowerQuality, RSN_Reboot,  RSN_SOCLimitReached,
    RSN_StoppedByEV, RSN_TimeLimitReached, RSN_Timeout
} ReasonEnumType;                                                                   // RSN

typedef enum    {
    RECR_KND_Daily, RECR_KND_Weekly
} RecurrencyKindEnumType;                                                           // RECR_KND

typedef enum    {
    REG_ST_Accepted, REG_ST_Pending, REG_ST_Rejected
} RegistrationStatusEnumType;                                                       // REG_ST

typedef enum    {
    RPRT_BASE_ConfigurationInventory, RPRT_BASE_FullInventory, RPRT_BASE_SummaryInventory
} ReportBaseEnumType;                                                               // RPRT_BASE

typedef enum    {
    REQ_ST_Accepted, REQ_ST_Rejected
} RequestStartStopStatusEnumType;                                                   // REQ_ST

typedef enum    {
    RES_UPD_ST_Expired, RES_UPD_ST_Removed
} ReservationUpdateStatusEnumType;                                                  // RES_UPD_ST

typedef enum    {
    RES_NOW_Accepted, RES_NOW_Faulted, RES_NOW_Occupied, RES_NOW_Rejected, RES_NOW_Unavailable
} ReserveNowStatusEnumType;                                                         // RES_NOW

typedef enum    {
    RST_Immediate, RST_OnIdle
} ResetEnumType;                                                                    // RST

typedef enum    {
    RST_ST_Accepted, RST_ST_Rejected, RST_ST_Scheduled
} ResetStatusEnumType;                                                              // RST_ST

typedef enum    {
    SND_LOC_LIST_ST_Accepted, SND_LOC_LIST_ST_Failed, SND_LOC_LIST_ST_VersionMismatch
} SendLocalListStatusEnumType;                                                      // SND_LOC_LIST_ST

typedef enum    {
    SET_MNTR_ST_Accepted, SET_MNTR_ST_UnknownComponent, SET_MNTR_ST_UnknownVariable, SET_MNTR_ST_UnsupportedMonitorType, SET_MNTR_ST_Rejected,
    SET_MNTR_ST_Duplicate
} SetMonitoringStatusEnumType;                                                      // SET_MNTR_ST

typedef enum    {
    SET_NTWK_PROF_ST_Accepted, SET_NTWK_PROF_ST_Rejected, SET_NTWK_PROF_ST_Failed
} SetNetworkProfileStatusEnumType;                                                  // SET_NTWK_PROF_ST

typedef enum    {
    SET_VAR_ST_Accepted, SET_VAR_ST_Rejected, SET_VAR_ST_UnknownComponent, SET_VAR_ST_UnknownVariable, SET_VAR_ST_NotSupportedAttributeType,
    SET_VAR_ST_RebootRequired
} SetVariableStatusEnumType;                                                        // SET_VAR_ST

typedef enum    {
    TRNS_EVNT_Ended, TRNS_EVNT_Started, TRNS_EVNT_Updated
} TransactionEventEnumType;                                                         // TRNS_EVNT

typedef enum    {
    TRIG_MSG_ST_Accepted, TRIG_MSG_ST_Rejected, TRIG_MSG_ST_NotImplemented
} TriggerMessageStatusEnumType;                                                     // TRIG_MSG_ST

typedef enum    {
    TRIG_RSN_Authorized, TRIG_RSN_CablePluggedIn, TRIG_RSN_ChargingRateChanged, TRIG_RSN_ChargingStateChanged, TRIG_RSN_Deauthorized,
    TRIG_RSN_EnergyLimitReached, TRIG_RSN_EVCommunicationLost, TRIG_RSN_EVConnectTimeout, TRIG_RSN_MeterValueClock, TRIG_RSN_MeterValuePeriodic,
    TRIG_RSN_TimeLimitReached, TRIG_RSN_Trigger, TRIG_RSN_UnlockCommand, TRIG_RSN_StopAuthorized, TRIG_RSN_EVDeparted, TRIG_RSN_EVDeteted,
    TRIG_RSN_RemoteStop, TRIG_RSN_RemoteStart, TRIG_RSN_AbnormalCondition, TRIG_RSN_SignedDataReceived, TRIG_RSN_ResetCommand
} TriggerReasonEnumType;                                                            // TRIG_RSN

typedef enum    {
    UNLCK_ST_Unlocked, UNLCK_ST_UnlockFailed, UNLCK_ST_OngoingAuthorizedTransaction, UNLCK_ST_UnknownConnector
} UnlockStatusEnumType;                                                             // UNLCK_ST

typedef enum    {
    UNPUB_FIRM_ST_DownloadOngoing, UNPUB_FIRM_ST_NoFirmware, UNPUB_FIRM_ST_Unpublished
} UnpublishFirmwareStatusEnumType;                                                  // UNPUB_FIRM_ST

typedef enum    {
    UPD_Differential, UPD_Full
} UpdateEnumType;                                                                   // UPD

typedef enum    {
    UPD_FIRM_ST_Accepted, UPD_FIRM_ST_Rejected, UPD_FIRM_ST_AcceptedCanceled, UPD_FIRM_ST_InvalidCertificate, UPD_FIRM_ST_RevokedCertificate
} UpdateFirmwareStatusEnumType;                                                     // UPD_FIRM_ST

typedef enum    {
    UPL_LOG_ST_BadMessage, UPL_LOG_ST_Idle, UPL_LOG_ST_NotSupportedOperation, UPL_LOG_ST_PermissionDenied, UPL_LOG_ST_Uploaded,
    UPL_LOG_ST_UploadFailure, UPL_LOG_ST_Uploading, UPL_LOG_ST_AcceptedCanceled
} UploadLogStatusEnumType;                                                          // UPL_LOG_ST

typedef enum    {
    VPN_IKEv2, VPN_IPSec, VPN_L2TP, VPN_PPTP
} VPNEnumType;                                                                      // VPN

typedef enum    {
    APNAuthenticationEnum, AttributeEnum, AuthorizationStatusEnum, AuthorizeCertificateStatusEnum, BootReasonEnum, CancelReservationStatusEnum,
    CertificateActionEnum, CertificateSignedStatusEnum, CertificateSigningUseEnum, ChangeAvailabilityStatusEnum, ChargingLimitSourceEnum,
    ChargingProfileKindEnum, ChargingProfilePurposeEnum, ChargingProfileStatusEnum, ChargingRateUnitEnum, ChargingStateEnum, ClearCacheStatusEnum,
    ClearChargingProfileStatusEnum, ClearMessageStatusEnum, ClearMonitoringStatusEnum, ComponentCriterionEnum, ConnectorEnum, ConnectorStatusEnum,
    CostKindEnum, CustomerInformationStatusEnum, DataEnum, DataTransferStatusEnum, DeleteCertificateStatusEnum, DisplayMessageStatusEnum,
    EnergyTransferModeEnum, EventNotificationEnum, EventTriggerEnum, FirmwareStatusEnum, GenericDeviceModelStatusEnum, GenericStatusEnum,
    GetCertificateIdUseEnum, GetCertificateStatusEnum, GetChargingProfileStatusEnum, GetDisplayMessagesStatusEnum,
    GetInstalledCertificateStatusEnum, GetVariableStatusEnum, HashAlgorithmEnum, IdTokenEnum, InstallCertificateStatusEnum,
    InstallCertificateUseEnum, Iso15118EVCertificateStatusEnum, LocationEnum, LogEnum, LogStatusEnum, MeasurandEnum, MessageFormatEnum,
    MessagePriorityEnum, MessageStateEnum, MessageTriggerEnum, MonitorEnum, MonitoringBaseEnum, MonitoringCriterionEnum, MutabilityEnum,
    NotifyEVChargingNeedsStatusEnum, OCPPInterfaceEnum, OCPPTransportEnum, OCPPVersionEnum, OperationalStatusEnum, PhaseEnum,
    PublishFirmwareStatusEnum, ReadingContextEnum, ReasonEnum, RecurrencyKindEnum, RegistrationStatusEnum, ReportBaseEnum,
    RequestStartStopStatusEnum, ReservationUpdateStatusEnum, ReserveNowStatusEnum, ResetEnum, ResetStatusEnum, SendLocalListStatusEnum,
    SetMonitoringStatusEnum, SetNetworkProfileStatusEnum, SetVariableStatusEnum, TransactionEventEnum, TriggerMessageStatusEnum,
    TriggerReasonEnum, UnlockStatusEnum, UnpublishFirmwareStatusEnum, UpdateEnum, UpdateFirmwareStatusEnum, UploadLogStatusEnum, VPNEnum
} EnumType;

char* enum_to_str(EnumType type, int8_t value);

/****************************************************************************************************************************************/
/************************************************************** Datatypes ***************************************************************/
/****************************************************************************************************************************************/

typedef struct  {
    int32_t energyAmount;
    int32_t evMinCurrent;
    int32_t evMaxCurrent;
    int32_t evMaxVoltage;
} ACChargingParametersType;

typedef struct  {
    char additionalIdToken[36];                 // identifierString
    char type[50];
} AdditionalInfoType;

typedef struct  {
    char apn[512];
    char apnUserName[20];
    char apnPassword[20];
    int32_t simPin;
    char preferredNetwork[6];                   // identifierString
    int8_t useOnlyPreferredNetwork;             // boolean
    APNAuthenticationEnumType apnAuthentication;
} APNType;

typedef struct  {
    char idToken[36];                           // identifierString
    IdTokenEnumType type;
    AdditionalInfoType additionalInfo;
} IdTokenType;

typedef struct  {
    MessageFormatEnumType format;
    char language[8];
    char content[512];
} MessageContentType;

typedef struct  {
    int32_t id;
    int32_t connectorId;
} EVSEType;

typedef struct  {
    char location[512];
    char retrieveDateTime[MAX_DATE_TIME_LENGTH];
    char installDateTime[MAX_DATE_TIME_LENGTH];
    char signingCertificate[5500];
    char signature[800];
} FirmwareType;

typedef struct  {
    char name[50];                              // identifierString
    char instance[50];                          // identifierString
} VariableType;

typedef struct  {
    char server[512];
    char user[20];
    char group[20];
    char password[20];
    char key[255];
    VPNEnumType type;
} VPNType;

typedef struct  {
    int32_t id;
    int8_t transaction;                         // boolean
    float value;
    MonitorEnumType type;
    int32_t severity;
} VariableMonitoringType;

typedef struct  {
    char unit[16];
    DataEnumType dataType;
    float minLimit;
    float maxLimit;
    char valuesList[1000];
    int8_t supportsMonitoring;                  // boolean
} VariableCharacteristicsType;

typedef struct  {
    AttributeEnumType type;
    char value[2500];
    MutabilityEnumType mutability;
    int8_t persistent;                          // boolean
    int8_t constant;                            // boolean
} VariableAttributeType;

typedef struct  {
    char unit[20];
    int32_t multiplier;
} UnitOfMeasureType;

typedef struct  {
    char transactionId[36] ;                    // identifierString
    ChargingStateEnumType chargingState;
    int32_t timeSpentCharging;
    ReasonEnumType stoppedReason;
    int32_t remoteStartId;
} TransactionType;

typedef struct  {
    char reasonCode[20];
    char additionalInfo[512];
} StatusInfoType;

typedef struct  {
    char signedMeterData[2500];
    char signingMethod[50];
    char encodingMethod[50];
    char publicKey[2500];
} SignedMeterValueType;

typedef struct  {
    char name[50];                              // identifierString
    char instance[50];                          // identifierString
    EVSEType evse;
} ComponentType;

typedef struct  {
    ComponentType component;
    VariableType variable;
} ComponentVariableType;

typedef struct  {
    int32_t startPeriod;
    float limit;
    int32_t numberPhases;
    int32_t phaseToUse;
} ChargingSchedulePeriodType;

typedef struct  {
    int32_t evseId;
    int32_t duration;
    char scheduleStart[MAX_DATE_TIME_LENGTH];
    ChargingRateUnitEnumType chargingRateUnit;
    ChargingSchedulePeriodType chargingSchedulePeriod;
} CompositeScheduleType;

typedef struct  {
    CostKindEnumType costKind;
    int32_t amount;
    int32_t amountMultiplier;
} CostType;

typedef struct  {
    float startValue;
    CostType cost;
} ConsumptionCostType;

typedef struct  {
    int32_t evMaxCurrent;
    int32_t evMaxVoltage;
    int32_t energyAmount;
    int32_t evMaxPower;
    int32_t stateOfCharge;                      // 0 <= val <= 100
    int32_t evEnergyCapacity;
    int32_t fullSoC;                            // 0 <= val <= 100
    int32_t bulkSoC;                            // 0 <= val <= 100
} DCChargingParametersType;

typedef struct  {
    int32_t eventId;
    char timestamp [MAX_DATE_TIME_LENGTH];
    EventTriggerEnumType trigger;
    int32_t cause;
    char actualValue[2500];
    char techCode[50];
    char techInfo[500];
    int8_t cleared;                             // boolean
    char transactionId[36];                     // identifierString
    int32_t variableMonitoringId;
    EventNotificationEnumType eventNotificationType;
    ComponentType component;
    VariableType variable;
} EventDataType;

typedef struct  {
    AttributeEnumType attributeType;
    ComponentType component;
    VariableType variable;
} GetVariableDataType;

typedef struct  {
    AttributeEnumType attributeType;
    SetVariableStatusEnumType attributeStatus;
    ComponentType component;
    VariableType variable;
    StatusInfoType attributeStatusInfo;
} SetVariableResultType;

typedef struct  {
    AttributeEnumType attributeType;
    char attributeValue[1000];
    ComponentType component;
    VariableType variable;
} SetVariableDataType;

typedef struct  {
    int32_t id;
    SetMonitoringStatusEnumType status;
    MonitorEnumType type;
    int32_t severity;
    ComponentType component;
    VariableType variable;
    StatusInfoType statusInfo;
} SetMonitoringResultType;

typedef struct  {
    int32_t id;
    int8_t transaction;                         // boolean
    float value;
    MonitorEnumType type;
    int32_t severity;
    ComponentType component;
    VariableType variable;
} SetMonitoringDataType;

typedef struct  {
    float value;
    ReadingContextEnumType context;
    MeasurandEnumType measurand;
    PhaseEnumType phase;
    LocationEnumType location;
    SignedMeterValueType signedMeterValue;
    UnitOfMeasureType unitOfMeasure;
} SampledValueType;

typedef struct  {
    int32_t start;
    int32_t duration;
} RelativeTimeIntervalType;

typedef struct  {
    HashAlgorithmEnumType hashAlgorithm;
    char issuerNameHash[128];                   // identifierString
    char issuerKeyHash[128];
    char serialNumber[40];                      // identifierString
    char responderURL[512];
} OCSPRequestDataType;

typedef struct  {
    OCPPVersionEnumType ocppVersion;
    OCPPTransportEnumType ocppTransport;
    char ocppCsmsUrl[512];
    int32_t messageTimeout;
    int32_t securityProfile;
    OCPPInterfaceEnumType ocppInterface;
    VPNType vpn;
    APNType apn;
} NetworkConnectionProfileType;

typedef struct  {
    ComponentType component;
    VariableType variable;
    VariableMonitoringType variableMonitoring;
} MonitoringDataType;

typedef struct  {
    char iccid[20];                             // identifierString
    char imsi[20];                              // identifierString
} ModemType;

typedef struct  {
    char timestamp[MAX_DATE_TIME_LENGTH];
    SampledValueType sampledValue;
} MeterValueType;

typedef struct  {
    int32_t id;
    MessagePriorityEnumType priority;
    MessageStateEnumType state;
    char startDateTime[MAX_DATE_TIME_LENGTH];
    char endDateTime[MAX_DATE_TIME_LENGTH];
    char transactionId[36];                     // identifierString
    MessageContentType message;
    ComponentType display;
} MessageInfoType;

typedef struct  {
    char remoteLocation[512];
    char oldestTimestamp[MAX_DATE_TIME_LENGTH];
    char latestTimestamp[MAX_DATE_TIME_LENGTH];
} LogParametersType;

typedef struct  {
    AuthorizationStatusEnumType status;
    char cacheExpiryDateTime[MAX_DATE_TIME_LENGTH];
    int32_t chargingPriority;
    char language1[8];
    int32_t evseId;
    char language2[8];
    IdTokenType groupIdToken;
    MessageContentType personalMessage;
} IdTokenInfoType;

typedef struct  {
    GetVariableStatusEnumType attributeStatus;
    AttributeEnumType attributeType;
    char attributeValue[2500];
    ComponentType component;
    VariableType variable;
    StatusInfoType attributeStatusInfo;
} GetVariableResultType;

typedef struct  {
    ClearMonitoringStatusEnumType status;
    int32_t id;
    StatusInfoType statusInfo;
} ClearMonitoringResultType;

typedef struct  {
    int32_t evseId;
    ChargingProfilePurposeEnumType chargingProfilePurpose;
    int32_t stackLevel;
} ClearChargingProfileType;

typedef struct  {
    char serialNumber[25];
    char model[20];
    char vendorName[50];
    char firmwareVersion[50];
    ModemType modem;
} ChargingStationType;

typedef struct  {
    int32_t ePriceLevel;                        // 0 <= val
    RelativeTimeIntervalType relativeTimeInterval;
    ConsumptionCostType consumptionCost;
} SalesTariffEntryType;

typedef struct  {
    int32_t id;
    char salesTariffDescription[32];
    int32_t numEPriceLevels;
    SalesTariffEntryType salesTariffEntry;
} SalesTariffType;

typedef struct  {
    int32_t id;
    char startSchedule[MAX_DATE_TIME_LENGTH];
    int32_t duration;
    ChargingRateUnitEnumType chargingRateUnit;
    float minChargingRate;
    ChargingSchedulePeriodType chargingSchedulePeriod;
    SalesTariffType salesTariff;
} ChargingScheduleType;

typedef struct  {
    int32_t id;
    int32_t stackLevel;
    ChargingProfilePurposeEnumType chargingProfilePurpose;
    ChargingProfileKindEnumType chargingProfileKind;
    RecurrencyKindEnumType recurrencyKind;
    char validFrom[MAX_DATE_TIME_LENGTH];
    char validTo[MAX_DATE_TIME_LENGTH];
    char transactionId;                         // identifierString
    ChargingScheduleType chargingSchedule;
} ChargingProfileType;

typedef struct  {
    ChargingProfilePurposeEnumType chargingProfilePurpose;
    int32_t stackLevel;
    int32_t chargingProfileId;
    ChargingLimitSourceEnumType chargingLimitSource;
} ChargingProfileCriterionType;

typedef struct  {
    EnergyTransferModeEnumType requestedEnergyTransfer;
    char departureTime[MAX_DATE_TIME_LENGTH];
    ACChargingParametersType acChargingParameters;
    DCChargingParametersType dcChargingParameters;
} ChargingNeedsType;

typedef struct  {
    ChargingLimitSourceEnumType chargingLimitSource;
    int8_t isGridCritical;                      // boolean
} ChargingLimitType;

typedef struct  {
    HashAlgorithmEnumType hashAlgorithm;
    char issuerNameHash[128];                   // identifierString
    char issuerKeyHash[128];
    char serialNumber[40];                      // identifierString
} CertificateHashDataType;

typedef struct  {
    GetCertificateIdUseEnumType certificateType;
    CertificateHashDataType certificateHashData;
    CertificateHashDataType childCertificateHashData;
} CertificateHashDataChainType;

typedef struct  {
    IdTokenInfoType idTokenInfo;
    IdTokenType idToken;
} AuthorizationData;

typedef struct  {
    ComponentType component;
    VariableType variable;
    VariableAttributeType variableAttribute;
    VariableCharacteristicsType variableCharacteristics;
} ReportDataType;

/****************************************************************************************************************************************/
/********************************************************** Request Functions ***********************************************************/
/****************************************************************************************************************************************/

/* ########## 1.1.1 AUTHORIZE REQUEST ########## */
void AuthorizeRequest2(char* reqJsonStr, char* certificate, IdTokenType idToken, OCSPRequestDataType iso15118CertificateHashData);

/* ########## 1.2.1 BOOT NOTIFICATION REQUEST ########## */
void BootNotificationRequest(char* reqJsonStr, char* reason, ChargingStationType chargingStation);

/* ########## 1.9.1 CLEARED CHARGING LIMIT REQUEST ########## */
void ClearedChargingLimitRequest(char* reqJsonStr, ChargingLimitSourceEnumType chargingLimitSource, int32_t evseId);

/* ########## 1.13.1 DATA TRANSFER REQUEST ########## */
/* ########## Goes Both Ways ########## */
void DataTransferRequest(char* reqJsonStr, char* messageId, char* data, char* vendorId);

/* ########## 1.15.1 FIRMWARE STATUS NOTIFICATION REQUEST ########## */
void FirmwareStatusNotificationRequest(char* reqJsonStr, FirmwareStatusEnumType status, int32_t requestId);

/* ########## 1.16.1 GET 15118 EV CERTIFICATE REQUEST ########## */
void Get15118EVCertificateRequest(char* reqJsonStr, char* iso15118SchemaVersion, CertificateActionEnumType action, char* exiRequest);

/* ########## 1.18.1 GET CERTIFICATE STATUS REQUEST ########## */
void GetCertificateStatusRequest(char* reqJsonStr, OCSPRequestDataType ocspRequestData);

/* ########## 1.21.1 GET DISPLAY MESSAGES REQUEST ########## */
void GetDisplayMessagesRequest(char* reqJsonStr, int32_t id, int32_t requestId, MessagePriorityEnumType priority, MessageStateEnumType state);

/* ########## HEARTBEAT ########## */
// Request has no fields defined

/* ########## 1.31.1 LOG STATUS NOTIFICATION REQUEST ########## */
void LogStatusNotificationRequest(char* reqJsonStr, UploadLogStatusEnumType status, int32_t requestId);

/* ########## 1.32.1 METER VALUES REQUEST ########## */
void MeterValuesRequest(char* reqJsonStr, int32_t evseId, MeterValueType meterValue);

/* ########## 1.33.1 NOTIFY CHARGING LIMIT REQUEST ########## */
void NotifyChargingLimitRequest(char* reqJsonStr, int32_t evseId, ChargingLimitType chargingLimit, ChargingScheduleType chargingSchedule);

/* ########## 1.34.1 NOTIFY CUSTOMER INFORMATION ########## */
void NotifyCustomerInformationRequest(char* reqJsonStr, char* data, int8_t tbc, int32_t seqNo, char* generatedAt, int32_t requestId);

/* ########## 1.35.1 NOTIFY DISPLAY MESSAGES REQUEST ########## */
void NotifyDisplayMessagesRequest(char* reqJsonStr, int32_t requestId, int8_t tbc, MessageInfoType messageInfo);

/* ########## 1.36.1 NOTIFY EV CHARGING NEEDS REQUEST ########## */
void NotifyEVChargingNeedsRequest(char* reqJsonStr, int32_t maxSchedulerTuples, int32_t evseId, ChargingNeedsType chargingNeeds);

/* ########## 1.37.1 NOTIFY EV CHARGING SCHEDULE REQUEST ########## */
void NotifyEVChargingScheduleRequest(char* reqJsonStr, char* timeBase, int32_t evseId, ChargingScheduleType chargingSchedule);

/* ########## 1.38.1 NOTIFY EVENT REQUEST ########## */
//void NotifyEventRequest(char* reqJsonStr, char* generatedAt, int8_t tbc, int32_t seqNo, EventDataType eventData);

/* ########## 1.39.1 NOTIFY MONITORING REPORT REQUEST ########## */
void NotifyMonitoringReportRequest(char* reqJsonStr, int32_t requestId, int8_t tbc, int32_t seqNo, char* generatedAt, MonitoringDataType monitor);

/* ########## 1.40.1 NOTIFY REPORT REQUEST ########## */
void NotifyReportRequest(char* reqJsonStr, int32_t requestId, char* generatedAt, int8_t tbc, int32_t seqNo, ReportDataType reportData);

/* ########## 1.42.1 PUBLISH FIRMWARE STATUS NOTIFICATION REQUEST ########## */
void PublishFirmwareStatusNotificationRequest(char* reqJsonStr, PublishFirmwareStatusEnumType status, char* location, int32_t requestId);

/* ########## 1.43.1 REPORT CHARGING PROFILES REQUEST ########## */
void ReportChargingProfilesRequest(char* reqJsonStr, int32_t requestId, ChargingLimitSourceEnumType chargingLimitSource, int8_t tbc, int32_t evseId,
                                    ChargingProfileType chargingProfile);

/* ########## 1.49.1 SECURITY EVENT NOTIFICATION REQUEST ########## */
void SecurityEventNotificationRequest(char* reqJsonStr, char* type, char* timestamp, char* techInfo);

/* ########## 1.58.1 SIGN CERTIFICATE REQUEST ########## */
void SignCertificateRequest(char* reqJsonStr, char* csr, CertificateSigningUseEnumType certificateType);

/* ########## 1.59.1 STATUS NOTIFICATION REQUEST ########## */
void StatusNotificationRequest(char* reqJsonStr, char* timestamp, ConnectorStatusEnumType connectorStatus, int32_t evseId, int32_t connectorId);

/* ########## 1.60.1 TRANSACTION EVENT REQUEST ########## */
void TransactionEventRequest(char* reqJsonStr, TransactionEventEnumType eventType, char* timestamp, TriggerReasonEnumType triggerReason, int32_t seqNo, int8_t offline,
                            int32_t numberOfPhasesUsed, int32_t cableMaxCurrent, int32_t reservationId, TransactionType transactionInfo, IdTokenType idToken,
                            EVSEType evse, MeterValueType meterValue);

#endif /* INC_OCPP2_H_ */
