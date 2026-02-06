/*
 * Ocpp2.c
 *
 *  Created on: Dec 9, 2024
 *      Author: Ankit
 */



#include "main.h"
#include "ocpp2.h"
#include <stdio.h>
#include <string.h>

/****************************************************************************************************************************************/
/************************************************************* Enumerations *************************************************************/
/****************************************************************************************************************************************/

char* enum_to_str(EnumType type, int8_t value)	{
    switch (type) {
        case APNAuthenticationEnum:
            switch (value) {
                case APN_CHAP: return "CHAP";
                case APN_NONE: return "NONE";
                case APN_PAP:  return "PAP";
                case APN_AUTO: return "AUTO";
                default:       return "UNKNOWN-APNAuthenticationEnum";
            }
        case AttributeEnum:
            switch (value) {
                case ATTR_Actual: return "Actual";
                case ATTR_Target: return "Target";
                case ATTR_MinSet: return "MinSet";
                case ATTR_MaxSet: return "MaxSet";
                default:          return "UNKNOWN-AttributeEnum";
            }
        case AuthorizationStatusEnum:
            switch (value) {
                case AUTH_CERT_Accepted:               return "Accepted";
                case AUTH_CERT_SignatureError:         return "SignatureError";
				case AUTH_CERT_CertificateExpired:     return "CertificateExpired";
				case AUTH_CERT_CertificateRevoked:     return "CertificateRevoked";
				case AUTH_CERT_NoCertificateAvailable: return "NoCertificateAvailable";
				case AUTH_CERT_CertChainError:         return "CertChainError";
				case AUTH_CERT_ContractCancelled:      return "ContractCancelled";
                default:                               return "UNKNOWN-AuthorizationStatusEnum";
            }
        case AuthorizeCertificateStatusEnum:
            switch (value) {
                case AUTH_CERT_Accepted:               return "SAMPLE";
                case AUTH_CERT_SignatureError:         return "SAMPLE";
                case AUTH_CERT_CertificateExpired:     return "SAMPLE";
                case AUTH_CERT_CertificateRevoked:     return "SAMPLE";
				case AUTH_CERT_NoCertificateAvailable: return "SAMPLE";
				case AUTH_CERT_CertChainError:         return "SAMPLE";
				case AUTH_CERT_ContractCancelled:      return "SAMPLE";
                default:                               return "UNKNOWN-AuthorizeCertificateStatusEnum";
            }
		case BootReasonEnum:
            switch (value) {
                case BOOT_RSN_ApplicationReset: return "ApplicationReset";
                case BOOT_RSN_FirmwareUpdate:   return "FirmwareUpdate";
                case BOOT_RSN_LocalReset:       return "LocalReset";
                case BOOT_RSN_PowerUp:          return "PowerUp";
				case BOOT_RSN_RemoteReset:      return "RemoteReset";
				case BOOT_RSN_ScheduledReset:   return "ScheduledReset";
				case BOOT_RSN_Triggered:        return "Triggered";
				case BOOT_RSN_Unknown:          return "Unknown";
				case BOOT_RSN_Watchdog:         return "Watchdog";
                default:                        return "UNKNOWN-BootReasonEnum";
            }
		case CancelReservationStatusEnum:
            switch (value) {
                case CNCL_RES_ST_Accepted: return "Accepted";
                case CNCL_RES_ST_Rejected: return "Rejected";
                default:                   return "UNKNOWN-CancelReservationStatusEnum";
            }
		case CertificateActionEnum:
            switch (value) {
                case CERT_ACT_Install: return "Install";
                case CERT_ACT_Update:  return "Update";
                default:               return "UNKNOWN-CertificateActionEnum";
            }
		case CertificateSignedStatusEnum:
            switch (value) {
                case CERT_SIGN_ST_Accepted: return "Accepted";
                case CERT_SIGN_ST_Rejected: return "Rejected";
                default:                    return "UNKNOWN-CertificateSignedStatusEnum";
            }
		case CertificateSigningUseEnum:
            switch (value) {
                case CERT_SIGN_USE_ChargingStationCertificate: return "ChargingStationCertificate";
                case CERT_SIGN_USE_V2GCertificate:             return "V2GCertificate";
                default:                                       return "UNKNOWN-CertificateSigningUseEnum";
            }
		case ChangeAvailabilityStatusEnum:
            switch (value) {
                case CHNG_AVLB_ST_Accepted:  return "Accepted";
                case CHNG_AVLB_ST_Rejected:  return "Rejected";
                case CHNG_AVLB_ST_Scheduled: return "Scheduled";
                default:                     return "UNKNOWN-ChangeAvailabilityStatusEnum";
            }
		case ChargingLimitSourceEnum:
            switch (value) {
                case CHRG_LIM_SRC_EMS:   return "EMS";
                case CHRG_LIM_SRC_Other: return "Other";
                case CHRG_LIM_SRC_SO:    return "SO";
                case CHRG_LIM_SRC_CSO:   return "CSO";
                default:                 return "UNKNOWN-ChargingLimitSourceEnum";
            }
		case ChargingProfileKindEnum:
            switch (value) {
                case CHRG_PROF_KND_Absolute:  return "Absolute";
                case CHRG_PROF_KND_Recurring: return "Recurring";
                case CHRG_PROF_KND_Relative:  return "Relative";
                default:                      return "UNKNOWN-ChargingProfileKindEnum";
            }
		case ChargingProfilePurposeEnum:
            switch (value) {
                case CHRG_PROP_PRPS_ChargingStationExternalConstraints: return "ChargingStationExternalConstraints";
                case CHRG_PROP_PRPS_ChargingStationMaxProfile:          return "ChargingStationMaxProfile";
                case CHRG_PROP_PRPS_TxDefaultProfile:                   return "TxDefaultProfile";
                case CHRG_PROP_PRPS_TxProfile:                          return "TxProfile";
                default:                                                return "UNKNOWN-ChargingProfilePurposeEnum";
            }
		case ChargingProfileStatusEnum:
            switch (value) {
                case CHRG_PROF_ST_Accepted: return "Accepted";
                case CHRG_PROF_ST_Rejected: return "Rejected";
                default: return "UNKNOWN-ChargingProfileStatusEnum";
            }
		case ChargingRateUnitEnum:
            switch (value) {
                case CHRG_RT_UNIT_W: return "W";
                case CHRG_RT_UNIT_A: return "A";
                default: return "UNKNOWN-ChargingRateUnitEnum";
            }
		case ChargingStateEnum:
            switch (value) {
                case CHRG_ST_Charging:      return "Charging";
                case CHRG_ST_EVConnected:   return "EVConnected";
                case CHRG_ST_SuspendedEV:   return "SuspendedEV";
                case CHRG_ST_SuspendedEVSE: return "SuspendedEVSE";
				case CHRG_ST_Idle:          return "Idle";
                default: return "UNKNOWN-ChargingStateEnum";
            }
		case ClearCacheStatusEnum:
            switch (value) {
                case CLR_CACH_ST_Accepted: return "Accepted";
                case CLR_CACH_ST_Rejected: return "Rejected";
                default: return "UNKNOWN-ClearCacheStatusEnum";
            }
		case ClearChargingProfileStatusEnum:
            switch (value) {
                case CLR_CHRG_PROF_ST_Accepted: return "Accepted";
                case CLR_CHRG_PROF_ST_Unknown:  return "Unknown";
                default: return "UNKNOWN-ClearChargingProfileStatusEnum";
            }
		case ClearMessageStatusEnum:
            switch (value) {
                case CLR_MSG_ST_Accepted: return "Accepted";
                case CLR_MSG_ST_Unknown:  return "Unknown";
                default: return "UNKNOWN-ClearMessageStatusEnum";
            }
		case ClearMonitoringStatusEnum:
            switch (value) {
                case CLR_MON_ST_Accepted: return "Accepted";
                case CLR_MON_ST_Rejected: return "Rejected";
                case CLR_MON_ST_NotFound: return "NotFound";
                default: return "UNKNOWN-ClearMonitoringStatusEnum";
            }
		case ComponentCriterionEnum:
            switch (value) {
                case COMP_CRT_Active:    return "Active";
                case COMP_CRT_Available: return "Available";
                case COMP_CRT_Enabled:   return "Enabled";
                case COMP_CRT_Problem:   return "Problem";
                default: return "UNKNOWN-ComponentCriterionEnum";
            }
		case ConnectorEnum:
            switch (value) {
                case CONN_cCCS1:           return "cCCS1";
                case CONN_cCCS2:           return "cCCS2";
                case CONN_cG105:           return "cG105";
                case CONN_cTesla:          return "cTesla";
				case CONN_cType1:          return "cType1";
				case CONN_cType2:          return "cType2";
				case CONN_s309_1P_16A:     return "s309-1P-16A";
				case CONN_s309_1P_32A:     return "s309-1P-32A";
				case CONN_s309_3P_16A:     return "s309-3P-16A";
				case CONN_s309_3P_32A:     return "s309-3P-32A";
				case CONN_sBS1361:         return "sBS1361";
				case CONN_sCEE_7_7:        return "sCEE_7_7";
				case CONN_sType2:          return "sType2";
				case CONN_sType3:          return "sType3";
				case CONN_Other1PhMax16A:  return "Other1PhMax16A";
				case CONN_Other1PhOver16A: return "Other1PhOver16A";
				case CONN_Other3Ph:        return "Other3Ph";
				case CONN_Pan:             return "Pan";
				case CONN_wInductive:      return "wInductive";
				case CONN_wResonant:       return "wResonant";
				case CONN_Undetermined:    return "Undetermined";
				case CONN_Unknown:         return "Unknown";
                default: return "UNKNOWN-ConnectorEnum";
            }
		case ConnectorStatusEnum:
            switch (value) {
                case CONN_ST_Available:   return "Available";
                case CONN_ST_Occupied:    return "Occupied";
                case CONN_ST_Reserved:    return "Reserved";
                case CONN_ST_Unavailable: return "Unavailable";
				case CONN_ST_Faulted:     return "Faulted";
                default: return "UNKNOWN-ConnectorStatusEnum";
            }
		case CostKindEnum:
            switch (value) {
                case CST_KND_CarbonDioxideEmission:         return "CarbonDioxideEmission";
                case CST_KND_RelativePricePercentage:       return "SAMRelativePricePercentagePLE";
                case CST_KND_RenewableGenerationPercentage: return "RenewableGenerationPercentage";
                default: return "UNKNOWN-CostKindEnum";
            }
		case CustomerInformationStatusEnum:
            switch (value) {
                case CUST_INFO_ST_Accepted: return "Accepted";
                case CUST_INFO_ST_Rejected: return "Rejected";
                case CUST_INFO_ST_Invalid:  return "Invalid";
                default: return "UNKNOWN-CustomerInformationStatusEnum";
            }
		case DataEnum:
            switch (value) {
                case DATA_string:       return "string";
                case DATA_decimal:      return "decimal";
                case DATA_integer:      return "integer";
                case DATA_dateTime:     return "dateTime";
				case DATA_boolean:      return "boolean";
				case DATA_OptionList:   return "OptionList";
				case DATA_SequenceList: return "SequenceList";
				case DATA_MemberList:   return "MemberList";
                default: return "UNKNOWN-DataEnum";
            }
		case DataTransferStatusEnum:
            switch (value) {
                case DATA_TRNS_ST_Accepted: return "Accepted";
                case DATA_TRNS_ST_Rejected: return "Rejected";
                case DATA_TRNS_ST_UnknownMessageId: return "UnknownMessageId";
                case DATA_TRNS_ST_UnknownVendorId:  return "UnknownVendorId";
                default: return "UNKNOWN-DataTransferStatusEnum";
            }
		case DeleteCertificateStatusEnum:
            switch (value) {
                case DEL_CERT_ST_Accepted: return "Accepted";
                case DEL_CERT_ST_Failed:   return "Failed";
                case DEL_CERT_ST_NotFound: return "NotFound";
                default: return "UNKNOWN-DeleteCertificateStatusEnum";
            }
		case DisplayMessageStatusEnum:
            switch (value) {
                case DISP_MSG_ST_Accepted:                  return "Accepted";
                case DISP_MSG_ST_NotSupportedMessageFormat: return "NotSupportedMessageFormat";
                case DISP_MSG_ST_Rejected:                  return "Rejected";
                case DISP_MSG_ST_NotSupportedPriority:      return "NotSupportedPriority";
				case DISP_MSG_ST_NotSupportedState:         return "NotSupportedState";
				case DISP_MSG_ST_UnknownTransaction:        return "UnknownTransaction";
                default: return "UNKNOWN-DisplayMessageStatusEnum";
            }
		case EnergyTransferModeEnum:
            switch (value) {
                case ENRG_TRNS_MD_DC:              return "DC";
                case ENRG_TRNS_MD_AC_single_phase: return "AC_single_phase";
                case ENRG_TRNS_MD_AC_two_phase:    return "AC_two_phase";
                case ENRG_TRNS_MD_AC_three_phase:  return "AC_three_phase";
				default: return "UNKNOWN-EnergyTransferModeEnum";
            }
		case EventNotificationEnum:
            switch (value) {
                case EVNT_NOTI_HardWiredNotification: return "HardWiredNotification";
                case EVNT_NOTI_HardWiredMonitor:      return "HardWiredMonitor";
                case EVNT_NOTI_PreconfiguredMonitor:  return "PreconfiguredMonitor";
                case EVNT_NOTI_CustomMonitor:         return "CustomMonitor";
				default: return "UNKNOWN-EventNotificationEnum";
            }
		case EventTriggerEnum:
            switch (value) {
                case EVNT_TRIG_Alerting: return "Alerting";
                case EVNT_TRIG_Delta:    return "Delta";
                case EVNT_TRIG_Periodic: return "Periodic";
                default: return "UNKNOWN-EventTriggerEnum";
            }
		case FirmwareStatusEnum:
            switch (value) {
                case FIRM_ST_Downloaded:         return "Downloaded";
                case FIRM_ST_DownloadFailed:     return "DownloadFailed";
                case FIRM_ST_Downloading:        return "Downloading";
                case FIRM_ST_DownloadScheduled:  return "DownloadScheduled";
				case FIRM_ST_DownloadPaused:     return "DownloadPaused";
				case FIRM_ST_Idle:               return "Idle";
				case FIRM_ST_InstallationFailed: return "InstallationFailed";
				case FIRM_ST_Installing:         return "Installing";
				case FIRM_ST_Installed:          return "Installed";
				case FIRM_ST_InstallRebooting:   return "InstallRebooting";
				case FIRM_ST_InstallScheduled:   return "InstallScheduled";
				case FIRM_ST_InstallVerificationFailed: return "InstallVerificationFailed";
				case FIRM_ST_InvalidSignature:          return "InvalidSignature";
				case FIRM_ST_SignatureVerified:         return "SignatureVerified";
                default: return "UNKNOWN-FirmwareStatusEnum";
            }
		case GenericDeviceModelStatusEnum:
            switch (value) {
                case GEN_DEVC_MODL_ST_Accepted:       return "Accepted";
                case GEN_DEVC_MODL_ST_Rejected:       return "Rejected";
                case GEN_DEVC_MODL_ST_NotSupported:   return "NotSupported";
                case GEN_DEVC_MODL_ST_EmptyResultSet: return "EmptyResultSet";
				default: return "UNKNOWN-GenericDeviceModelStatusEnum";
            }
		case GenericStatusEnum:
            switch (value) {
                case GEN_ST_Accepted: return "Accepted";
                case GEN_ST_Rejected: return "Rejected";
                default: return "UNKNOWN-GenericStatusEnum";
            }
		case GetCertificateIdUseEnum:
            switch (value) {
                case GET_CERT_ID_USE_V2GRootCertificate:          return "V2GRootCertificate";
                case GET_CERT_ID_USE_MORootCertificate:           return "MORootCertificate";
                case GET_CERT_ID_USE_CSMSRootCertificate:         return "CSMSRootCertificate";
                case GET_CERT_ID_USE_V2GCertificateChain:         return "V2GCertificateChain";
				case GET_CERT_ID_USE_ManufacturerRootCertificate: return "ManufacturerRootCertificate";
				default: return "UNKNOWN-GetCertificateIdUseEnum";
            }
		case GetCertificateStatusEnum:
            switch (value) {
                case GET_CERT_ST_Accepted: return "Accepted";
                case GET_CERT_ST_Failed:   return "Failed";
                default: return "UNKNOWN-GetCertificateStatusEnum";
            }
		case GetChargingProfileStatusEnum:
            switch (value) {
                case GET_CHRG_PROF_ST_Accepted:   return "Accepted";
                case GET_CHRG_PROF_ST_NoProfiles: return "NoProfiles";
                default: return "UNKNOWN-GetChargingProfileStatusEnum";
            }
		case GetDisplayMessagesStatusEnum:
            switch (value) {
                case GET_DISP_MSG_ST_Accepted: return "Accepted";
                case GET_DISP_MSG_ST_Unknown:  return "Unknown";
                default: return "UNKNOWN-GetDisplayMessagesStatusEnum";
            }
		case GetInstalledCertificateStatusEnum:
            switch (value) {
                case GET_INST_CERT_ST_Accepted: return "Accepted";
                case GET_INST_CERT_ST_NotFound: return "NotFound";
                default: return "UNKNOWN-GetInstalledCertificateStatusEnum";
            }
		case GetVariableStatusEnum:
            switch (value) {
                case GET_VAR_ST_Accepted:                  return "Accepted";
                case GET_VAR_ST_Rejected:                  return "Rejected";
                case GET_VAR_ST_UnknownComponent:          return "UnknownComponent";
                case GET_VAR_ST_UnknownVariable:           return "UnknownVariable";
				case GET_VAR_ST_NotSupportedAttributeType: return "NotSupportedAttributeType";
				default: return "UNKNOWN-GetVariableStatusEnum";
            }
		case HashAlgorithmEnum:
            switch (value) {
                case HASH_ALGO_SHA256: return "SHA256";
                case HASH_ALGO_SHA384: return "SHA384";
                case HASH_ALGO_SHA512: return "SHA512";
                default: return "UNKNOWN-HashAlgorithmEnum";
            }
		case IdTokenEnum:
            switch (value) {
                case ID_TOKN_Central: return "Central";
                case ID_TOKN_eMAID: return "eMAID";
                case ID_TOKN_ISO14443: return "ISO14443";
                case ID_TOKN_ISO15693: return "ISO15693";
				case ID_TOKN_KeyCode: return "KeyCode";
				case ID_TOKN_Local: return "Local";
				case ID_TOKN_MacAddress: return "MacAddress";
				case ID_TOKN_NoAuthorization: return "NoAuthorization";
                default: return "UNKNOWN-IdTokenEnum";
            }
		case InstallCertificateStatusEnum:
            switch (value) {
                case INST_CERT_ST_Accepted: return "Accepted";
                case INST_CERT_ST_Rejected: return "Rejected";
                case INST_CERT_ST_Failed: return "Failed";
                default: return "UNKNOWN-InstallCertificateStatusEnum";
            }
		case InstallCertificateUseEnum:
            switch (value) {
                case INST_CERT_USE_V2GRootCertificate: return "V2GRootCertificate";
                case INST_CERT_USE_MORootCertificate: return "MORootCertificate";
                case INST_CERT_USE_CSMSRootCertificate: return "CSMSRootCertificate";
                case INST_CERT_USE_ManufacturerRootCertificate: return "ManufacturerRootCertificate";
				default: return "UNKNOWN-InstallCertificateUseEnum";
            }
		case Iso15118EVCertificateStatusEnum:
            switch (value) {
                case ISO_EV_CERT_ST_Accepted: return "Accepted";
                case ISO_EV_CERT_ST_Failed: return "Failed";
                default: return "UNKNOWN-Iso15118EVCertificateStatusEnum";
            }
		case LocationEnum:
            switch (value) {
                case LOC_Body: return "Body";
                case LOC_Cable: return "Cable";
                case LOC_EV: return "EV";
                case LOC_Inlet: return "Inlet";
				case LOC_Outlet: return "Outlet";
				default: return "UNKNOWN-LocationEnum";
            }
		case LogEnum:
            switch (value) {
                case LOG_DiagnosticsLog: return "DiagnosticsLog";
                case LOG_SecurityLog: return "SecurityLog";
                default: return "UNKNOWN-LogEnum";
            }
		case LogStatusEnum:
            switch (value) {
                case LOG_ST_Accepted: return "Accepted";
                case LOG_ST_Rejected: return "Rejected";
                case LOG_ST_AcceptedCanceled: return "AcceptedCanceled";
                default: return "UNKNOWN-LogStatusEnum";
            }
		case MeasurandEnum:
            switch (value) {
                case MEASRND_Current_Export: return "Current.Export";
                case MEASRND_Current_Import: return "Current.Import";
                case MEASRND_Current_Offered: return "Current.Offered";
                case MEASRND_Energy_Active_Export_Register: return "Energy.Active.Export.Register";
				case MEASRND_Energy_Active_Import_Register: return "Energy.Active.Import.Register";
				case MEASRND_Energy_Reactive_Export_Register: return "Energy.Reactive.Export.Register";
				case MEASRND_Energy_Reactive_Import_Register: return "Energy.Reactive.Import.Register";
				case MEASRND_Energy_Active_Export_Interval: return "Energy.Active.Export.Interval";
				case MEASRND_Energy_Active_Import_Interval: return "Energy.Active.Import.Interval";
				case MEASRND_Energy_Active_Net: return "Energy.Active.Net";
				case MEASRND_Energy_Reactive_Export_Interval: return "Energy.Reactive.Export.Interval";
				case MEASRND_Energy_Reactive_Import_Interval: return "Energy.Reactive.Import.Interval";
				case MEASRND_Energy_Reactive_Net: return "Energy.Reactive.Net";
				case MEASRND_Energy_Apparent_Net: return "Energy.Apparent.Net";
				case MEASRND_Energy_Apparent_Import: return "Energy.Apparent.Import";
				case MEASRND_Energy_Apparent_Export: return "Energy.Apparent.Export";
				case MEASRND_Frequency: return "Frequency";
				case MEASRND_Power_Active_Export: return "Power.Active.Export";
				case MEASRND_Power_Active_Import: return "Power.Active.Import";
				case MEASRND_Power_Factor: return "Power.Factor";
				case MEASRND_Power_Offered: return "Power.Offered";
				case MEASRND_Power_Reactive_Export: return "Power.Reactive.Export";
				case MEASRND_Power_Reactive_Import: return "Power.Reactive.Import";
				case MEASRND_SoC: return "SoC";
				case MEASRND_Voltage: return "Voltage";
                default: return "UNKNOWN-MeasurandEnum";
            }
		case MessageFormatEnum:
            switch (value) {
                case MSG_FRMT_ASCII: return "ASCII";
                case MSG_FRMT_HTML: return "HTML";
                case MSG_FRMT_URI: return "URI";
                case MSG_FRMT_UTF8: return "UTF8";
				default: return "UNKNOWN-MessageFormatEnum";
            }
		case MessagePriorityEnum:
            switch (value) {
                case MSG_PR_AlwaysFront: return "AlwaysFront";
                case MSG_PR_InFront: return "InFront";
                case MSG_PR_NormalCycle: return "NormalCycle";
                default: return "UNKNOWN-MessagePriorityEnum";
            }
		case MessageStateEnum:
            switch (value) {
                case MSG_ST_Charging: return "Charging";
                case MSG_ST_Faulted: return "Faulted";
                case MSG_ST_Idle: return "Idle";
                case MSG_ST_Unavailable: return "Unavailable";
				default: return "UNKNOWN-MessageStateEnum";
            }
		case MessageTriggerEnum:
            switch (value) {
                case MSG_TRIG_BootNotification: return "BootNotification";
                case MSG_TRIG_LogStatusNotification: return "LogStatusNotification";
                case MSG_TRIG_FirmwareStatusNotification: return "FirmwareStatusNotification";
                case MSG_TRIG_Heartbeat: return "Heartbeat";
				case MSG_TRIG_MeterValues: return "MeterValues";
				case MSG_TRIG_SignChargingStationCertificate: return "SignChargingStationCertificate";
				case MSG_TRIG_SignV2GCertificate: return "SignV2GCertificate";
				case MSG_TRIG_StatusNotification: return "StatusNotification";
				case MSG_TRIG_TransactionEvent: return "TransactionEvent";
				case MSG_TRIG_SignCombinedCertificate: return "SignCombinedCertificate";
				case MSG_TRIG_PublishFirmwareStatusNotification: return "PublishFirmwareStatusNotification";
                default: return "UNKNOWN-MessageTriggerEnum";
            }
		case MonitorEnum:
            switch (value) {
                case MNTR_UpperThreshold: return "UpperThreshold";
                case MNTR_LowerThreshold: return "LowerThreshold";
                case MNTR_Delta: return "Delta";
                case MNTR_Periodic: return "Periodic";
				case MNTR_PeriodicClockAligned: return "PeriodicClockAligned";
				default: return "UNKNOWN-MonitorEnum";
            }
		case MonitoringBaseEnum:
            switch (value) {
                case MNTR_BASE_All: return "All";
                case MNTR_BASE_FactoryDefault: return "FactoryDefault";
                case MNTR_BASE_HardWiredOnly: return "HardWiredOnly";
                default: return "UNKNOWN-MonitoringBaseEnum";
            }
		case MonitoringCriterionEnum:
            switch (value) {
                case MNTR_CRT_ThresholdMonitoring: return "SAMThresholdMonitoringPLE";
                case MNTR_CRT_DeltaMonitoring: return "DeltaMonitoring";
                case MNTR_CRT_PeriodicMonitoring: return "PeriodicMonitoring";
                default: return "UNKNOWN-MonitoringCriterionEnum";
            }
		case MutabilityEnum:
            switch (value) {
                case MUT_ReadOnly: return "ReadOnly";
                case MUT_WriteOnly: return "WriteOnly";
                case MUT_ReadWrite: return "ReadWrite";
                default: return "UNKNOWN-MutabilityEnum";
            }
		case NotifyEVChargingNeedsStatusEnum:
            switch (value) {
                case NOTI_EV_CHRG_NEED_ST_Accepted: return "Accepted";
                case NOTI_EV_CHRG_NEED_ST_Rejected: return "Rejected";
                case NOTI_EV_CHRG_NEED_ST_Processing: return "Processing";
                default: return "UNKNOWN-NotifyEVChargingNeedsStatusEnum";
            }
		case OCPPInterfaceEnum:
            switch (value) {
                case OCPP_INTR_Wired0: return "Wired0";
                case OCPP_INTR_Wired1: return "Wired1";
                case OCPP_INTR_Wired2: return "Wired2";
                case OCPP_INTR_Wired3: return "Wired3";
				case OCPP_INTR_Wireless0: return "Wireless0";
				case OCPP_INTR_Wireless1: return "Wireless1";
				case OCPP_INTR_Wireless2: return "Wireless2";
				case OCPP_INTR_Wireless3: return "Wireless3";
                default: return "UNKNOWN-OCPPInterfaceEnum";
            }
		case OCPPTransportEnum:
            switch (value) {
                case OCPP_TNSP_JSON: return "JSON";
                case OCPP_TNSP_SOAP: return "SOAP";
                default: return "UNKNOWN-OCPPTransportEnum";
            }
		case OCPPVersionEnum:
            switch (value) {
                case OCPP_VER_OCPP12: return "OCPP12";
                case OCPP_VER_OCPP15: return "OCPP15";
                case OCPP_VER_OCPP16: return "OCPP16";
                case OCPP_VER_OCPP20: return "OCPP20";
				default: return "UNKNOWN-OCPPVersionEnum";
            }
		case OperationalStatusEnum:
            switch (value) {
                case OPR_ST_Inoperative: return "Inoperative";
                case OPR_ST_Operative: return "Operative";
                default: return "UNKNOWN-OperationalStatusEnum";
            }
		case PhaseEnum:
            switch (value) {
                case PH_L1: return "L1";
                case PH_L2: return "L2";
                case PH_L3: return "L3";
                case PH_N: return "N";
				case PH_L1_N: return "L1-N";
				case PH_L2_N: return "L2-N";
				case PH_L3_N: return "L3-N";
				case PH_L1_L2: return "L1-L2";
				case PH_L2_L3: return "L2-L3";
				case PH_L3_L1: return "L3-L1";
                default: return "UNKNOWN-PhaseEnum";
            }
		case PublishFirmwareStatusEnum:
            switch (value) {
                case PUBL_FIRM_ST_Idle: return "Idle";
                case PUBL_FIRM_ST_DownloadScheduled: return "DownloadScheduled";
                case PUBL_FIRM_ST_Downloading: return "Downloading";
                case PUBL_FIRM_ST_Downloaded: return "Downloaded";
				case PUBL_FIRM_ST_Published: return "Published";
				case PUBL_FIRM_ST_DownloadFailed: return "DownloadFailed";
				case PUBL_FIRM_ST_DownloadPaused: return "DownloadPaused";
				case PUBL_FIRM_ST_InvalidChecksum: return "InvalidChecksum";
				case PUBL_FIRM_ST_ChecksumVerified: return "ChecksumVerified";
				case PUBL_FIRM_ST_PublishFailed: return "PublishFailed";
                default: return "UNKNOWN-PublishFirmwareStatusEnum";
            }
		case ReadingContextEnum:
            switch (value) {
                case RD_CONT_Interruption_Begin: return "Interruption.Begin";
                case RD_CONT_Interruption_End: return "Interruption.End";
                case RD_CONT_Other: return "Other";
                case RD_CONT_Sample_Clock: return "Sample.Clock";
				case RD_CONT_Sample_Periodic: return "Sample.Periodic";
				case RD_CONT_Transaction_Begin: return "Transaction.Begin";
				case RD_CONT_Transaction_End: return "Transaction.End";
				case RD_CONT_Trigger: return "Trigger";
                default: return "UNKNOWN-ReadingContextEnum";
            }
		case ReasonEnum:
            switch (value) {
                case RSN_DeAuthorized: return "DeAuthorized";
                case RSN_EmergencyStop: return "EmergencyStop";
                case RSN_EnergyLimitReached	: return "EnergyLimitReached";
                case RSN_EVDisconnected: return "EVDisconnected";
				case RSN_GroundFault: return "GroundFault";
				case RSN_ImmediateReset: return "ImmediateReset";
				case RSN_Local: return "Local";
				case RSN_LocalOutOfCredit: return "LocalOutOfCredit";
				case RSN_MasterPass: return "MasterPass";
				case RSN_Other: return "Other";
				case RSN_OvercurrentFault: return "OvercurrentFault";
				case RSN_PowerLoss: return "PowerLoss";
				case RSN_PowerQuality: return "PowerQuality";
				case RSN_Reboot: return "Reboot";
				case RSN_SOCLimitReached: return "SOCLimitReached";
				case RSN_StoppedByEV: return "StoppedByEV";
				case RSN_TimeLimitReached: return "TimeLimitReached";
				case RSN_Timeout: return "Timeout";
                default: return "UNKNOWN-ReasonEnum";
            }
		case RecurrencyKindEnum:
            switch (value) {
                case RECR_KND_Daily: return "Daily";
                case RECR_KND_Weekly: return "Weekly";
                default: return "UNKNOWN-RecurrencyKindEnum";
            }
		case RegistrationStatusEnum:
            switch (value) {
                case REG_ST_Accepted: return "Accepted";
                case REG_ST_Pending: return "Pending";
                case REG_ST_Rejected: return "Rejected";
                default: return "UNKNOWN-RegistrationStatusEnum";
            }
		case ReportBaseEnum:
            switch (value) {
                case RPRT_BASE_ConfigurationInventory: return "ConfigurationInventory";
                case RPRT_BASE_FullInventory: return "FullInventory";
                case RPRT_BASE_SummaryInventory: return "SummaryInventory";
				default: return "UNKNOWN-ReportBaseEnum";
            }
		case RequestStartStopStatusEnum:
            switch (value) {
                case REQ_ST_Accepted: return "Accepted";
                case REQ_ST_Rejected: return "Rejected";
                default: return "UNKNOWN-RequestStartStopStatusEnum";
            }
		case ReservationUpdateStatusEnum:
            switch (value) {
                case RES_UPD_ST_Expired: return "Expired";
                case RES_UPD_ST_Removed: return "Removed";
                default: return "UNKNOWN-ReservationUpdateStatusEnum";
            }
		case ReserveNowStatusEnum:
            switch (value) {
                case RES_NOW_Accepted: return "Accepted";
                case RES_NOW_Faulted: return "Faulted";
                case RES_NOW_Occupied: return "Occupied";
                case RES_NOW_Rejected: return "Rejected";
				case RES_NOW_Unavailable: return "Unavailable";
				default: return "UNKNOWN-ReserveNowStatusEnum";
            }
		case ResetEnum:
            switch (value) {
                case RST_Immediate: return "Immediate";
                case RST_OnIdle: return "OnIdle";
                default: return "UNKNOWN-ResetEnum";
            }
		case ResetStatusEnum:
            switch (value) {
                case RST_ST_Accepted: return "Accepted";
                case RST_ST_Rejected: return "Rejected";
                case RST_ST_Scheduled: return "Scheduled";
                default: return "UNKNOWN-ResetStatusEnum";
            }
		case SendLocalListStatusEnum:
            switch (value) {
                case SND_LOC_LIST_ST_Accepted: return "Accepted";
                case SND_LOC_LIST_ST_Failed: return "Failed";
                case SND_LOC_LIST_ST_VersionMismatch: return "VersionMismatch";
                default: return "UNKNOWN-SendLocalListStatusEnum";
            }
		case SetMonitoringStatusEnum:
            switch (value) {
                case SET_MNTR_ST_Accepted: return "Accpted";
                case SET_MNTR_ST_UnknownComponent: return "UnknownComponent";
                case SET_MNTR_ST_UnknownVariable: return "UnknownVariable";
                case SET_MNTR_ST_UnsupportedMonitorType: return "UnsupportedMonitorType";
				case SET_MNTR_ST_Rejected: return "Rejected";
				case SET_MNTR_ST_Duplicate: return "Duplicate";
				default: return "UNKNOWN-SetMonitoringStatusEnum";
            }
		case SetNetworkProfileStatusEnum:
            switch (value) {
                case SET_NTWK_PROF_ST_Accepted: return "Accepted";
                case SET_NTWK_PROF_ST_Rejected: return "Rejected";
                case SET_NTWK_PROF_ST_Failed: return "Failed";
                default: return "UNKNOWN-SetNetworkProfileStatusEnum";
            }
		case SetVariableStatusEnum:
            switch (value) {
                case SET_VAR_ST_Accepted: return "Accepted";
                case SET_VAR_ST_Rejected: return "Rejected";
                case SET_VAR_ST_UnknownComponent: return "UnknownComponent";
                case SET_VAR_ST_UnknownVariable: return "UnknownVariable";
				case SET_VAR_ST_NotSupportedAttributeType: return "NotSupportedAttributeType";
				case SET_VAR_ST_RebootRequired: return "RebootRequired";
				default: return "UNKNOWN-SetVariableStatusEnum";
            }
		case TransactionEventEnum:
            switch (value) {
                case TRNS_EVNT_Ended: return "Ended";
                case TRNS_EVNT_Started: return "Started";
                case TRNS_EVNT_Updated: return "Updated";
                default: return "UNKNOWN-TransactionEventEnum";
            }
		case TriggerMessageStatusEnum:
            switch (value) {
                case TRIG_MSG_ST_Accepted: return "Accepted";
                case TRIG_MSG_ST_Rejected: return "Rejected";
                case TRIG_MSG_ST_NotImplemented: return "NotImplemented";
                default: return "UNKNOWN-TriggerMessageStatusEnum";
            }
		case TriggerReasonEnum:
            switch (value) {
                case TRIG_RSN_Authorized: return "Authorized";
                case TRIG_RSN_CablePluggedIn: return "CablePluggedIn";
                case TRIG_RSN_ChargingRateChanged: return "ChargingRateChanged";
                case TRIG_RSN_ChargingStateChanged: return "ChargingStateChanged";
				case TRIG_RSN_Deauthorized: return "Deauthorized";
				case TRIG_RSN_EnergyLimitReached: return "EnergyLimitReached";
				case TRIG_RSN_EVCommunicationLost: return "EVCommunicationLost";
				case TRIG_RSN_EVConnectTimeout: return "EVConnectTimeout";
				case TRIG_RSN_MeterValueClock: return "MeterValueClock";
				case TRIG_RSN_MeterValuePeriodic: return "MeterValuePeriodic";
				case TRIG_RSN_TimeLimitReached: return "TimeLimitReached";
				case TRIG_RSN_Trigger: return "Trigger";
				case TRIG_RSN_UnlockCommand: return "UnlockCommand";
				case TRIG_RSN_StopAuthorized: return "StopAuthorized";
				case TRIG_RSN_EVDeparted: return "EVDeparted";
				case TRIG_RSN_EVDeteted: return "EVDetected";
				case TRIG_RSN_RemoteStop: return "RemoteStop";
				case TRIG_RSN_RemoteStart: return "RemoteStart";
				case TRIG_RSN_AbnormalCondition: return "AbnormalCondition";
				case TRIG_RSN_SignedDataReceived: return "SignedDataReceived";
				case TRIG_RSN_ResetCommand: return "ResetCommand";
				default: return "UNKNOWN-TriggerReasonEnum";
            }
		case UnlockStatusEnum:
            switch (value) {
                case UNLCK_ST_Unlocked: return "Unlocked";
                case UNLCK_ST_UnlockFailed: return "UnlockFailed";
                case UNLCK_ST_OngoingAuthorizedTransaction: return "OngoingAuthorizedTransaction";
                case UNLCK_ST_UnknownConnector: return "UnknownConnector";
				default: return "UNKNOWN-UnlockStatusEnum";
            }
		case UnpublishFirmwareStatusEnum:
            switch (value) {
                case UNPUB_FIRM_ST_DownloadOngoing: return "DownloadOngoing";
                case UNPUB_FIRM_ST_NoFirmware: return "NoFirmware";
                case UNPUB_FIRM_ST_Unpublished: return "Unpublished";
                default: return "UNKNOWN-UnpublishFirmwareStatusEnum";
            }
		case UpdateEnum:
            switch (value) {
                case UPD_Differential: return "Differential";
                case UPD_Full: return "Full";
                default: return "UNKNOWN-UpdateEnum";
            }
		case UpdateFirmwareStatusEnum:
            switch (value) {
                case UPD_FIRM_ST_Accepted: return "Accepted";
                case UPD_FIRM_ST_Rejected: return "Rejected";
                case UPD_FIRM_ST_AcceptedCanceled: return "AcceptedCanceled";
                case UPD_FIRM_ST_InvalidCertificate: return "InvalidCertificate";
				case UPD_FIRM_ST_RevokedCertificate: return "RevokedCertificate";
				default: return "UNKNOWN-UpdateFirmwareStatusEnum";
            }
		case UploadLogStatusEnum:
            switch (value) {
                case UPL_LOG_ST_BadMessage: return "BadMessage";
                case UPL_LOG_ST_Idle: return "Idle";
                case UPL_LOG_ST_NotSupportedOperation: return "NotSupportedOperation";
                case UPL_LOG_ST_PermissionDenied: return "PermissionDenied";
				case UPL_LOG_ST_Uploaded: return "Uploaded";
				case UPL_LOG_ST_UploadFailure: return "UploadFailure";
				case UPL_LOG_ST_Uploading: return "SAMPLUploadingE";
				case UPL_LOG_ST_AcceptedCanceled: return "AcceptedCanceled";
                default: return "UNKNOWN-UploadLogStatusEnum";
            }
		case VPNEnum:
            switch (value) {
                case VPN_IKEv2: return "IKEv2";
                case VPN_IPSec: return "IPSec";
                case VPN_L2TP: return "L2TP";
                case VPN_PPTP: return "PPTP";
				default: return "UNKNOWN-VPNEnum";
            }
        default:
            return "UNKNOWN-ENUM-TYPE";
    }
}

/****************************************************************************************************************************************/
/********************************************************** Request Functions ***********************************************************/
/****************************************************************************************************************************************/

/* ########## 1.1.1 AUTHORIZE REQUEST ########## */
void AuthorizeRequest201(char* reqJsonStr, char* certificate, IdTokenType idToken, OCSPRequestDataType iso15118CertificateHashData)	{

    /* ----- JSON FORMAT -----
    certificate (optional)
    idToken: IdTokenType
    iso15118CertificateHashData (optional): OCSPRequestDataType

    ----- EXAMPLE OUTPUT -----
    {"certificate": "SAMPLE",
    "idToken": {
            "idToken": "SAMPLE",
            "type": "SAMPLE",
            "additionalInfo": {
                    "additionalIdToken": "SAMPLE",
                    "type": "SAMPLE"
    }},
    "iso15118CertificateHashData": {
            "hashAlgorithm": "SAMPLE",
            "issuerKeyHash": "SAMPLE",
            "serialNumber": "SAMPLE",
            "responderURL": "SAMPLE"
    }}
    */

    sprintf(reqJsonStr, "{\"certificate\": \"%s\",\n", certificate);
    sprintf(reqJsonStr + strlen(reqJsonStr), "\"idToken\": {\n\t\"idToken\": \"%s\",\n", idToken.idToken);
    sprintf(reqJsonStr + strlen(reqJsonStr), "\t\"type\": \"%s\",\n", idToken.type);
    sprintf(reqJsonStr + strlen(reqJsonStr), "\t\"additionalInfo\": {\n\t\t\"additionalIdToken\": \"%s\",\n", idToken.additionalInfo.additionalIdToken);
    sprintf(reqJsonStr + strlen(reqJsonStr), "\t\t\"type\": \"%s\"\n}},\n", idToken.additionalInfo.type);
    sprintf(reqJsonStr + strlen(reqJsonStr), "\"iso15118CertificateHashData\": {\n\t\"hashAlgorithm\": \"%s\",\n", iso15118CertificateHashData.hashAlgorithm);
    sprintf(reqJsonStr + strlen(reqJsonStr), "\t\"issuerNameHash\": \"%s\",\n", iso15118CertificateHashData.issuerNameHash);
    sprintf(reqJsonStr + strlen(reqJsonStr), "\t\"issuerKeyHash\": \"%s\",\n", iso15118CertificateHashData.issuerKeyHash);
    sprintf(reqJsonStr + strlen(reqJsonStr), "\t\"serialNumber\": \"%s\",\n", iso15118CertificateHashData.serialNumber);
    sprintf(reqJsonStr + strlen(reqJsonStr), "\t\"responderURL\": \"%s\"\n}}", iso15118CertificateHashData.responderURL);
}

/* ########## 1.2.1 BOOT NOTIFICATION REQUEST ########## */
void BootNotificationRequest(char* reqJsonStr, char* reason, ChargingStationType chargingStation)	{

    /* ----- JSON FORMAT -----
    reason
    chargingStation: ChargingStationType

    ----- EXAMPLE OUTPUT -----
    {"reason": "ApplicationReset",
    "chargingStation": {
            "serialNumber": "SAMPLE_SerialNum",
            "model": "SAMPLE_MODEL",
            "vendorName": "SAMPLE_VENDOR",
            "firmwareVersion": "FIRMWARE",
            "modem": {
                    "iccid": "SAMPLE_ICCID",
                    "imsi": "SAMPLE_IMSI"
    }}}
    */

    sprintf(reqJsonStr, "{\"reason\": \"%s\",\n", reason);
    sprintf(reqJsonStr + strlen(reqJsonStr), "\"chargingStation\": {\n\t\"serialNumber\": \"%s\",\n", chargingStation.serialNumber);
    sprintf(reqJsonStr + strlen(reqJsonStr), "\t\"model\": \"%s\",\n", chargingStation.model);
    sprintf(reqJsonStr + strlen(reqJsonStr), "\t\"vendorName\": \"%s\",\n", chargingStation.vendorName);
    sprintf(reqJsonStr + strlen(reqJsonStr), "\t\"firmwareVersion\": \"%s\",\n", chargingStation.firmwareVersion);
    sprintf(reqJsonStr + strlen(reqJsonStr), "\t\"modem\": {\n\t\t\"iccid\": \"%s\",\n", chargingStation.modem.iccid);
    sprintf(reqJsonStr + strlen(reqJsonStr), "\t\t\"imsi\": \"%s\"\n}}}", chargingStation.modem.imsi);
}

/* ########## 1.9.1 CLEARED CHARGING LIMIT REQUEST ########## */
void ClearedChargingLimitRequest(char* reqJsonStr, ChargingLimitSourceEnumType chargingLimitSource, int32_t evseId)   {

    /* ----- JSON FORMAT -----
    chargingLimitSource - ChargingLimitSourceEnumType
    evseId (optional) {int}

    ----- EXAMPLE OUTPUT -----
    {"chardingLimitSource": "EMS",
    "evseId": 0
    }
    */

    sprintf(reqJsonStr, "{\"chardingLimitSource\": \"%s\",\n", enum_to_str(ChargingLimitSourceEnum, chargingLimitSource));
    sprintf(reqJsonStr + strlen(reqJsonStr), "\"evseId\": %d\n}", evseId);
}

/* ########## 1.13.1 DATA TRANSFER REQUEST ########## */
/* ########## Goes Both Ways ########## */
void DataTransferRequest(char* reqJsonStr, char* messageId, char* data, char* vendorId)   {

	/* ----- JSON FORMAT -----
    messageId (optional)
    data (optional) {any type}
    vendorId

    ----- EXAMPLE OUTPUT -----
    {"messageId": "SAMPLE",
    "data": "SAMPLE",
    "vendorId": "SAMPLE"
    }
    */

    sprintf(reqJsonStr, "{\"messageId\": \"%s\",\n", messageId);
    sprintf(reqJsonStr + strlen(reqJsonStr), "\"data\": \"%s\",\n", data);
    sprintf(reqJsonStr + strlen(reqJsonStr), "\"vendorId\": \"%s\"\n}", vendorId);
}

/* ########## 1.15.1 FIRMWARE STATUS NOTIFICATION REQUEST ########## */
void FirmwareStatusNotificationRequest(char* reqJsonStr, FirmwareStatusEnumType status, int32_t requestId) {

    /* ----- JSON FORMAT -----
    status - FirmwareStatusEnumType
    requestId (optional) {int}

    ----- EXAMPLE OUTPUT -----
    {"status": "Downloaded",
    "requestId": 1
    }
    */

    sprintf(reqJsonStr, "{\"status\": \"%s\",\n", enum_to_str(FirmwareStatusEnum, status));
    sprintf(reqJsonStr + strlen(reqJsonStr), "\"requestId\": %d\n}", requestId);
}

/* ########## 1.16.1 GET 15118 EV CERTIFICATE REQUEST ########## */
void Get15118EVCertificateRequest(char* reqJsonStr, char* iso15118SchemaVersion, CertificateActionEnumType action, char* exiRequest)  {

    /* ----- JSON FORMAT -----
    iso15118SchemaVersion
    action - CertificateActionEnumType
    exiRequest

    ----- EXAMPLE OUTPUT -----
    {"iso15118SchemaVersion": "SAMPLE",
    "action": "Install",
    "exiRequest": "SAMPLE"
    }
    */

    sprintf(reqJsonStr, "{\"iso15118SchemaVersion\": \"%s\",\n", iso15118SchemaVersion);
    sprintf(reqJsonStr + strlen(reqJsonStr), "\"action\": \"%s\",\n", enum_to_str(CertificateActionEnum, action));
    sprintf(reqJsonStr + strlen(reqJsonStr), "\"exiRequest\": \"%s\"\n}", exiRequest);
}

/* ########## 1.18.1 GET CERTIFICATE STATUS REQUEST ########## */
void GetCertificateStatusRequest(char* reqJsonStr, OCSPRequestDataType ocspRequestData)   {

    /* ----- JSON FORMAT -----
    ocspRequestData: OCSPRequestDataType

    ----- EXAMPLE OUTPUT -----
    {"ocspRequestData": {
            "hashAlgorithm": "SHA256",
            "issuerKeyHash": "SAMPLE",
            "serialNumber": "SAMPLE",
            "responderURL": "SAMPLE"
    }}
    */

    sprintf(reqJsonStr, "{\"ocspRequestData\": {\n\t\"hashAlgorithm\": \"%s\",\n", ocspRequestData.hashAlgorithm);
    sprintf(reqJsonStr + strlen(reqJsonStr), "\t\"issuerKeyHash\": \"%s\",\n", ocspRequestData.issuerKeyHash);
    sprintf(reqJsonStr + strlen(reqJsonStr), "\t\"serialNumber\": \"%s\",\n", ocspRequestData.serialNumber);
    sprintf(reqJsonStr + strlen(reqJsonStr), "\t\"responderURL\": \"%s\"\n}}", ocspRequestData.responderURL);
}

/* ########## 1.21.1 GET DISPLAY MESSAGES REQUEST ########## */
void GetDisplayMessagesRequest(char* reqJsonStr, int32_t id, int32_t requestId, MessagePriorityEnumType priority, MessageStateEnumType state) {

    /* ----- JSON FORMAT -----
    id (optional) {int}
    requestId {int}
    priority (optional) - MessagePriorityEnumType
    state (optional) -  MessageStateEnumType

    ----- EXAMPLE OUTPUT -----
    {"id": 1,
    "requestId": 0,
    "priority": "NormalCycle",
    "state": "Charging"
    }
    */

    sprintf(reqJsonStr, "{\"id\": %d,\n", id);
    sprintf(reqJsonStr + strlen(reqJsonStr), "\"requestId\": %d,\n", requestId);
    sprintf(reqJsonStr + strlen(reqJsonStr), "\"priority\": \"%s\",\n", enum_to_str(MessagePriorityEnum, priority));
    sprintf(reqJsonStr + strlen(reqJsonStr), "\"state\": \"%s\"\n}", enum_to_str(MessageStateEnum, state));
}

/* ########## HEARTBEAT ########## */
// Request has no fields defined

/* ########## 1.31.1 LOG STATUS NOTIFICATION REQUEST ########## */
void LogStatusNotificationRequest(char* reqJsonStr, UploadLogStatusEnumType status, int32_t requestId)    {

    /* ----- JSON FORMAT -----
    status - UploadLogStatusEnumType
    requestId (optional) {int}

    ----- EXAMPLE OUTPUT -----
    {"status": "Idle",
    "requestId": 1
    }
    */

    sprintf(reqJsonStr, "{\"status\": \"%s\",\n", enum_to_str(UploadLogStatusEnum, status));
    sprintf(reqJsonStr + strlen(reqJsonStr), "\"requestId\": %d\n}", requestId);
}

/* ########## 1.32.1 METER VALUES REQUEST ########## */
void MeterValuesRequest(char* reqJsonStr, int32_t evseId, MeterValueType meterValue)  {

    /* ----- JSON FORMAT -----
    evseId {int}
    meterValue: MeterValueType

    ####### -------- dateTime DataType -------- #######

    1990-12-31T23:59:60Z - <year[4]>-<month[2]>-<date[2]>T<hour[2]>:<minute[2]>:<second[2]>Z
    Z represents UTC

    1990-12-31T15:59:60.52-08:00 - <year[4]>-<month[2]>-<date[2]>T<hour[2]>:<minute[2]>:<second[2]>.<[2]><timezone>

    ----- EXAMPLE OUTPUT -----
    {"evseId": 1,
    "meterValue": {
            "timestamp": "1990-12-31T23:59:60Z",
            "sampledValue": {
                    "value": 1.500000,
                    "context": "Other",
                    "measurand": "Current.Export",
                    "phase": "L1",
                    "location": "EV",
                    "signedMeterValue": {
                            "signedMeterData": "SAMPLE",
                            "signingMethod": "SAMPLE",
                            "encodingMethod": "SAMPLE",
                            "publicKey": "SAMPLE"
                    },
                    "unitOfMeasure": {
                            "unit": "SAMPLE",
                            "multiplier": 2
                    }
            }
    }}
    */

    sprintf(reqJsonStr, "{\"evseId\": %d,\n", evseId);
    sprintf(reqJsonStr + strlen(reqJsonStr), "\"meterValue\": {\n\t\"timestamp\": \"%s\",\n", meterValue.timestamp);
    sprintf(reqJsonStr + strlen(reqJsonStr), "\t\"sampledValue\": {\n\t\t\"value\": %f,\n", meterValue.sampledValue.value);
    sprintf(reqJsonStr + strlen(reqJsonStr), "\t\t\"context\": \"%s\",\n", meterValue.sampledValue.context);
    sprintf(reqJsonStr + strlen(reqJsonStr), "\t\t\"measurand\": \"%s\",\n", meterValue.sampledValue.measurand);
    sprintf(reqJsonStr + strlen(reqJsonStr), "\t\t\"phase\": \"%s\",\n", meterValue.sampledValue.phase);
    sprintf(reqJsonStr + strlen(reqJsonStr), "\t\t\"location\": \"%s\",\n", meterValue.sampledValue.location);
    sprintf(reqJsonStr + strlen(reqJsonStr), "\t\t\"signedMeterValue\": {\n\t\t\t\"signedMeterData\": \"%s\",\n", meterValue.sampledValue.signedMeterValue.signedMeterData);
    sprintf(reqJsonStr + strlen(reqJsonStr), "\t\t\t\"signingMethod\": \"%s\",\n", meterValue.sampledValue.signedMeterValue.signingMethod);
    sprintf(reqJsonStr + strlen(reqJsonStr), "\t\t\t\"encodingMethod\": \"%s\",\n", meterValue.sampledValue.signedMeterValue.encodingMethod);
    sprintf(reqJsonStr + strlen(reqJsonStr), "\t\t\t\"publicKey\": \"%s\"\n", meterValue.sampledValue.signedMeterValue.publicKey);
    sprintf(reqJsonStr + strlen(reqJsonStr), "\t\t},\n\t\t\"unitOfMeasure\": {\n\t\t\t\"unit\": \"%s\",\n", meterValue.sampledValue.unitOfMeasure.unit);
    sprintf(reqJsonStr + strlen(reqJsonStr), "\t\t\t\"multiplier\": %d\n\t\t}\n\t}\n}}", meterValue.sampledValue.unitOfMeasure.multiplier);
}

/* ########## 1.33.1 NOTIFY CHARGING LIMIT REQUEST ########## */
void NotifyChargingLimitRequest(char* reqJsonStr, int32_t evseId, ChargingLimitType chargingLimit, ChargingScheduleType chargingSchedule) {

    /* ----- JSON FORMAT -----
    evseId (optional) {int}
    chargingLimit: ChargingLimitType
    chargingSchedule (optional): ChargingScheduleType

    ----- EXAMPLE OUTPUT -----
    {"evseId": 0,
    "chargingLimit": {
            "chargingLimitSource": "EMS",
            "isGridCritical": "false"
    },
    "chargingSchedule": {
            "id": 0,
            "startSchedule": "1990-12-31T23:59:60Z",
            "duration": 5,
            "chargingRateUnit": "W",
            "minChargingRate": 0.500000,
            "chargingSchedulePeriod": {
                    "startPeriod": 0,
                    "limit": 10.500000,
                    "numberPhases": 10,
                    "phaseToUse": 10
            },
            "salesTariff": {
                    "id": 0"
                    "salesTariffDescription": "SAMPLE",
                    "numEPriceLevels": 0,
                    "salesTariffEntry": {
                            "ePriceLevel": 0,
                            "relativeTimeInterval": {
                                    "start": 0,
                                    "duration": 0
                            },
                            "consumptionCost": {
                                    "startValue": 0.500000,
                                    "cost": {
                                            "costKind": "CarbonDioxideEmission",
                                            "amount": 0,
                                            "amountMultiplier": 1
                                    }
                            }
                    }
            }
            }
    }
    */

    sprintf(reqJsonStr, "{\"evseId\": %d,\n", evseId);
    sprintf(reqJsonStr + strlen(reqJsonStr), "\"chargingLimit\": {\n");
    sprintf(reqJsonStr + strlen(reqJsonStr), "\t\"chargingLimitSource\": \"%s\",\n", chargingLimit.chargingLimitSource);
    sprintf(reqJsonStr + strlen(reqJsonStr), "\t\"isGridCritical\": \"%s\"\n},\n", chargingLimit.isGridCritical ? "true" : "false");
    sprintf(reqJsonStr + strlen(reqJsonStr), "\"chargingSchedule\": {\n\t\"id\": %d,\n", chargingSchedule.id);
    sprintf(reqJsonStr + strlen(reqJsonStr), "\t\"startSchedule\": \"%s\",\n", chargingSchedule.startSchedule);
    sprintf(reqJsonStr + strlen(reqJsonStr), "\t\"duration\": %d,\n", chargingSchedule.duration);
    sprintf(reqJsonStr + strlen(reqJsonStr), "\t\"chargingRateUnit\": \"%s\",\n", chargingSchedule.chargingRateUnit);
    sprintf(reqJsonStr + strlen(reqJsonStr), "\t\"minChargingRate\": %f,\n", chargingSchedule.minChargingRate);
    sprintf(reqJsonStr + strlen(reqJsonStr), "\t\"chargingSchedulePeriod\": {\n\t\t\"startPeriod\": %d,\n", chargingSchedule.chargingSchedulePeriod.startPeriod);
    sprintf(reqJsonStr + strlen(reqJsonStr), "\t\t\"limit\": %f,\n", chargingSchedule.chargingSchedulePeriod.limit);
    sprintf(reqJsonStr + strlen(reqJsonStr), "\t\t\"numberPhases\": %d,\n", chargingSchedule.chargingSchedulePeriod.numberPhases);
    sprintf(reqJsonStr + strlen(reqJsonStr), "\t\t\"phaseToUse\": %d\n\t},\n", chargingSchedule.chargingSchedulePeriod.phaseToUse);
    sprintf(reqJsonStr + strlen(reqJsonStr), "\t\"salesTariff\": {\n\t\t\"id\": %d,\n", chargingSchedule.salesTariff.id);
    sprintf(reqJsonStr + strlen(reqJsonStr), "\t\t\"salesTariffDescription\": \"%s\",\n", chargingSchedule.salesTariff.salesTariffDescription);
    sprintf(reqJsonStr + strlen(reqJsonStr), "\t\t\"numEPriceLevels\": %d,\n", chargingSchedule.salesTariff.numEPriceLevels);
    sprintf(reqJsonStr + strlen(reqJsonStr), "\t\t\"salesTariffEntry\": {\n\t\t\t\"ePriceLevel\": %d,\n", chargingSchedule.salesTariff.salesTariffEntry.ePriceLevel);
    sprintf(reqJsonStr + strlen(reqJsonStr), "\t\t\t\"relativeTimeInterval\": {\n\t\t\t\t\"start\": %d,\n", chargingSchedule.salesTariff.salesTariffEntry.relativeTimeInterval.start);
    sprintf(reqJsonStr + strlen(reqJsonStr), "\t\t\t\t\"duration\": %d\n\t\t\t},\n", chargingSchedule.salesTariff.salesTariffEntry.relativeTimeInterval.duration);
    sprintf(reqJsonStr + strlen(reqJsonStr), "\t\t\t\"consumptionCost\": {\n\t\t\t\t\"startValue\": %f,\n", chargingSchedule.salesTariff.salesTariffEntry.consumptionCost.startValue);
    sprintf(reqJsonStr + strlen(reqJsonStr), "\t\t\t\t\"cost\": {\n\t\t\t\t\t\"costKind\": \"%s\",\n", chargingSchedule.salesTariff.salesTariffEntry.consumptionCost.cost.costKind);
    sprintf(reqJsonStr + strlen(reqJsonStr), "\t\t\t\t\t\"amount\": %d,\n", chargingSchedule.salesTariff.salesTariffEntry.consumptionCost.cost.amount);
    sprintf(reqJsonStr + strlen(reqJsonStr), "\t\t\t\t\t\"amountMultiplier\": %d\n\t\t\t\t}\n\t\t\t}\n\t\t}\n\t}\n\t}\n}\n", chargingSchedule.salesTariff.salesTariffEntry.consumptionCost.cost.amountMultiplier);
}

/* ########## 1.34.1 NOTIFY CUSTOMER INFORMATION ########## */
void NotifyCustomerInformationRequest(char* reqJsonStr, char* data, int8_t tbc, int32_t seqNo, char* generatedAt, int32_t requestId)  {

    /* ----- JSON FORMAT -----
    data
    tbc (optional) {bool (int)}
    seqNo {int}
    generatedAt {dateTime}
    requestId {int}

    ----- EXAMPLE OUTPUT -----
    {"data": "SAMPLE",
    "tbc": "false",
    "seqNo": 0,
    "generatedAt": "1990-12-31T23:59:60Z",
    "requestId": 0
    }
    */

    sprintf(reqJsonStr, "{\"data\": \"%s\",\n", data);
    sprintf(reqJsonStr + strlen(reqJsonStr), "\"tbc\": \"%s\",\n", tbc ? "true" : "false");
    sprintf(reqJsonStr + strlen(reqJsonStr), "\"seqNo\": %d,\n", seqNo);
    sprintf(reqJsonStr + strlen(reqJsonStr), "\"generatedAt\": \"%s\",\n", generatedAt);
    sprintf(reqJsonStr + strlen(reqJsonStr), "\"requestId\": %d\n}", requestId);
}

/* ########## 1.35.1 NOTIFY DISPLAY MESSAGES REQUEST ########## */
void NotifyDisplayMessagesRequest(char* reqJsonStr, int32_t requestId, int8_t tbc, MessageInfoType messageInfo)   {

    /* ----- JSON FORMAT -----
    requestId {int}
    tbc (optional) {bool (int)}
    messageInfo (optional): MessageInfoType

    ----- EXAMPLE OUTPUT -----
    {"requestId": 0,
    "tbc": "false",
    "messageInfo": {
            "id": 0,
            "priority": "AlwaysFront",
            "state": "Charging",
            "startDateTime": "2023-12-30T23:59:60Z",
            "endDateTime": "2023-12-31T23:59:60Z",
            "transactionId": "SAMPLE",
            "message": {
                    "format": "ASCII",
                    "language": "SAMPLE",
                    "content": "SAMPLE"
            },
            "display": {
                    "name": "SAMPLE",
                    "instance": "SAMPLE",
                    "evse": {
                            "id": 1,
                            "connectorId": 0
                    }
            }
    }
    }
    */

    sprintf(reqJsonStr, "{\"requestId\": %d", requestId);
    sprintf(reqJsonStr + strlen(reqJsonStr), ",\n\"tbc\": \"%s\"", tbc ? "true" : "false");
    sprintf(reqJsonStr + strlen(reqJsonStr), ",\n\"messageInfo\": {\n");
    sprintf(reqJsonStr + strlen(reqJsonStr), "\t\"id\": %d,\n", messageInfo.id);
    sprintf(reqJsonStr + strlen(reqJsonStr), "\t\"priority\": \"%s\"", messageInfo.priority);
    sprintf(reqJsonStr + strlen(reqJsonStr), ",\n\t\"state\": \"%s\"", messageInfo.state);
    sprintf(reqJsonStr + strlen(reqJsonStr), ",\n\t\"startDateTime\": \"%s\"", messageInfo.startDateTime);
    sprintf(reqJsonStr + strlen(reqJsonStr), ",\n\t\"endDateTime\": \"%s\"", messageInfo.endDateTime);
    sprintf(reqJsonStr + strlen(reqJsonStr), ",\n\t\"transactionId\": \"%s\"", messageInfo.transactionId);
    sprintf(reqJsonStr + strlen(reqJsonStr), ",\n\t\"message\": {\n");
    sprintf(reqJsonStr + strlen(reqJsonStr), "\t\t\"format\": \"%s\",\n", messageInfo.message.format);
    sprintf(reqJsonStr + strlen(reqJsonStr), "\t\t\"language\": \"%s\"", messageInfo.message.language);
    sprintf(reqJsonStr + strlen(reqJsonStr), ",\n\t\t\"content\": \"%s\"", messageInfo.message.content);
    sprintf(reqJsonStr + strlen(reqJsonStr), "\n\t}");
    sprintf(reqJsonStr + strlen(reqJsonStr), ",\n\t\"display\": {\n");
    sprintf(reqJsonStr + strlen(reqJsonStr), "\t\t\"name\": \"%s\"", messageInfo.display.name);
    sprintf(reqJsonStr + strlen(reqJsonStr), ",\n\t\t\"instance\": \"%s\"", messageInfo.display.instance);
    sprintf(reqJsonStr + strlen(reqJsonStr), ",\n\t\t\"evse\": {\n");
    sprintf(reqJsonStr + strlen(reqJsonStr), "\t\t\t\"id\": %d", messageInfo.display.evse.id);
    sprintf(reqJsonStr + strlen(reqJsonStr), ",\n\t\t\t\"connectorId\": %d", messageInfo.display.evse.connectorId);
    sprintf(reqJsonStr + strlen(reqJsonStr), "\n\t\t}");
    sprintf(reqJsonStr + strlen(reqJsonStr), "\n\t}");
    sprintf(reqJsonStr + strlen(reqJsonStr), "\n}");
    sprintf(reqJsonStr + strlen(reqJsonStr), "\n}");
}

/* ########## 1.36.1 NOTIFY EV CHARGING NEEDS REQUEST ########## */
void NotifyEVChargingNeedsRequest(char* reqJsonStr, int32_t maxSchedulerTuples, int32_t evseId, ChargingNeedsType chargingNeeds)  {

    /* ----- JSON FORMAT -----
    maxSchedulerTuples (optional) {int}
    evseId {int}
    chargingNeeds: ChargingNeedsType

    ----- EXAMPLE OUTPUT -----
    {"maxSchedulerTuples": 1,
    "evseId": 0,
    "chargingNeeds": {
            "requestedEnergyTransfer": "DC",
            "departureTime": "2023-12-30T23:59:60Z",
            "acChargingParameters": {
                    "energyAmount": 0,
                    "evMinCurrent": 1,
                    "evMaxCurrent": 1,
                    "evMaxVoltage": 1
            },
            "dcChargingParameters": {
                    "evMaxCurrent": 1,
                    "evMaxVoltage": 1,
                    "energyAmount": 1,
                    "evMaxPower": 1
            }
    }
    }
    */

    sprintf(reqJsonStr, "{\"maxSchedulerTuples\": %d,\n", maxSchedulerTuples);
    sprintf(reqJsonStr + strlen(reqJsonStr), "\"evseId\": %d,\n", evseId);
    sprintf(reqJsonStr + strlen(reqJsonStr), "\"chargingNeeds\": {\n\t\"requestedEnergyTransfer\": \"%s\",\n", chargingNeeds.requestedEnergyTransfer);
    sprintf(reqJsonStr + strlen(reqJsonStr), "\t\"departureTime\": \"%s\",\n", chargingNeeds.departureTime);
    sprintf(reqJsonStr + strlen(reqJsonStr), "\t\"acChargingParameters\": {\n\t\t\"energyAmount\": %d,\n", chargingNeeds.acChargingParameters.energyAmount);
    sprintf(reqJsonStr + strlen(reqJsonStr), "\t\t\"evMinCurrent\": %d,\n", chargingNeeds.acChargingParameters.evMinCurrent);
    sprintf(reqJsonStr + strlen(reqJsonStr), "\t\t\"evMaxCurrent\": %d,\n", chargingNeeds.acChargingParameters.evMaxCurrent);
    sprintf(reqJsonStr + strlen(reqJsonStr), "\t\t\"evMaxVoltage\": %d\n", chargingNeeds.acChargingParameters.evMaxVoltage);
    sprintf(reqJsonStr + strlen(reqJsonStr), "\t},\n\t\"dcChargingParameters\": {\n\t\t\"evMaxCurrent\": %d,\n", chargingNeeds.dcChargingParameters.evMaxCurrent);
    sprintf(reqJsonStr + strlen(reqJsonStr), "\t\t\"evMaxVoltage\": %d,\n", chargingNeeds.dcChargingParameters.evMaxVoltage);
    sprintf(reqJsonStr + strlen(reqJsonStr), "\t\t\"energyAmount\": %d,\n", chargingNeeds.dcChargingParameters.energyAmount);
    sprintf(reqJsonStr + strlen(reqJsonStr), "\t\t\"evMaxPower\": %d\n\t}\n}\n}", chargingNeeds.dcChargingParameters.evMaxPower);
}

/* ########## 1.37.1 NOTIFY EV CHARGING SCHEDULE REQUEST ########## */
void NotifyEVChargingScheduleRequest(char* reqJsonStr, char* timeBase, int32_t evseId, ChargingScheduleType chargingSchedule) {

    /* ----- JSON FORMAT -----
    timeBase {dateTime}
    evseId {int}
    chargingSchedule (optional): ChargingScheduleType

    ----- EXAMPLE OUTPUT -----
    {"timeBase": "2023-12-30T23:59:60Z",
    "evseId": 0,
    "chargingSchedule": {
            "id": 1,
            "startSchedule": "2023-12-31T23:59:60Z",
            "duration": 1,
            "chargingRateUnit": "W",
            "minChargingRate": 0.500000,
            "chargingSchedulePeriod": {
                    "startPeriod": 1,
                    "limit": 10.500000,
                    "numberPhases": 1,
                    "phaseToUse": 1
            },
            "salesTariff": {
                    "id": 1,
                    "salesTariffDescription": "SAMPLE",
                    "numEPriceLevels": 1,
                    "salesTariffEntry": {
                            "ePriceLevel": 1,
                            "relativeTimeInterval": {
                                    "start": 0,
                                    "duration": 0
                            },
                            "consumptionCost": {
                                    "startValue": 0.500000,
                                    "cost": {
                                            "costKind": "RelativePricePercentage",
                                            "amount": 0,
                                            "amountMultiplier": 1
                                    }
                            }
                    }
            }
            }
    }
    */

    sprintf(reqJsonStr, "{\"timeBase\": \"%s\",\n", timeBase);
    sprintf(reqJsonStr + strlen(reqJsonStr), "\"evseId\": %d,\n", evseId);
    sprintf(reqJsonStr + strlen(reqJsonStr), "\"chargingSchedule\": {\n\t\"id\": %d,\n", chargingSchedule.id);
    sprintf(reqJsonStr + strlen(reqJsonStr), "\t\"startSchedule\": \"%s\",\n", chargingSchedule.startSchedule);
    sprintf(reqJsonStr + strlen(reqJsonStr), "\t\"duration\": %d,\n", chargingSchedule.duration);
    sprintf(reqJsonStr + strlen(reqJsonStr), "\t\"chargingRateUnit\": \"%s\",\n", chargingSchedule.chargingRateUnit);
    sprintf(reqJsonStr + strlen(reqJsonStr), "\t\"minChargingRate\": %f,\n", chargingSchedule.minChargingRate);
    sprintf(reqJsonStr + strlen(reqJsonStr), "\t\"chargingSchedulePeriod\": {\n\t\t\"startPeriod\": %d,\n", chargingSchedule.chargingSchedulePeriod.startPeriod);
    sprintf(reqJsonStr + strlen(reqJsonStr), "\t\t\"limit\": %f,\n", chargingSchedule.chargingSchedulePeriod.limit);
    sprintf(reqJsonStr + strlen(reqJsonStr), "\t\t\"numberPhases\": %d,\n", chargingSchedule.chargingSchedulePeriod.numberPhases);
    sprintf(reqJsonStr + strlen(reqJsonStr), "\t\t\"phaseToUse\": %d\n\t},\n", chargingSchedule.chargingSchedulePeriod.phaseToUse);
    sprintf(reqJsonStr + strlen(reqJsonStr), "\t\"salesTariff\": {\n\t\t\"id\": %d,\n", chargingSchedule.salesTariff.id);
    sprintf(reqJsonStr + strlen(reqJsonStr), "\t\t\"salesTariffDescription\": \"%s\",\n", chargingSchedule.salesTariff.salesTariffDescription);
    sprintf(reqJsonStr + strlen(reqJsonStr), "\t\t\"numEPriceLevels\": %d,\n", chargingSchedule.salesTariff.numEPriceLevels);
    sprintf(reqJsonStr + strlen(reqJsonStr), "\t\t\"salesTariffEntry\": {\n\t\t\t\"ePriceLevel\": %d,\n", chargingSchedule.salesTariff.salesTariffEntry.ePriceLevel);
    sprintf(reqJsonStr + strlen(reqJsonStr), "\t\t\t\"relativeTimeInterval\": {\n\t\t\t\t\"start\": %d,\n", chargingSchedule.salesTariff.salesTariffEntry.relativeTimeInterval.start);
    sprintf(reqJsonStr + strlen(reqJsonStr), "\t\t\t\t\"duration\": %d\n\t\t\t},\n", chargingSchedule.salesTariff.salesTariffEntry.relativeTimeInterval.duration);
    sprintf(reqJsonStr + strlen(reqJsonStr), "\t\t\t\"consumptionCost\": {\n\t\t\t\t\"startValue\": %f,\n", chargingSchedule.salesTariff.salesTariffEntry.consumptionCost.startValue);
    sprintf(reqJsonStr + strlen(reqJsonStr), "\t\t\t\t\"cost\": {\n\t\t\t\t\t\"costKind\": \"%s\",\n", chargingSchedule.salesTariff.salesTariffEntry.consumptionCost.cost.costKind);
    sprintf(reqJsonStr + strlen(reqJsonStr), "\t\t\t\t\t\"amount\": %d,\n", chargingSchedule.salesTariff.salesTariffEntry.consumptionCost.cost.amount);
    sprintf(reqJsonStr + strlen(reqJsonStr), "\t\t\t\t\t\"amountMultiplier\": %d\n\t\t\t\t}\n\t\t\t}\n\t\t}\n\t}\n\t}\n}\n", chargingSchedule.salesTariff.salesTariffEntry.consumptionCost.cost.amountMultiplier);
}

/* ########## 1.38.1 NOTIFY EVENT REQUEST ########## */
//void NotifyEventRequest(char* reqJsonStr, char* generatedAt, int8_t tbc, int32_t seqNo, EventDataType eventData)  {
//
//    /* ----- JSON FORMAT -----
//    generatedAt {dateTime}
//    tbc (optional) {int (bool)}
//    seqNo {int}
//    eventData: EventDataType
//
//    ----- EXAMPLE OUTPUT -----
//    {"generatedAt": "2023-12-30T23:59:60Z",
//    "tbc": "false",
//    "seqNo": 0,
//    "eventData": {
//            "eventId": 1,
//            "timestamp": "2023-12-31T23:59:60Z",
//            "trigger": "Periodic",
//            "cause": 1,
//            "actualValue": "SAMPLE",
//            "techCode": "SAMPLE",
//            "techInfo": "SAMPLE",
//            "cleared": "false",
//            "transactionId": "SAMPLE",
//            "variableMonitoringId": 1,
//            "eventNotificationType": "HardWiredMonitor",
//            "component": {
//                    "name": "SAMPLE",
//                    "instance": "SAMPLE",
//                    "evse": {
//                            "id": 1,
//                            "connectorId": 0
//                    }
//            },
//            "variable": {
//                    "name": "SAMPLE",
//                    "instance": "SAMPLE"
//            }
//    }
//    }
//    */
//
//    sprintf(reqJsonStr, "{\"generatedAt\": \"%s\",\n", generatedAt);
//    sprintf(reqJsonStr + strlen(reqJsonStr), "\"tbc\": \"%s\",\n", tbc ? "true" : "false");
//    sprintf(reqJsonStr + strlen(reqJsonStr), "\"seqNo\": %d,\n", seqNo);
//    sprintf(reqJsonStr + strlen(reqJsonStr), "\"eventData\": {\n\t\"eventId\": %d,\n", eventData.eventId);
//    sprintf(reqJsonStr + strlen(reqJsonStr), "\t\"timestamp\": \"%s\",\n", eventData.techCode);
//    sprintf(reqJsonStr + strlen(reqJsonStr), "\t\"trigger\": \"%s\",\n", eventData.trigger);
//    sprintf(reqJsonStr + strlen(reqJsonStr), "\t\"cause\": %d,\n", eventData.cause);
//    sprintf(reqJsonStr + strlen(reqJsonStr), "\t\"actualValue\": \"%s\",\n", eventData.actualValue);
//    sprintf(reqJsonStr + strlen(reqJsonStr), "\t\"techCode\": \"%s\",\n", eventData.techCode);
//    sprintf(reqJsonStr + strlen(reqJsonStr), "\t\"techInfo\": \"%s\",\n", eventData.techInfo);
//    sprintf(reqJsonStr + strlen(reqJsonStr), "\t\"cleared\": \"%s\",\n", eventData.cleared ? "true" : "false");
//    sprintf(reqJsonStr + strlen(reqJsonStr), "\t\"transactionId\": \"%s\",\n", eventData.transactionId);
//    sprintf(reqJsonStr + strlen(reqJsonStr), "\t\"variableMonitoringId\": %d,\n", eventData.variableMonitoringId);
//    sprintf(reqJsonStr + strlen(reqJsonStr), "\t\"eventNotificationType\": \"%s\",\n", eventData.eventNotificationType);
//    sprintf(reqJsonStr + strlen(reqJsonStr), "\t\"component\": {\n\t\t\"name\": \"%s\"", eventData.component.name);
//    sprintf(reqJsonStr + strlen(reqJsonStr), ",\n\t\t\"instance\": \"%s\"", eventData.component.instance);
//    sprintf(reqJsonStr + strlen(reqJsonStr), ",\n\t\t\"evse\": {\n\t\t\t\"id\": %d", eventData.component.evse.id);
//    sprintf(reqJsonStr + strlen(reqJsonStr), ",\n\t\t\t\"connectorId\": %d", eventData.component.evse.connectorId);
//    sprintf(reqJsonStr + strlen(reqJsonStr), "\n\t\t}\n\t},\n\t\"variable\": {\n\t\t\"name\": \"%s\"", eventData.variable.name);
//    sprintf(reqJsonStr + strlen(reqJsonStr), ",\n\t\t\"instance\": \"%s\"\n\t}\n}\n}", eventData.variable.instance);
//}

//void NotifyEventRequest(WebSock * wsPack)  {
//
//    uint32_t rmask = 0;
//    HAL_RNG_GenerateRandomNumber(&hrng, &rmask);
//    wsPack->wsopcode = TEXT1;
//    wsPack->maskKey = rmask;
//    wsPack->pmask = MASK_SET;
//    HAL_RNG_GenerateRandomNumber(&hrng, &wsPack->Ocppmsgid);
//    char *reqJsonStr = (char *)wsPack->payload;
//    // -----
//    sprintf(reqJsonStr,"[2,\"%lu\",\"NotifyEvent\",",(unsigned long)wsPack->Ocppmsgid);
//    sprintf(reqJsonStr, "{\"generatedAt\": \"20%02d-%02d-%02dT%02d:%02d:%02d.%04luZ\",",                            // required
//            Date.Year,Date.Month,Date.Date, Time.Hours, Time.Minutes, Time.Seconds, Time.SubSeconds);
//    sprintf(reqJsonStr + strlen(reqJsonStr), "\"tbc\": \"false\",");                                                // optional - default is false
//    sprintf(reqJsonStr + strlen(reqJsonStr), "\"seqNo\": %ld,", seqNo);                                             // required
//    sprintf(reqJsonStr + strlen(reqJsonStr), "\"eventData\": {\"eventId\": %ld,", eventData.eventId);               // required
//    sprintf(reqJsonStr + strlen(reqJsonStr), "\"timestamp\": \"20%02d-%02d-%02dT%02d:%02d:%02d.%04luZ\",",          // required
//            Date.Year,Date.Month,Date.Date, Time.Hours, Time.Minutes, Time.Seconds, Time.SubSeconds);
//    sprintf(reqJsonStr + strlen(reqJsonStr), "\"trigger\": \"%s\",", enum_to_str(EventTriggerEnum, EventTriggerEnumType));      // required
//    sprintf(reqJsonStr + strlen(reqJsonStr), "\"cause\": 0,");                                                      // optional - dummy
//    sprintf(reqJsonStr + strlen(reqJsonStr), "\"actualValue\": \"%s\",", eventData.actualValue);                    // required
//    sprintf(reqJsonStr + strlen(reqJsonStr), "\"techCode\": \"DUMMY\",");                                           // optional - dummy
//    sprintf(reqJsonStr + strlen(reqJsonStr), "\"techInfo\": \"DUMMY\",");                                           // optional - dummy
//    sprintf(reqJsonStr + strlen(reqJsonStr), "\"cleared\": \"\",");                                                 // optional bool - true or false
//    sprintf(reqJsonStr + strlen(reqJsonStr), "\"transactionId\": \"DUMMY\",");                                      // optional - dummy
//    sprintf(reqJsonStr + strlen(reqJsonStr), "\"variableMonitoringId\": 0,");                                       // optional - dummy
//    sprintf(reqJsonStr + strlen(reqJsonStr), "\"eventNotificationType\": \"%s\",", enum_to_str(EventNotificationEnum, EventNotificationEnumType));      // required
//    sprintf(reqJsonStr + strlen(reqJsonStr), "\"component\": {\"name\": \"%s\"", eventData.component.name);         // required
//    sprintf(reqJsonStr + strlen(reqJsonStr), ",\"instance\": \DUMMY\"");                                            // optional - dummy
//    sprintf(reqJsonStr + strlen(reqJsonStr), ",\"evse\": {\"id\": %ld", connectorId);                               // required
//    sprintf(reqJsonStr + strlen(reqJsonStr), ",\"connectorId\": 1");
//    sprintf(reqJsonStr + strlen(reqJsonStr), "}},\"variable\": {\"name\": \"%s\"", eventData.variable.name);        // required
//    sprintf(reqJsonStr + strlen(reqJsonStr), ",\"instance\": \"DUMMY\"}}}]");                                       // optional - dummy
//    // -----
//    wsPack->plength = strlen(reqJsonStr);
//    if(Ocppdebug) {  printf("<--- %s --->\r",reqJsonStr);    }
//    if(QsendToWebSocket(wsPack)) {
//        printf("<--- Notify Event Request Sent --->\r");
//    }
//}
/****************************************************************************************************************************************/
/*************************************************  NotifyMonitoringReportRequest **************************************************************/
/****************************************************************************************************************************************/
/* ########## 1.39.1 NOTIFY MONITORING REPORT REQUEST ########## */
void NotifyMonitoringReportRequest(char* reqJsonStr, int32_t requestId, int8_t tbc, int32_t seqNo, char* generatedAt, MonitoringDataType monitor) {

    /* ----- JSON FORMAT -----
    requestId {int}
    tbc (optional) {int (bool)}
    seqNo {int}
    generatedAt {dateTime}
    monitor (optional): monitor

    ----- EXAMPLE OUTPUT -----
    {"requestId": 0,
    "tbc": "false",
    "seqNo": 1,
    "generatedAt": "2023-12-30T23:59:60Z",
    "monitor": {
            "component": {
                    "name": "SAMPLE",
                    "instance": "SAMPLE",
                    "evse": {
                            "id": 1,
                            "connectorId": 0
                    }
            },
            "variable": {
                    "name": "SAMPLE",
                    "instance": "SAMPLE"
            },
            "variableMonitoring": {
                    "id": 1,
                    "transaction": "false",
                    "value": "0.50",
                    "type": "SAMPLE",
                    "severity": 1
            }
    }
    }
    */

    sprintf(reqJsonStr, "{\"requestId\": %d,\n", requestId);
    sprintf(reqJsonStr + strlen(reqJsonStr), "\"tbc\": \"%s\",\n", tbc ? "true" : "false");
    sprintf(reqJsonStr + strlen(reqJsonStr), "\"seqNo\": %d,\n", seqNo);
    sprintf(reqJsonStr + strlen(reqJsonStr), "\"generatedAt\": \"%s\",\n", generatedAt);
    sprintf(reqJsonStr + strlen(reqJsonStr), "\"monitor\": {\n\t\"component\": {\n\t\t\"name\": \"%s\"", monitor.component.name);
    sprintf(reqJsonStr + strlen(reqJsonStr), ",\n\t\t\"instance\": \"%s\"", monitor.component.instance);
    sprintf(reqJsonStr + strlen(reqJsonStr), ",\n\t\t\"evse\": {\n\t\t\t\"id\": %d", monitor.component.evse.id);
    sprintf(reqJsonStr + strlen(reqJsonStr), ",\n\t\t\t\"connectorId\": %d\n\t\t}\n\t},\n", monitor.component.evse.connectorId);
    sprintf(reqJsonStr + strlen(reqJsonStr), "\t\"variable\": {\n\t\t\"name\": \"%s\"", monitor.variable.name);
    sprintf(reqJsonStr + strlen(reqJsonStr), ",\n\t\t\"instance\": \"%s\"", monitor.variable.instance);
    sprintf(reqJsonStr + strlen(reqJsonStr), "\n\t},\n\t\"variableMonitoring\": {\n\t\t\"id\": %d,\n", monitor.variableMonitoring.id);
    sprintf(reqJsonStr + strlen(reqJsonStr), "\t\t\"transaction\": \"%s\",\n", monitor.variableMonitoring.transaction ? "true" : "false");
    sprintf(reqJsonStr + strlen(reqJsonStr), "\t\t\"value\": \"%.2f\",\n", monitor.variableMonitoring.value);
    sprintf(reqJsonStr + strlen(reqJsonStr), "\t\t\"type\": \"%s\",\n", monitor.variableMonitoring.type);
    sprintf(reqJsonStr + strlen(reqJsonStr), "\t\t\"severity\": %d\n\t}\n}\n}", monitor.variableMonitoring.severity);
}

/****************************************************************************************************************************************/
/*************************************************  NotifyReportRequest **************************************************************/
/****************************************************************************************************************************************/
/* ########## 1.40.1 NOTIFY REPORT REQUEST ########## */
void NotifyReportRequest(char* reqJsonStr, int32_t requestId, char* generatedAt, int8_t tbc, int32_t seqNo, ReportDataType reportData)    {

    /* ----- JSON FORMAT -----
    requestId {int}
    generatedAt {dateTime}
    tbc (optional) {int (bool)}
    seqNo {int}
    reportData (optional): ReportDataType

    ----- EXAMPLE OUTPUT -----
    {"requestId": 1,
    "generatedAt": "2023-07-08T12:34:56Z",
    "tbc": "false",
    "seqNo": 10,
    "reportData": {
            "component": {
                    "name": "SAMPLE",
                    "instance": "SAMPLE",
                    "evse": {
                            "id": 123,
                            "connectorId": 456
                    }
            },
            "variable": {
                    "name": "SAMPLE",
                    "instance": "SAMPLE"
            },
            "variableAttribute": {
                    "type": "Actual",
                    "value": "SAMPLE",
                    "mutability": "ReadOnly",
                    "persistent": "false",
                    "constant": "false"
            },
            "variableCharacteristics": {
                    "unit": "SAMPLE",
                    "dataType": "string",
                    "minLimit": "10.50",
                    "maxLimit": "100.50",
                    "valuesList": "SAMPLE",
                    "supportsMonitoring": "false"
            }
    }
    }
    */

    sprintf(reqJsonStr, "{\"requestId\": %d,\n", requestId);
    sprintf(reqJsonStr + strlen(reqJsonStr), "\"generatedAt\": \"%s\",\n", generatedAt);
    sprintf(reqJsonStr + strlen(reqJsonStr), "\"tbc\": \"%s\",\n", tbc ? "true" : "false");
    sprintf(reqJsonStr + strlen(reqJsonStr), "\"seqNo\": %d,\n", seqNo);
    sprintf(reqJsonStr + strlen(reqJsonStr), "\"reportData\": {\n\t\"component\": {\n\t\t\"name\": \"%s\"", reportData.component.name);
    sprintf(reqJsonStr + strlen(reqJsonStr), ",\n\t\t\"instance\": \"%s\"", reportData.component.instance);
    sprintf(reqJsonStr + strlen(reqJsonStr), ",\n\t\t\"evse\": {\n\t\t\t\"id\": %d", reportData.component.evse.id);
    sprintf(reqJsonStr + strlen(reqJsonStr), ",\n\t\t\t\"connectorId\": %d", reportData.component.evse.connectorId);
    sprintf(reqJsonStr + strlen(reqJsonStr), "\n\t\t}\n\t},\n\t\"variable\": {\n");
    sprintf(reqJsonStr + strlen(reqJsonStr), "\t\t\"name\": \"%s\"", reportData.variable.name);
    sprintf(reqJsonStr + strlen(reqJsonStr), ",\n\t\t\"instance\": \"%s\"", reportData.variable.instance);
    sprintf(reqJsonStr + strlen(reqJsonStr), "\n\t},\n\t\"variableAttribute\": {\n");
    sprintf(reqJsonStr + strlen(reqJsonStr), "\t\t\"type\": \"%s\",\n", reportData.variableAttribute.type);
    sprintf(reqJsonStr + strlen(reqJsonStr), "\t\t\"value\": \"%s\",\n", reportData.variableAttribute.value);
    sprintf(reqJsonStr + strlen(reqJsonStr), "\t\t\"mutability\": \"%s\",\n", reportData.variableAttribute.mutability);
    sprintf(reqJsonStr + strlen(reqJsonStr), "\t\t\"persistent\": \"%s\",\n", reportData.variableAttribute.persistent ? "true" : "false");
    sprintf(reqJsonStr + strlen(reqJsonStr), "\t\t\"constant\": \"%s\"\n", reportData.variableAttribute.constant ? "true" : "false");
    sprintf(reqJsonStr + strlen(reqJsonStr), "\t},\n\t\"variableCharacteristics\": {\n");
    sprintf(reqJsonStr + strlen(reqJsonStr), "\t\t\"unit\": \"%s\",\n", reportData.variableCharacteristics.unit);
    sprintf(reqJsonStr + strlen(reqJsonStr), "\t\t\"dataType\": \"%s\",\n", reportData.variableCharacteristics.dataType);
    sprintf(reqJsonStr + strlen(reqJsonStr), "\t\t\"minLimit\": \"%.2f\",\n", reportData.variableCharacteristics.minLimit);
    sprintf(reqJsonStr + strlen(reqJsonStr), "\t\t\"maxLimit\": \"%.2f\",\n", reportData.variableCharacteristics.maxLimit);
    sprintf(reqJsonStr + strlen(reqJsonStr), "\t\t\"valuesList\": \"%s\",\n", reportData.variableCharacteristics.valuesList);
    sprintf(reqJsonStr + strlen(reqJsonStr), "\t\t\"supportsMonitoring\": \"%s\"\n", reportData.variableCharacteristics.supportsMonitoring ? "true" : "false");
    sprintf(reqJsonStr + strlen(reqJsonStr), "\t}\n}\n}");
}

/****************************************************************************************************************************************/
/*************************************************  PublishFirmwareStatusNotificationRequest **************************************************************/
/****************************************************************************************************************************************/
/* ########## 1.42.1 PUBLISH FIRMWARE STATUS NOTIFICATION REQUEST ########## */
void PublishFirmwareStatusNotificationRequest(char* reqJsonStr, PublishFirmwareStatusEnumType status, char* location, int32_t requestId)  {

    /* ----- JSON FORMAT -----
    status - PublishFirmwareStatusEnumType
    location (optional)
    requestId (optional) {int}

    ----- EXAMPLE OUTPUT -----
    {"status": "Idle",
    "location": "SAMPLE",
    "requestId": 1
    }
    */

    sprintf(reqJsonStr, "{\"status\": \"%s\",\n", enum_to_str(PublishFirmwareStatusEnum, status));
    sprintf(reqJsonStr + strlen(reqJsonStr), "\"location\": \"%s\",\n", location);
    sprintf(reqJsonStr + strlen(reqJsonStr), "\"requestId\": %d\n}", requestId);
}

/****************************************************************************************************************************************/
/*************************************************  ReportChargingProfilesRequest **************************************************************/
/****************************************************************************************************************************************/
/* ########## 1.43.1 REPORT CHARGING PROFILES REQUEST ########## */
void ReportChargingProfilesRequest(char* reqJsonStr, int32_t requestId, ChargingLimitSourceEnumType chargingLimitSource, int8_t tbc, int32_t evseId,
                                    ChargingProfileType chargingProfile)    {

    /* ----- JSON FORMAT -----
    requestId {int}
    chargingLimitSource - ChargingLimitSourceEnumType
    tbc (optional) {int (bool)}
    evseId {int}
    chargingProfile: ChargingProfileType

    ----- EXAMPLE OUTPUT -----
    {"requestId": 1,
    "chargingLimitSource": "EMS",
    "tbc": "false",
    "evseId": 1,
    "chargingProfile": {
            "id": 1,
            "stackLevel": 1,
            "chargingProfilePurpose": "TxProfile",
            "chargingProfileKind": "Relative",
            "recurrencyKind": "Weekly",
            "validFrom": "2024-07-08T12:34:56Z",
            "validTo": "2024-08-08T12:34:56Z",
            "transactionId": "SAMPLE",
            "chargingSchedule": {
                    "id": 1,
                    "startSchedule": "2024-07-08T12:00:00Z",
                    "duration": 10,
                    "chargingRateUnit": "W",
                    "minChargingRate": "0.50",
                    "chargingSchedulePeriod": {
                            "startPeriod": 0,
                            "limit": "5.50",
                            "numPhases": 1,
                            "phaseToUse": 1
                    },
                    "salesTariff": {
                            "id": 1,
                            "salesTariffDescription": "SAMPLE",
                            "numEPriceLevels": 1,
                            "salesTariffEntry": {
                                    "ePriceLevel": 1,
                                    "relativeTimeInterval": {
                                            "start": 0,
                                            "duration": 1
                                    },
                                    "consumptionCost": {
                                            "startValue": "0.15",
                                            "cost": {
                                                    "costKind": "CarbonDioxideEmission",
                                                    "amount": 1,
                                                    "amountMultiplier": 1
                                            }
                                    }
                            }
                    }
            }
    }}
    */

    sprintf(reqJsonStr, "{\"requestId\": %d,\n", requestId);
    sprintf(reqJsonStr + strlen(reqJsonStr), "\"chargingLimitSource\": \"%s\",\n", enum_to_str(ChargingLimitSourceEnum, chargingLimitSource));
    sprintf(reqJsonStr + strlen(reqJsonStr), "\"tbc\": \"%s\",\n", tbc ? "true" : "false");
    sprintf(reqJsonStr + strlen(reqJsonStr), "\"evseId\": %d,\n", evseId);
    sprintf(reqJsonStr + strlen(reqJsonStr), "\"chargingProfile\": {\n");
    sprintf(reqJsonStr + strlen(reqJsonStr), "\t\"id\": %d,\n", chargingProfile.id);
    sprintf(reqJsonStr + strlen(reqJsonStr), "\t\"stackLevel\": %d,\n", chargingProfile.stackLevel);
    sprintf(reqJsonStr + strlen(reqJsonStr), "\t\"chargingProfilePurpose\": \"%s\",\n", chargingProfile.chargingProfilePurpose);
    sprintf(reqJsonStr + strlen(reqJsonStr), "\t\"chargingProfileKind\": \"%s\",\n", chargingProfile.chargingProfileKind);
    sprintf(reqJsonStr + strlen(reqJsonStr), "\t\"recurrencyKind\": \"%s\",\n", chargingProfile.recurrencyKind);
    sprintf(reqJsonStr + strlen(reqJsonStr), "\t\"validFrom\": \"%s\",\n", chargingProfile.validFrom);
    sprintf(reqJsonStr + strlen(reqJsonStr), "\t\"validTo\": \"%s\",\n", chargingProfile.validTo);
    sprintf(reqJsonStr + strlen(reqJsonStr), "\t\"transactionId\": \"%s\",\n", chargingProfile.transactionId);
    sprintf(reqJsonStr + strlen(reqJsonStr), "\t\"chargingSchedule\": {\n");
    sprintf(reqJsonStr + strlen(reqJsonStr), "\t\t\"id\": %d,\n", chargingProfile.chargingSchedule.id);
    sprintf(reqJsonStr + strlen(reqJsonStr), "\t\t\"startSchedule\": \"%s\",\n", chargingProfile.chargingSchedule.startSchedule);
    sprintf(reqJsonStr + strlen(reqJsonStr), "\t\t\"duration\": %d,\n", chargingProfile.chargingSchedule.duration);
    sprintf(reqJsonStr + strlen(reqJsonStr), "\t\t\"chargingRateUnit\": \"%s\",\n", chargingProfile.chargingSchedule.chargingRateUnit);
    sprintf(reqJsonStr + strlen(reqJsonStr), "\t\t\"minChargingRate\": \"%.2f\",\n", chargingProfile.chargingSchedule.minChargingRate);
    sprintf(reqJsonStr + strlen(reqJsonStr), "\t\t\"chargingSchedulePeriod\": {\n");
    sprintf(reqJsonStr + strlen(reqJsonStr), "\t\t\t\"startPeriod\": %d,\n", chargingProfile.chargingSchedule.chargingSchedulePeriod.startPeriod);
    sprintf(reqJsonStr + strlen(reqJsonStr), "\t\t\t\"limit\": \"%.2f\"", chargingProfile.chargingSchedule.chargingSchedulePeriod.limit);
    sprintf(reqJsonStr + strlen(reqJsonStr), ",\n\t\t\t\"numPhases\": %d", chargingProfile.chargingSchedule.chargingSchedulePeriod.numberPhases);
    sprintf(reqJsonStr + strlen(reqJsonStr), ",\n\t\t\t\"phaseToUse\": %d", chargingProfile.chargingSchedule.chargingSchedulePeriod.phaseToUse);
    sprintf(reqJsonStr + strlen(reqJsonStr), "\n\t\t}");
    sprintf(reqJsonStr + strlen(reqJsonStr), ",\n\t\t\"salesTariff\": {\n");
    sprintf(reqJsonStr + strlen(reqJsonStr), "\t\t\t\"id\": %d,\n", chargingProfile.chargingSchedule.salesTariff.id);
    sprintf(reqJsonStr + strlen(reqJsonStr), "\t\t\t\"salesTariffDescription\": \"%s\",\n", chargingProfile.chargingSchedule.salesTariff.salesTariffDescription);
    sprintf(reqJsonStr + strlen(reqJsonStr), "\t\t\t\"numEPriceLevels\": %d,\n", chargingProfile.chargingSchedule.salesTariff.numEPriceLevels);
    sprintf(reqJsonStr + strlen(reqJsonStr), "\t\t\t\"salesTariffEntry\": {\n");
    sprintf(reqJsonStr + strlen(reqJsonStr), "\t\t\t\t\"ePriceLevel\": %d,\n", chargingProfile.chargingSchedule.salesTariff.salesTariffEntry.ePriceLevel);
    sprintf(reqJsonStr + strlen(reqJsonStr), "\t\t\t\t\"relativeTimeInterval\": {\n");
    sprintf(reqJsonStr + strlen(reqJsonStr), "\t\t\t\t\t\"start\": %d,\n", chargingProfile.chargingSchedule.salesTariff.salesTariffEntry.relativeTimeInterval.start);
    sprintf(reqJsonStr + strlen(reqJsonStr), "\t\t\t\t\t\"duration\": %d\n", chargingProfile.chargingSchedule.salesTariff.salesTariffEntry.relativeTimeInterval.duration);
    sprintf(reqJsonStr + strlen(reqJsonStr), "\t\t\t\t}");
    sprintf(reqJsonStr + strlen(reqJsonStr), ",\n\t\t\t\t\"consumptionCost\": {\n");
    sprintf(reqJsonStr + strlen(reqJsonStr), "\t\t\t\t\t\"startValue\": \"%.2f\",\n", chargingProfile.chargingSchedule.salesTariff.salesTariffEntry.consumptionCost.startValue);
    sprintf(reqJsonStr + strlen(reqJsonStr), "\t\t\t\t\t\"cost\": {\n");
    sprintf(reqJsonStr + strlen(reqJsonStr), "\t\t\t\t\t\t\"costKind\": \"%s\",\n", chargingProfile.chargingSchedule.salesTariff.salesTariffEntry.consumptionCost.cost.costKind);
    sprintf(reqJsonStr + strlen(reqJsonStr), "\t\t\t\t\t\t\"amount\": %d", chargingProfile.chargingSchedule.salesTariff.salesTariffEntry.consumptionCost.cost.amount);
    sprintf(reqJsonStr + strlen(reqJsonStr), ",\n\t\t\t\t\t\t\"amountMultiplier\": %d", chargingProfile.chargingSchedule.salesTariff.salesTariffEntry.consumptionCost.cost.amountMultiplier);
    sprintf(reqJsonStr + strlen(reqJsonStr), "\n\t\t\t\t\t}");
    sprintf(reqJsonStr + strlen(reqJsonStr), "\n\t\t\t\t}");
    sprintf(reqJsonStr + strlen(reqJsonStr), "\n\t\t\t}");
    sprintf(reqJsonStr + strlen(reqJsonStr), "\n\t\t}");
    sprintf(reqJsonStr + strlen(reqJsonStr), "\n\t}");
    sprintf(reqJsonStr + strlen(reqJsonStr), "\n}");
    sprintf(reqJsonStr + strlen(reqJsonStr), "}");
}

/* ########## 1.49.1 SECURITY EVENT NOTIFICATION REQUEST ########## */
void SecurityEventNotificationRequest(char* reqJsonStr, char* type, char* timestamp, char* techInfo)	{

	/* ----- JSON FORMAT -----
    type
	timestamp {dateTime}
	techInfo (optional)

    ----- EXAMPLE OUTPUT -----
    {"type": "SAMPLE",
	"timestamp": "2024-07-08T12:34:56Z",
	"techInfo": "SAMPLE"
	}
    */

    sprintf(reqJsonStr, "{\"type\": \"%s\",\n", type);
    sprintf(reqJsonStr + strlen(reqJsonStr), "\"timestamp\": \"%s\",\n", timestamp);
	sprintf(reqJsonStr + strlen(reqJsonStr), "\"techInfo\": \"%s\"\n}", techInfo);
}

/* ########## 1.58.1 SIGN CERTIFICATE REQUEST ########## */
void SignCertificateRequest(char* reqJsonStr, char* csr, CertificateSigningUseEnumType certificateType)   {

    /* ----- JSON FORMAT -----
    csr
    certificateType (optional) - CertificateSigningUseEnumType

    ----- EXAMPLE OUTPUT -----
    {"csr": "SAMPLE",
    "certificateType": "V2GCertificate"
    }
    */

    sprintf(reqJsonStr, "{\"csr\": \"%s\",\n", csr);
    sprintf(reqJsonStr + strlen(reqJsonStr), "\"certificateType\": \"%s\"\n}", enum_to_str(CertificateSigningUseEnum, certificateType));
}

/* ########## 1.59.1 STATUS NOTIFICATION REQUEST ########## */
void StatusNotificationRequest(char* reqJsonStr, char* timestamp, ConnectorStatusEnumType connectorStatus, int32_t evseId, int32_t connectorId)   {

    /* ----- JSON FORMAT -----
    timestamp {dateTime}
    connectorStatus - ConnectorStatusEnumType
    evseId {int}
    connectorId {int}

    ----- EXAMPLE OUTPUT -----
    {"timestamp": "2023-12-31T15:59:60.52+05:30",
    "connectorStatus": "Available",
    "evseId": 1,
    "connectorId": 2
    }
    */

    sprintf(reqJsonStr, "{\"timestamp\": \"%s\",\n", timestamp);
    sprintf(reqJsonStr + strlen(reqJsonStr), "\"connectorStatus\": \"%s\",\n", enum_to_str(ConnectorStatusEnum, connectorStatus));
    sprintf(reqJsonStr + strlen(reqJsonStr), "\"evseId\": %d,\n", evseId);
    sprintf(reqJsonStr + strlen(reqJsonStr), "\"connectorId\": %d\n}", connectorId);
}

/* ########## 1.60.1 TRANSACTION EVENT REQUEST ########## */
void TransactionEventRequest(char* reqJsonStr, TransactionEventEnumType eventType, char* timestamp, TriggerReasonEnumType triggerReason, int32_t seqNo, int8_t offline,
                            int32_t numberOfPhasesUsed, int32_t cableMaxCurrent, int32_t reservationId, TransactionType transactionInfo, IdTokenType idToken,
                            EVSEType evse, MeterValueType meterValue) {

    /* ----- JSON FORMAT -----
    eventType - TransactionEventEnumType
    timestamp {dateTime}
    triggerReason - TriggerReasonEnumType
    seqNo {int}
    offline (optional) {int (bool)}
    numberOfPhasesUsed (optional) {int}
    cableMaxCurrent (optional) {int}
    reservationId (optional) {int}
    transactionInfo: TransactionType
    idToken (optional): IdTokenType
    evse (optional): EVSEType
    meterValue: MeterValueType

    ----- EXAMPLE OUTPUT -----
    {
            "eventType": "Started",
            "timestamp": "2023-07-07T10:00:00Z",
            "triggerReason": "Authorized",
            "seqNo": 1,
            "offline": "false",
            "numberOfPhasesUsed": 2,
            "cableMaxCurrent": 2,
            "reservationId": 1,
            "transactionInfo": {
                    "transactionId": "SAMPLE",
                    "chargingState": "Charging",
                    "timeSpentCharging": 1,
                    "stoppedReason": "EVDisconnected",
                    "remoteStartId": 1
            },
            "idToken": {
                    "idToken": "SAMPLE",
                    "type": "Central",
                    "additionalInfo": {
                            "additionalIdToken": "SAMPLE",
                            "type": "eMAID"
                    }
            },
            "evse": {
                    "id": 1,
                    "connectorId": 1
            },
            "meterValue": {
                    "timestamp": "2023-07-07T10:10:00Z",
                    "sampledValue": {
                            "value": 5.500000,
                            "context": "Sample.Periodic",
                            "measurand": "Energy.Active.Import.Register",
                            "phase": "L1",
                            "location": "Outlet",
                            "signedMeterValue": {
                                    "signedMeterData": "SAMPLE",
                                    "signingMethod": "SAMPLE",
                                    "encodingMethod": "SAMPLE",
                                    "publicKey": "SAMPLE"
                            },
                            "unitOfMeasure": {
                                    "unit": "Wh",
                                    "multiplier": 1
                            }
                    }
            }
    }
    */

    sprintf(reqJsonStr, "{\n\t\"eventType\": \"%s\",\n", enum_to_str(TransactionEventEnum, eventType));
    sprintf(reqJsonStr + strlen(reqJsonStr), "\t\"timestamp\": \"%s\",\n", timestamp);
    sprintf(reqJsonStr + strlen(reqJsonStr), "\t\"triggerReason\": \"%s\",\n", enum_to_str(TriggerReasonEnum, triggerReason));
    sprintf(reqJsonStr + strlen(reqJsonStr), "\t\"seqNo\": %ld,\n", seqNo);
    sprintf(reqJsonStr + strlen(reqJsonStr), "\t\"offline\": \"%s\",\n", offline ? "true" : "false");
    sprintf(reqJsonStr + strlen(reqJsonStr), "\t\"numberOfPhasesUsed\": %ld,\n", numberOfPhasesUsed);
    sprintf(reqJsonStr + strlen(reqJsonStr), "\t\"cableMaxCurrent\": %ld,\n", cableMaxCurrent);
    sprintf(reqJsonStr + strlen(reqJsonStr), "\t\"reservationId\": %ld,\n", reservationId);
    sprintf(reqJsonStr + strlen(reqJsonStr), "\t\"transactionInfo\": {\n");
    sprintf(reqJsonStr + strlen(reqJsonStr), "\t\t\"transactionId\": \"%s\",\n", transactionInfo.transactionId);
    sprintf(reqJsonStr + strlen(reqJsonStr), "\t\t\"chargingState\": \"%s\",\n", transactionInfo.chargingState);
    sprintf(reqJsonStr + strlen(reqJsonStr), "\t\t\"timeSpentCharging\": %ld,\n", transactionInfo.timeSpentCharging);
    sprintf(reqJsonStr + strlen(reqJsonStr), "\t\t\"stoppedReason\": \"%s\",\n", transactionInfo.stoppedReason);
    sprintf(reqJsonStr + strlen(reqJsonStr), "\t\t\"remoteStartId\": %ld\n", transactionInfo.remoteStartId);
    sprintf(reqJsonStr + strlen(reqJsonStr), "\t},\n");
    sprintf(reqJsonStr + strlen(reqJsonStr), "\t\"idToken\": {\n");
    sprintf(reqJsonStr + strlen(reqJsonStr), "\t\t\"idToken\": \"%s\",\n", idToken.idToken);
    sprintf(reqJsonStr + strlen(reqJsonStr), "\t\t\"type\": \"%s\",\n", idToken.type);
    sprintf(reqJsonStr + strlen(reqJsonStr), "\t\t\"additionalInfo\": {\n");
    sprintf(reqJsonStr + strlen(reqJsonStr), "\t\t\t\"additionalIdToken\": \"%s\",\n", idToken.additionalInfo.additionalIdToken);
    sprintf(reqJsonStr + strlen(reqJsonStr), "\t\t\t\"type\": \"%s\"\n", idToken.additionalInfo.type);
    sprintf(reqJsonStr + strlen(reqJsonStr), "\t\t}\n");
    sprintf(reqJsonStr + strlen(reqJsonStr), "\t},\n");
    sprintf(reqJsonStr + strlen(reqJsonStr), "\t\"evse\": {\n");
    sprintf(reqJsonStr + strlen(reqJsonStr), "\t\t\"id\": %ld,\n", evse.id);
    sprintf(reqJsonStr + strlen(reqJsonStr), "\t\t\"connectorId\": %d\n", evse.connectorId);
    sprintf(reqJsonStr + strlen(reqJsonStr), "\t},\n");
    sprintf(reqJsonStr + strlen(reqJsonStr), "\t\"meterValue\": {\n");
    sprintf(reqJsonStr + strlen(reqJsonStr), "\t\t\"timestamp\": \"%s\",\n", meterValue.timestamp);
    sprintf(reqJsonStr + strlen(reqJsonStr), "\t\t\"sampledValue\": {\n");
    sprintf(reqJsonStr + strlen(reqJsonStr), "\t\t\t\"value\": %f,\n", meterValue.sampledValue.value);
    sprintf(reqJsonStr + strlen(reqJsonStr), "\t\t\t\"context\": \"%s\",\n", meterValue.sampledValue.context);
    sprintf(reqJsonStr + strlen(reqJsonStr), "\t\t\t\"measurand\": \"%s\",\n", meterValue.sampledValue.measurand);
    sprintf(reqJsonStr + strlen(reqJsonStr), "\t\t\t\"phase\": \"%s\",\n", meterValue.sampledValue.phase);
    sprintf(reqJsonStr + strlen(reqJsonStr), "\t\t\t\"location\": \"%s\",\n", meterValue.sampledValue.location);
    sprintf(reqJsonStr + strlen(reqJsonStr), "\t\t\t\"signedMeterValue\": {\n");
    sprintf(reqJsonStr + strlen(reqJsonStr), "\t\t\t\t\"signedMeterData\": \"%s\",\n", meterValue.sampledValue.signedMeterValue.signedMeterData);
    sprintf(reqJsonStr + strlen(reqJsonStr), "\t\t\t\t\"signingMethod\": \"%s\",\n", meterValue.sampledValue.signedMeterValue.signingMethod);
    sprintf(reqJsonStr + strlen(reqJsonStr), "\t\t\t\t\"encodingMethod\": \"%s\",\n", meterValue.sampledValue.signedMeterValue.encodingMethod);
    sprintf(reqJsonStr + strlen(reqJsonStr), "\t\t\t\t\"publicKey\": \"%s\"\n", meterValue.sampledValue.signedMeterValue.publicKey);
    sprintf(reqJsonStr + strlen(reqJsonStr), "\t\t\t},\n");
    sprintf(reqJsonStr + strlen(reqJsonStr), "\t\t\t\"unitOfMeasure\": {\n");
    sprintf(reqJsonStr + strlen(reqJsonStr), "\t\t\t\t\"unit\": \"%s\",\n", meterValue.sampledValue.unitOfMeasure.unit);
    sprintf(reqJsonStr + strlen(reqJsonStr), "\t\t\t\t\"multiplier\": %ld\n", meterValue.sampledValue.unitOfMeasure.multiplier);
    sprintf(reqJsonStr + strlen(reqJsonStr), "\t\t\t}\n");
    sprintf(reqJsonStr + strlen(reqJsonStr), "\t\t}\n");
    sprintf(reqJsonStr + strlen(reqJsonStr), "\t}\n");
    sprintf(reqJsonStr + strlen(reqJsonStr), "}");
}

//------------------------------------------------------------------------------------------------------------------------------------//
//------------------------------------------------------------------------------------------------------------------------------------//
//void StartTransaction(OcppSession *ocs,ChrgState *chst, WebSock * wsPack)
//{
//	uint32_t rmask = 0; HAL_RNG_GenerateRandomNumber(&hrng, &rmask);
//	wsPack->wsopcode = TEXT1;
//	wsPack->maskKey = rmask;
//	wsPack->pmask = MASK_SET;
//	char *jsonstr = (char *)wsPack->payload;
//	HAL_RNG_GenerateRandomNumber(&hrng, &wsPack->Ocppmsgid);
//	RTC_DateTypeDef Date; RTC_TimeTypeDef Time;
//	HAL_RTC_GetTime(&hrtc, &Time, RTC_FORMAT_BIN);
//	HAL_RTC_GetDate(&hrtc, &Date, RTC_FORMAT_BIN);
//
//	if (ocs->LocalRfid[0] == 0)
//	{
//		if(chst->connectorid == 1) { sprintf(ocs->LocalRfid,"%lX",Idtag_list[0]);}
//		else { sprintf(ocs->LocalRfid,"%lX",Idtag_list[1]); }
//	}
//
//	switch(wsPack->OcppPrt)
//	{
//	case Ocpp16:
//		sprintf(jsonstr,"[2,\"%lu\",\"StartTransaction\",{",(unsigned long)wsPack->Ocppmsgid);
//		sprintf(jsonstr+strlen(jsonstr),"\"connectorId\":%u,",chst->connectorid);
//		sprintf(jsonstr+strlen(jsonstr),"\"idTag\":\"%s\",",ocs->LocalRfid);
//		sprintf(jsonstr+strlen(jsonstr),"\"meterStart\":%lu,",(uint32_t)chst->meterdata);
//		sprintf(jsonstr+strlen(jsonstr),"\"timestamp\":\"20%02d-%02d-%02dT%02d:%02d:%02d.%04luZ\"",
//						Date.Year,Date.Month,Date.Date, Time.Hours, Time.Minutes, Time.Seconds, Time.SubSeconds);
//		sprintf(jsonstr+strlen(jsonstr),"}]");
//		break;
//	case Ocpp201:
//		sprintf(jsonstr,"[2,\"%lu\",\"TransactionEvent\",{",(unsigned long)wsPack->Ocppmsgid);
//		sprintf(jsonstr+strlen(jsonstr), "\"eventType\":\"Started\",");
//		sprintf(jsonstr+strlen(jsonstr), "\"timestamp\":\"20%02d-%02d-%02dT%02d:%02d:%02d.%04luZ\",",                    // required
//				Date.Year,Date.Month,Date.Date, Time.Hours, Time.Minutes, Time.Seconds, Time.SubSeconds);
//		sprintf(jsonstr+strlen(jsonstr), "\"triggerReason\":\"%s\",", enum_to_str(TriggerReasonEnum, TRIG_RSN_Authorized));    // todo required - fixing authorized as of now
//		sprintf(jsonstr+strlen(jsonstr), "\"seqNo\":%d,", 0);                                                        // required - putting to 0 as of now
//		sprintf(jsonstr+strlen(jsonstr), "\"offline\":\"false\",");          // setting to false
//		// sprintf(jsonstr+strlen(jsonstr), "\"numberOfPhasesUsed\":1,");       // optional
//		// sprintf(jsonstr+strlen(jsonstr), "\"cableMaxCurrent\":80,");         // optional
//		// sprintf(jsonstr+strlen(jsonstr), "\"reservationId\":1234,");         // optional
//		sprintf(jsonstr+strlen(jsonstr), "\"transactionInfo\":{");
//		sprintf(jsonstr+strlen(jsonstr), "\"transactionId\":\"%s%02d%02d%02d%02d%02d%02d%04lu%ld\",",
//		ChrgConfig.ChargePointID,Date.Year,Date.Month,Date.Date,Time.Hours,Time.Minutes,Time.Seconds,Time.SubSeconds,chst->connectori);                    // todo // required
//		// sprintf(jsonstr+strlen(jsonstr), "\"chargingState\":\"%s\",",enum_to_str(ChargingStateEnum, ChargingStateEnumType));		// optional
//		// sprintf(jsonstr+strlen(jsonstr), "\"timeSpentCharging\":0,");
//		// sprintf(jsonstr+strlen(jsonstr), "\"stoppedReason\":\"DUMMY\",");
//		// sprintf(jsonstr+strlen(jsonstr), "\"remoteStartId\":0},");
//		sprintf(jsonstr+strlen(jsonstr), "\"idToken\":{");
//		sprintf(jsonstr+strlen(jsonstr), "\"idToken\":\"%s\",", ocs->LocalRfid);                                        // required
//		sprintf(jsonstr+strlen(jsonstr), "\"type\":\"ISO14443\",");                                              // required - hard coding right now
//		// sprintf(jsonstr+strlen(jsonstr), "\"additionalInfo\":{");
//		// sprintf(jsonstr+strlen(jsonstr), "\"additionalIdToken\":\"DUMMY\",");
//		//sprintf(jsonstr+strlen(jsonstr), "\"type\":\"DUMMY\"}},");
//		sprintf(jsonstr+strlen(jsonstr), "\"},evse\":{");
//		sprintf(jsonstr+strlen(jsonstr), "\"id\":%ld,",chst->connectorid);                                                    // required
//		sprintf(jsonstr+strlen(jsonstr), "\"connectorId\":1},");
//		sprintf(jsonstr+strlen(jsonstr), "\"meterValue\":[{");
//		sprintf(jsonstr+strlen(jsonstr), "\"timestamp\":\"20%02d-%02d-%02dT%02d:%02d:%02d.%04luZ\",",                    // required
//				Date.Year,Date.Month,Date.Date, Time.Hours, Time.Minutes, Time.Seconds, Time.SubSeconds);
//		sprintf(jsonstr+strlen(jsonstr), "\"sampledValue\":{");                                                          // required
//		sprintf(jsonstr+strlen(jsonstr), "\"value\":%lf,",(uint32_t)chst->meterdata);                                    // required
//		// sprintf(jsonstr+strlen(jsonstr), "\"context\":\"DUMMY\",");
//		// sprintf(jsonstr+strlen(jsonstr), "\"measurand\":\"DUMMY\",");
//		// sprintf(jsonstr+strlen(jsonstr), "\"phase\":\"DUMMY\",");
//		// sprintf(jsonstr+strlen(jsonstr), "\"location\":\"DUMMY\",");
//		// sprintf(jsonstr+strlen(jsonstr), "\"signedMeterValue\":{");
//		// sprintf(jsonstr+strlen(jsonstr), "\"signedMeterData\":\"DUMMY\",");
//		// sprintf(jsonstr+strlen(jsonstr), "\"signingMethod\":\"DUMMY\",");
//		// sprintf(jsonstr+strlen(jsonstr), "\"encodingMethod\":\"DUMMY\",");
//		// sprintf(jsonstr+strlen(jsonstr), "\"publicKey\":\"DUMMY\"},");
//		sprintf(jsonstr+strlen(jsonstr), "\"unitOfMeasure\":{");
//		sprintf(jsonstr+strlen(jsonstr), "\"unit\":\"Wh\",");                                                            // preset
//		sprintf(jsonstr+strlen(jsonstr), "\"multiplier\":1}}}]}]");                                                      // dummy
//		break;
//	default:
//		printf("ERROR - Start Transaction Wrong OCPP Protocol Version Selected\n");
//
//	}
//	/*---------------------------------------------------------------------------------------------------------*/
//	wsPack->plength = strlen(jsonstr); if(Ocppdebug){ printf("<--- %s --->\r\n",jsonstr); }
//	/*---------------------------------------------------------------------------------------------------------*/
//	if(QsendToWebSocket(wsPack)){ printf("<--- Connector %d Start Transaction Sent --->\r\n",chst->connectorid); UpdateLogInSDCard((char *)jsonstr); }
//	/*---------------------------------------------------------------------------------------------------------*/
//}
//------------------------------------------------------------------------------------------------------------------------------------
//
//StartTransaction: (TransactionEventRequest)
//
//    sprintf(jsonstr + strlen(jsonstr), "{\"eventType\": \"Started\",");
//	sprintf(jsonstr + strlen(jsonstr), "\"timestamp\": \"20%02d-%02d-%02dT%02d:%02d:%02d.%04luZ\",",                    // required
//			Date.Year,Date.Month,Date.Date, Time.Hours, Time.Minutes, Time.Seconds, Time.SubSeconds);
//  sprintf(jsonstr + strlen(jsonstr), "\"triggerReason\": \"%s\",", enum_to_str(TriggerReasonEnum, TriggerReasonEnumType));    // required
//	sprintf(jsonstr + strlen(jsonstr), "\"seqNo\": %d,", seqNo);                                                        // required
//	sprintf(jsonstr + strlen(jsonstr), "\"offline\": \"false\",");          // setting to false
//	sprintf(jsonstr + strlen(jsonstr), "\"numberOfPhasesUsed\": 1,");       // dummy
//	sprintf(jsonstr + strlen(jsonstr), "\"cableMaxCurrent\": 80,");         // dummy
//	sprintf(jsonstr + strlen(jsonstr), "\"reservationId\": 1234,");         // dummy
//	sprintf(jsonstr + strlen(jsonstr), "\"transactionInfo\": {");                                                       // required
//	sprintf(jsonstr + strlen(jsonstr), "\"transactionId\": \"%s\",", transactionInfo.transactionId);                    // required
//	sprintf(jsonstr + strlen(jsonstr), "\"chargingState\": \"DUMMY\",");
//	sprintf(jsonstr + strlen(jsonstr), "\"timeSpentCharging\": 0,");
//	sprintf(jsonstr + strlen(jsonstr), "\"stoppedReason\": \"DUMMY\",");
//	sprintf(jsonstr + strlen(jsonstr), "\"remoteStartId\": 0},");
//	sprintf(jsonstr + strlen(jsonstr), "\"idToken\": {");
//	sprintf(jsonstr + strlen(jsonstr), "\"idToken\": \"%s\",", idToken.idToken);                                        // required
//	sprintf(jsonstr + strlen(jsonstr), "\"type\": \"%s\",", idToken.type);                                              // required
//	sprintf(jsonstr + strlen(jsonstr), "\"additionalInfo\": {");
//	sprintf(jsonstr + strlen(jsonstr), "\"additionalIdToken\": \"DUMMY\",");
//	sprintf(jsonstr + strlen(jsonstr), "\"type\": \"DUMMY\"}},");
//	sprintf(jsonstr + strlen(jsonstr), "\"evse\": {");
//	sprintf(jsonstr + strlen(jsonstr), "\"id\": %ld, connectorId)");                                                    // required
//	sprintf(jsonstr + strlen(jsonstr), "\"connectorId\": 1},");
//	sprintf(jsonstr + strlen(jsonstr), "\"meterValue\": {");
//	sprintf(jsonstr + strlen(jsonstr), "\"timestamp\": \"20%02d-%02d-%02dT%02d:%02d:%02d.%04luZ\",",                    // required
//			Date.Year,Date.Month,Date.Date, Time.Hours, Time.Minutes, Time.Seconds, Time.SubSeconds);
//	sprintf(jsonstr + strlen(jsonstr), "\"sampledValue\": {");                                                          // required
//	sprintf(jsonstr + strlen(jsonstr), "\"value\": %lf, value");                                                        // required
//	sprintf(jsonstr + strlen(jsonstr), "\"context\": \"DUMMY\",");
//	sprintf(jsonstr + strlen(jsonstr), "\"measurand\": \"DUMMY\",");
//	sprintf(jsonstr + strlen(jsonstr), "\"phase\": \"DUMMY\",");
//	sprintf(jsonstr + strlen(jsonstr), "\"location\": \"DUMMY\",");
//	sprintf(jsonstr + strlen(jsonstr), "\"signedMeterValue\": {");
//	sprintf(jsonstr + strlen(jsonstr), "\"signedMeterData\": \"DUMMY\",");
//	sprintf(jsonstr + strlen(jsonstr), "\"signingMethod\": \"DUMMY\",");
//	sprintf(jsonstr + strlen(jsonstr), "\"encodingMethod\": \"DUMMY\",");
//	sprintf(jsonstr + strlen(jsonstr), "\"publicKey\": \"DUMMY\"},");
//	sprintf(jsonstr + strlen(jsonstr), "\"unitOfMeasure\": {");
//	sprintf(jsonstr + strlen(jsonstr), "\"unit\": \"Wh\",");                                                            // preset
//	sprintf(jsonstr + strlen(jsonstr), "\"multiplier\": 1}}}}");                                                        // dummy
