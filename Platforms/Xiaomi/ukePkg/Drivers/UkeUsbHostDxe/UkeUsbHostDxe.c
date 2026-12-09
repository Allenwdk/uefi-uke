// SPDX-License-Identifier: BSD-2-Clause-Patent
/** @file
  Rev49 Clean-Room USB Type-C Host Physical Bring-up & Pogo Power DXE for Xiaomi Pad 7 (SM7675 / uke).

  1. Enables Nanosic Pogo PMIC rails via Qualcomm CmdDb + Rpmh (ldob22=3300mV, ldob23=1800mV)
     and publishes volatile runtime variable "UkePogoPower" (Gate D preserved 100%).
  2. Enables USB PHY & eUSB2 Repeater PMIC rails via CmdDb + Rpmh from uke-cliffs7-board.dts:
     - ldob2 (880mV), ldob4 (1200mV), ldob7 (1800mV), ldob17 (3075mV), ldob3 (880mV).
  3. Configures apps_smmu@15000000 SID 0x40 Stage-1-off bypass (bank = numCb - 1) for DWC3/xHCI DMA.
  4. Configures PM7550BA eusb2-repeater@fd00 (SPMI v7 EE 0, PPID 0x7FD) into Host mode with Pad 7 DTS
     host tuning sequence (0x50..0x5B) and Host force bits (0xE8/0xED bit 6 = 0x40).
  5. Ensures TCSR USB2/USB3 clock ref enables (0x01FF1118 / 0x01FF1108) and TLMM GPIO 122 (usb0_phy_ps).
  6. Initializes QMP USB3 Combo PHY (ssphy@0x088E8000) with Pad 7 DTS qcom,qmp-phy-init-seq if PHYSTATUS!=0.
  7. Enforces DWC3/xHCI Host mode across UsbConfigDxe / ReadyToBoot / ExitBootServices and publishes
     volatile runtime variable "UkeUsbTelemetry" for Windows diagnostics.
**/

#include <Uefi.h>
#include <Guid/EventGroup.h>
#include <Library/BaseLib.h>
#include <Library/DebugLib.h>
#include <Library/IoLib.h>
#include <Library/TimerLib.h>
#include <Library/UefiBootServicesTableLib.h>
#include <Library/UefiDriverEntryPoint.h>
#include <Library/UefiRuntimeServicesTableLib.h>
#include <Protocol/EFIClock.h>
#include <Protocol/BlockIo.h>
#include <Protocol/SimpleFileSystem.h>

/* --- DWC3 / xHCI --- */
#define DWC3_BASE_ADDR               0x0A600000U
#define XHCI_USBCMD_ADDR             (DWC3_BASE_ADDR + 0x0020U)
#define XHCI_USBSTS_ADDR             (DWC3_BASE_ADDR + 0x0024U)
#define XHCI_PORTSC1_ADDR            (DWC3_BASE_ADDR + 0x0420U)
#define XHCI_PORTSC2_ADDR            (DWC3_BASE_ADDR + 0x0430U)
#define DWC3_GRXTHRCFG_ADDR          (DWC3_BASE_ADDR + 0xC10CU)
#define DWC3_GCTL_ADDR               (DWC3_BASE_ADDR + 0xC110U)
#define DWC3_GUSB2PHYCFG_ADDR        (DWC3_BASE_ADDR + 0xC200U)
#define DWC3_GUSB3PIPECTL_ADDR       (DWC3_BASE_ADDR + 0xC2C0U)
#define DWC3_DCTL_ADDR               (DWC3_BASE_ADDR + 0xC704U)
#define DWC3_DSTS_ADDR               (DWC3_BASE_ADDR + 0xC70CU)
#define QSCRATCH_GENERAL_CFG_ADDR    (DWC3_BASE_ADDR + 0xF8808U)
#define QSCRATCH_PWR_EVNT_IRQ_STAT   (DWC3_BASE_ADDR + 0xF8858U)
#define QSCRATCH_PWR_EVNT_IRQ_MASK   (DWC3_BASE_ADDR + 0xF885CU)

/* --- IPCC MPROC APPS (0x00406000, GSI 0x105) --- */
#define UKE_IPCC_MPROC_APPS_BASE     0x00406000U
#define UKE_IPCC_CLIENT_CONFIG       (UKE_IPCC_MPROC_APPS_BASE + 0x0008U)
#define UKE_IPCC_RECV_ID             (UKE_IPCC_MPROC_APPS_BASE + 0x0010U)
#define UKE_IPCC_RECV_SIG_DISABLE    (UKE_IPCC_MPROC_APPS_BASE + 0x0018U)
#define UKE_IPCC_RECV_SIG_CLEAR      (UKE_IPCC_MPROC_APPS_BASE + 0x001CU)

#define XHCI_USBCMD_RS               BIT0
#define XHCI_USBCMD_HCRST            BIT1
#define XHCI_USBSTS_HCH              BIT0
#define XHCI_USBSTS_CNR              BIT11

#define DWC3_GCTL_DSBLCLKGTNG        BIT0
#define DWC3_GCTL_U2EXIT_LFPS        BIT2
#define DWC3_GCTL_CORESOFTRESET      BIT11
#define DWC3_GCTL_PRTCAPDIR_MASK     (BIT13 | BIT12)
#define DWC3_GCTL_PRTCAP_HOST        BIT12
#define DWC3_DCTL_RUN_STOP           BIT31
#define DWC3_DSTS_DEVCTRLHLT         BIT22

#define QSCRATCH_PIPE_UTMI_CLK_SEL   (BIT0 | BIT3)
#define QSCRATCH_PIPE_UTMI_CLK_DIS   BIT8
#define QSCRATCH_PIPE_CLK_MUX_CLR    BIT9

#define USB_HOST_MODE_XHCI           1U
#define USB_CORE_PRIMARY             0U

/* --- RPMh VRM --- */
#define UKE_RSC_DRV_UEFI             0x2U
#define UKE_RPMH_SET_ACTIVE          0x0U
#define UKE_VRM_REG_VOLTAGE          0x0U
#define UKE_VRM_REG_ENABLE           0x4U
#define UKE_VRM_REG_MODE             0x8U
#define UKE_PMIC5_LDO_MODE_NPM       0x7U

/* --- APPS SMMU-500 (apps_smmu@15000000) SID 0x40 --- */
#define UKE_SMMU_BASE                0x15000000U
#define UKE_SMMU_USB0_SID            0x0040U
#define UKE_SMMU_GR0_IDR0            0x0020U
#define UKE_SMMU_GR0_IDR1            0x0024U
#define UKE_SMMU_GR0_SMR_BASE        0x0800U
#define UKE_SMMU_GR0_S2CR_BASE       0x0C00U
#define UKE_SMMU_GR1_CBAR_BASE       0x0000U
#define UKE_SMMU_GR1_CBA2R_BASE      0x0800U
#define UKE_SMMU_CB_SCTLR            0x0000U
#define UKE_SMMU_CB_FSR              0x0058U
#define UKE_SMMU_SMR_VALID           BIT31
#define UKE_SMMU_SMR_ID_MASK         0x7FFFU
#define UKE_SMMU_CBAR_S1_BYPASS      (1U << 16)
#define UKE_SMMU_CBA2R_VA64          BIT0

/* --- SPMI PMIC Arbiter v7 & PM7550BA eusb2-repeater@fd00 (PPID 0x7FD) --- */
#define UKE_SPMI_CORE_BASE           0x0C400000U
#define UKE_SPMI_CNFG_BASE           0x0C42D000U
#define UKE_SPMI_OBSRVR_BASE         0x0C440000U
#define UKE_SPMI_CHNLS_BASE          0x0C500000U
#define UKE_SPMI_CORE_VER            0x0000U
#define UKE_SPMI_CORE_FEATURES       0x0004U
#define UKE_SPMI_CORE_APID_MAP       0x2000U
#define UKE_SPMI_MAX_APIDS           896U
#define UKE_SPMI_REG_CMD             0x00U
#define UKE_SPMI_REG_STATUS          0x08U
#define UKE_SPMI_REG_WDATA0          0x10U
#define UKE_SPMI_REG_RDATA0          0x18U
#define UKE_SPMI_OP_EXT_WRITEL       0U
#define UKE_SPMI_OP_EXT_READL        1U
#define UKE_EUSB2_PPID               0x07FDU
#define UKE_EUSB2_REG_STATUS         0x08U
#define UKE_EUSB2_REG_EN_CTL1        0x46U
#define UKE_EUSB2_REG_HOST_E8        0xE8U
#define UKE_EUSB2_REG_HOST_ED        0xEDU

/* --- TCSR / TLMM / GCC / QMP USB3 Combo PHY --- */
#define UKE_TCSR_USB3_CLKREF_EN      0x01FF1108U
#define UKE_TCSR_USB2_CLKREF_EN      0x01FF1118U
#define UKE_TLMM_GPIO122_CFG         0x0F17A000U
#define UKE_TLMM_GPIO122_USB_PS      0x00000005U

#define UKE_GCC_BASE                 0x00100000U
#define UKE_GCC_QUSB2PHY_PRIM_BCR    (UKE_GCC_BASE + 0x12000U)
#define UKE_GCC_USB3_PHY_AUX_CBCR    (UKE_GCC_BASE + 0x39060U)
#define UKE_GCC_USB3_PHY_COM_AUX     (UKE_GCC_BASE + 0x39064U)
#define UKE_GCC_USB3_PHY_PIPE_CBCR   (UKE_GCC_BASE + 0x39068U)
#define UKE_GCC_USB3_PHY_PIPE_MUX    (UKE_GCC_BASE + 0x3906CU)
#define UKE_GCC_USB3_PHY_AUX_CMD     (UKE_GCC_BASE + 0x39070U)
#define UKE_GCC_USB3_PHY_AUX_CFG     (UKE_GCC_BASE + 0x39074U)
#define UKE_GCC_USB3_PHY_BCR         (UKE_GCC_BASE + 0x50000U)
#define UKE_GCC_USB3_DP_PHY_BCR      (UKE_GCC_BASE + 0x50008U)
#define UKE_GCC_USB3_PHY_GDSCR       (UKE_GCC_BASE + 0x50018U)
#define UKE_GCC_USB3_PHY_CFG_GDSCR   (UKE_GCC_BASE + 0x5001CU)

/* --- SNPS eUSB2 HSPHY (hsphy@0x088E3000) --- */
#define UKE_EUSB2_PHY_BASE           0x088E3000U
#define UKE_EUSB2_PHY_USB_PHY_CFG    (UKE_EUSB2_PHY_BASE + 0x003CU)
#define UKE_EUSB2_PHY_UTMI_CTRL0     (UKE_EUSB2_PHY_BASE + 0x0050U)
#define UKE_EUSB2_PHY_USB_PHY_CTRL0  (UKE_EUSB2_PHY_BASE + 0x0054U)
#define UKE_EUSB2_PHY_USB_PHY_CTRL1  (UKE_EUSB2_PHY_BASE + 0x0058U)
#define UKE_EUSB2_PHY_FSEL_CTRL0     (UKE_EUSB2_PHY_BASE + 0x005CU)
#define UKE_EUSB2_PHY_FSEL_CTRL1     (UKE_EUSB2_PHY_BASE + 0x0060U)
#define UKE_EUSB2_PHY_CFG_CTRL3      (UKE_EUSB2_PHY_BASE + 0x0064U)
#define UKE_EUSB2_PHY_CFG_CTRL4      (UKE_EUSB2_PHY_BASE + 0x0068U)
#define UKE_EUSB2_PHY_CFG_CTRL5      (UKE_EUSB2_PHY_BASE + 0x006CU)
#define UKE_EUSB2_PHY_CFG_CTRL6      (UKE_EUSB2_PHY_BASE + 0x0070U)
#define UKE_EUSB2_PHY_CFG_CTRL8      (UKE_EUSB2_PHY_BASE + 0x0078U)
#define UKE_EUSB2_PHY_CFG_CTRL9      (UKE_EUSB2_PHY_BASE + 0x007CU)
#define UKE_EUSB2_PHY_RESET_CTRL     (UKE_EUSB2_PHY_BASE + 0x0094U)
#define UKE_EUSB2_PHY_MODE_CTRL      (UKE_EUSB2_PHY_BASE + 0x0098U)
#define UKE_EUSB2_PHY_MISC_CTRL      (UKE_EUSB2_PHY_BASE + 0x00B8U)
#define UKE_EUSB2_PHY_RAP_CTRL       (UKE_EUSB2_PHY_BASE + 0x0130U)

#define UKE_QMP_PHY_BASE             0x088E8000U
#define UKE_QMP_COM_SW_RESET         (UKE_QMP_PHY_BASE + 0x0004U)
#define UKE_QMP_COM_PHY_MODE_CTRL    (UKE_QMP_PHY_BASE + 0x0008U)
#define UKE_QMP_COM_TYPEC_CTRL       (UKE_QMP_PHY_BASE + 0x0010U)
#define UKE_QMP_PCS_SW_RESET         (UKE_QMP_PHY_BASE + 0x1C00U)
#define UKE_QMP_PCS_STATUS           (UKE_QMP_PHY_BASE + 0x1C14U)
#define UKE_QMP_PCS_PWR_DWN_CTRL     (UKE_QMP_PHY_BASE + 0x1C40U)
#define UKE_QMP_PCS_START_CTRL       (UKE_QMP_PHY_BASE + 0x1C44U)
#define UKE_QMP_PCS_PHYSTATUS_BIT    BIT6

/* Verified from Pad 7 UsbPwrCtrlDxe.efi (@0x8068 GUID, @0x80e8 vtable, @0x4b08 SetVbusEn) */
typedef
EFI_STATUS
(EFIAPI *QCOM_USB_PWR_GET_VBUS_SRC_OK)(
  IN  UINT8   PortIndex,
  OUT BOOLEAN *bVbusSourceOK
  );

typedef
EFI_STATUS
(EFIAPI *QCOM_USB_PWR_SET_SRC_CURR)(
  IN UINT8  PortIndex,
  IN UINT32 MaxCurrentMa
  );

typedef
EFI_STATUS
(EFIAPI *QCOM_USB_PWR_SET_EN)(
  IN UINT8   PortIndex,
  IN BOOLEAN bEnable
  );

typedef struct {
  UINT64                        Revision;               /* +0x00 (0x00010003) */
  VOID                          *GetHwInfo;             /* +0x08 */
  VOID                          *GetVbusDetect;         /* +0x10 */
  QCOM_USB_PWR_GET_VBUS_SRC_OK  GetVbusSourceOK;        /* +0x18 */
  VOID                          *GetHsUsbChgPortType;   /* +0x20 */
  VOID                          *GetUsbIdStatus;        /* +0x28 */
  VOID                          *GetTypecPortStatus;    /* +0x30 */
  VOID                          *GetPdStatus;           /* +0x38 */
  VOID                          *SetSnkMaxInputCurrent; /* +0x40 */
  QCOM_USB_PWR_SET_SRC_CURR     SetSrcMaxOutputCurrent; /* +0x48 */
  QCOM_USB_PWR_SET_EN           SetVbusEn;              /* +0x50 */
  QCOM_USB_PWR_SET_EN           SetVconnEn;             /* +0x58 */
} QCOM_USB_PWR_CTRL_PROTOCOL;

/* Verified from Pad 7 PILDxe.efi (@0x190d8 GUID, @0x191b8 vtable rev 0x10005):
 *  +0x08 (0x1750): ProcessPilImage(CHAR16 *SubsysName)
 *  +0x10 (0x1774): ProcessPilImageExt(VOID *SubsysCfg568)
 *  +0x30 (0x1830): PilGetSubsysCfgByName(CHAR16 *SubsysName, VOID *OutCfg568)
 * PIL_SUBSYS_CFG_TYPE is 0x238 (568) bytes:
 *  +0x4C: PartiLabel (CHAR16[32], 64B), +0x8C: PartiRootGuid (16B),
 *  +0x9C: PartiGuid (16B), +0x174: PreImage (CHAR16[32], 64B) */
#define UKE_PIL_CFG_SIZE             0x238U
#define UKE_PIL_CFG_PARTI_LABEL_OFF  0x4CU
#define UKE_PIL_CFG_ROOT_GUID_OFF    0x8CU
#define UKE_PIL_CFG_PARTI_GUID_OFF   0x9CU
#define UKE_PIL_CFG_PRE_IMAGE_OFF    0x174U

typedef
EFI_STATUS
(EFIAPI *QCOM_PIL_PROCESS_IMAGE)(
  IN CHAR16 *SubsysName
  );

typedef
EFI_STATUS
(EFIAPI *QCOM_PIL_PROCESS_IMAGE_EXT)(
  IN VOID *SubsysCfg
  );

typedef
EFI_STATUS
(EFIAPI *QCOM_PIL_GET_CFG_BY_NAME)(
  IN  CHAR16 *SubsysName,
  OUT VOID   *OutSubsysCfg
  );

typedef struct {
  UINT64                     Revision;           /* +0x00 (0x00010005) */
  QCOM_PIL_PROCESS_IMAGE     ProcessPilImage;    /* +0x08 */
  QCOM_PIL_PROCESS_IMAGE_EXT ProcessPilImageExt; /* +0x10 */
  VOID                       *Slot3;             /* +0x18 */
  VOID                       *Slot4;             /* +0x20 */
  VOID                       *GetCfgById;        /* +0x28 */
  QCOM_PIL_GET_CFG_BY_NAME   GetCfgByName;       /* +0x30 */
} QCOM_PIL_PROTOCOL;

typedef struct _QCOM_USB_CONFIG_PROTOCOL QCOM_USB_CONFIG_PROTOCOL;

typedef
EFI_STATUS
(EFIAPI *QCOM_USB_CONFIG_GET_CORE_COUNT)(
  IN  QCOM_USB_CONFIG_PROTOCOL *This,
  OUT UINT8                    *Count
  );

typedef
EFI_STATUS
(EFIAPI *QCOM_USB_CONFIG_CONFIG_USB)(
  IN QCOM_USB_CONFIG_PROTOCOL *This,
  IN UINT32                    Mode,
  IN UINT32                    CoreNum
  );

struct _QCOM_USB_CONFIG_PROTOCOL {
  UINT64                         Revision;
  QCOM_USB_CONFIG_GET_CORE_COUNT GetCoreCount;
  QCOM_USB_CONFIG_CONFIG_USB     ConfigUsb;
};

typedef
EFI_STATUS
(EFIAPI *QCOM_CMD_DB_QUERY_ADDR)(
  IN  VOID        *This,
  IN  CONST CHAR8 *ResId,
  OUT UINT32      *OutAddr
  );

typedef struct {
  UINT64                   Revision;
  VOID                     *Slot1;
  QCOM_CMD_DB_QUERY_ADDR   QueryAddr;
} QCOM_CMD_DB_PROTOCOL;

#pragma pack(1)
typedef struct {
  UINT32 Address;
  UINT32 Data;
  UINT8  Completion;
  UINT8  Pad[3];
} UKE_RPMH_COMMAND;

typedef struct {
  UINT32           Set;
  UINT32           NumCommands;
  UINT32           Reserved;
  UKE_RPMH_COMMAND Commands[6];
} UKE_RPMH_COMMAND_SET;
#pragma pack()

STATIC_ASSERT (sizeof (UKE_RPMH_COMMAND) == 12, "UKE_RPMH_COMMAND must be 12 bytes");
STATIC_ASSERT (OFFSET_OF (UKE_RPMH_COMMAND_SET, Commands) == 12, "Commands[] must start at +0x0C");

typedef
EFI_STATUS
(EFIAPI *QCOM_RPMH_CREATE_HANDLE)(
  IN  UINT32      DrvId,
  IN  CONST CHAR8 *ClientName,
  OUT VOID        **OutHandle
  );

typedef
EFI_STATUS
(EFIAPI *QCOM_RPMH_CHURN_SINGLE)(
  IN VOID   *Handle,
  IN UINT32 ReqId
  );

typedef
EFI_STATUS
(EFIAPI *QCOM_RPMH_ISSUE_COMMAND_SET)(
  IN  VOID                 *Handle,
  IN  UKE_RPMH_COMMAND_SET *CmdSet,
  OUT UINT32               *OutReqId
  );

typedef struct {
  UINT64                       Revision;
  VOID                         *Slots1To5[5];
  QCOM_RPMH_CREATE_HANDLE      CreateHandle;
  VOID                         *Slots7To11[5];
  QCOM_RPMH_CHURN_SINGLE       ChurnSingle;
  VOID                         *Slots13To14[2];
  QCOM_RPMH_ISSUE_COMMAND_SET  IssueCommandSet;
} QCOM_RPMH_PROTOCOL;

typedef struct {
  UINT32 L22Addr;
  UINT32 L23Addr;
  UINT32 L22QueryStatus;
  UINT32 L23QueryStatus;
  UINT32 RpmhLocateStatus;
  UINT32 HandleStatus;
  UINT32 IssueStatus;
  UINT32 ReqId;
  UINT32 ChurnStatus;
  UINT32 Configured;
} UKE_POGO_POWER_TELEMETRY;

typedef struct {
  UINT32 Version;
  UINT32 RailsMask;
  UINT32 SmmuConfigured;
  UINT32 SmmuSlot;
  UINT32 SmmuBank;
  UINT32 SmmuSmr;
  UINT32 SmmuS2cr;
  UINT32 RepeaterConfigured;
  UINT32 RepeaterApid;
  UINT32 RepeaterReg08;
  UINT32 RepeaterReg46;
  UINT32 RepeaterRegE8;
  UINT32 RepeaterRegED;
  UINT32 TcsrUsb2;
  UINT32 TcsrUsb3;
  UINT32 Gpio122Cfg;
  UINT32 QmpPcsBefore;
  UINT32 QmpPcsAfter;
  UINT32 QmpInitRan;
  UINT32 UtmiFallbackUsed;
  UINT32 Dwc3Gctl;
  UINT32 XhciUsbSts;
  UINT32 XhciPortSc1;
  UINT32 XhciPortSc2;
  UINT32 VbusLocateStatus;
  UINT32 VbusEnStatus;
  UINT32 VconnEnStatus;
  UINT32 VbusSourceOk;
  UINT32 AdspPilLocateSt;
  UINT32 AdspPilStatus;
  UINT32 AdspPilCalled;
  UINT32 AdspPilExtra;
} UKE_USB_TELEMETRY;

typedef struct {
  UINT8 Offset;
  UINT8 Value;
} UKE_REG8_PAIR;

typedef struct {
  UINT16 Offset;
  UINT8  Value;
  UINT8  Pad;
} UKE_REG16_PAIR;

STATIC EFI_GUID mQcomUsbConfigProtocolGuid = {
  0xE722B03F, 0xB250, 0x42CE, { 0x8E, 0xBD, 0x5B, 0xD5, 0x18, 0x12, 0xD0, 0x37 }
};

STATIC EFI_GUID mQcomUsbPwrCtrlProtocolGuid = {
  0xE07DF17E, 0xE79E, 0x4150, { 0x93, 0x78, 0x50, 0x62, 0x3A, 0x14, 0x99, 0x4A }
};

STATIC EFI_GUID mQcomPilProtocolGuid = {
  0x1F4F1DA3, 0x4D8D, 0x4894, { 0xBA, 0x2A, 0x13, 0xD3, 0x20, 0x7F, 0x97, 0x39 }
};

/* Verified from Pad 7 PILDxe.efi @0x19178 (GetBlkIOHandles @0x7a44 checks +0x38 CHAR16 PartitionName) */
STATIC EFI_GUID mQcomPartitionRecordGuid = {
  0xFE2555BE, 0xD716, 0x4686, { 0xB9, 0xD0, 0x79, 0xDB, 0x59, 0x21, 0xB7, 0x0D }
};

STATIC UINT8 mModemAPartitionRecord[128] = { 0 };
STATIC BOOLEAN mModemARecordInstalled = FALSE;

STATIC EFI_GUID mQcomCmdDbProtocolGuid = {
  0x1C34F691, 0xD33D, 0x4E14, { 0xB8, 0xF8, 0x32, 0xC6, 0xC0, 0x29, 0xE9, 0x5B }
};

STATIC EFI_GUID mQcomRpmhProtocolGuid = {
  0xE1D0B573, 0xF29F, 0x495D, { 0x93, 0x52, 0xCA, 0x0D, 0xD4, 0x2A, 0x0A, 0x74 }
};

STATIC EFI_GUID mUkePogoVarGuid = {
  0xA9E3C8B2, 0x4F1D, 0x4A6B, { 0x9E, 0x20, 0x7C, 0x5D, 0x3B, 0x1A, 0x8E, 0x42 }
};

STATIC CONST CHAR8 * CONST mPrimaryClocks[] = {
  "gcc_cfg_noc_usb3_prim_axi_clk",
  "gcc_aggre_usb3_prim_axi_clk",
  "gcc_usb30_prim_master_clk",
  "gcc_usb30_prim_sleep_clk",
  "gcc_usb30_prim_mock_utmi_clk",
  "gcc_usb3_prim_phy_aux_clk",
  "gcc_usb3_prim_phy_com_aux_clk",
  "gcc_usb3_prim_phy_pipe_clk",
  "tcsr_usb2_clkref_en",
  "tcsr_usb3_clkref_en"
};

/* Pad 7 uke-cliffs7-board.dts eusb2-repeater@fd00 qcom,param-override-seq-host */
STATIC CONST UKE_REG8_PAIR mEusb2HostTune[] = {
  { 0x50U, 0x00U }, { 0x51U, 0x08U }, { 0x52U, 0x05U }, { 0x53U, 0x07U },
  { 0x54U, 0x02U }, { 0x55U, 0x01U }, { 0x56U, 0x00U }, { 0x57U, 0x06U },
  { 0x58U, 0x02U }, { 0x59U, 0x00U }, { 0x5AU, 0x03U }, { 0x5BU, 0x02U }
};

/* Pad 7 uke-cliffs7-board.dts ssphy@88e8000 qcom,qmp-phy-init-seq (167 entries) */
STATIC CONST UKE_REG16_PAIR mQmpUsb3InitSeq[] = {
  { 0x1000U, 0xC0U, 0U }, { 0x1004U, 0x01U, 0U }, { 0x1010U, 0x02U, 0U }, { 0x1014U, 0x16U, 0U },
  { 0x1018U, 0x36U, 0U }, { 0x101CU, 0x04U, 0U }, { 0x1020U, 0x16U, 0U }, { 0x1024U, 0x41U, 0U },
  { 0x1028U, 0x41U, 0U }, { 0x102CU, 0x00U, 0U }, { 0x1030U, 0x55U, 0U }, { 0x1034U, 0x75U, 0U },
  { 0x1038U, 0x01U, 0U }, { 0x103CU, 0x01U, 0U }, { 0x1048U, 0x25U, 0U }, { 0x104CU, 0x02U, 0U },
  { 0x1050U, 0x5CU, 0U }, { 0x1054U, 0x0FU, 0U }, { 0x1058U, 0x5CU, 0U }, { 0x105CU, 0x0FU, 0U },
  { 0x1060U, 0xC0U, 0U }, { 0x1064U, 0x01U, 0U }, { 0x1070U, 0x02U, 0U }, { 0x1074U, 0x16U, 0U },
  { 0x1078U, 0x36U, 0U }, { 0x1080U, 0x08U, 0U }, { 0x1084U, 0x1AU, 0U }, { 0x1088U, 0x41U, 0U },
  { 0x108CU, 0x00U, 0U }, { 0x1090U, 0x55U, 0U }, { 0x1094U, 0x75U, 0U }, { 0x1098U, 0x01U, 0U },
  { 0x10A8U, 0x25U, 0U }, { 0x10ACU, 0x02U, 0U }, { 0x10BCU, 0x0AU, 0U }, { 0x10C0U, 0x01U, 0U },
  { 0x10CCU, 0x62U, 0U }, { 0x10D0U, 0x02U, 0U }, { 0x10E8U, 0x0CU, 0U }, { 0x1110U, 0x1AU, 0U },
  { 0x1124U, 0x14U, 0U }, { 0x1140U, 0x04U, 0U }, { 0x1170U, 0x20U, 0U }, { 0x1174U, 0x16U, 0U },
  { 0x11A4U, 0xB6U, 0U }, { 0x11A8U, 0x4BU, 0U }, { 0x11ACU, 0x37U, 0U }, { 0x11B4U, 0x0CU, 0U },
  { 0x1234U, 0x00U, 0U }, { 0x1238U, 0x00U, 0U }, { 0x123CU, 0x1FU, 0U }, { 0x1240U, 0x09U, 0U },
  { 0x1284U, 0xF5U, 0U }, { 0x128CU, 0x3FU, 0U }, { 0x1290U, 0x3FU, 0U }, { 0x1294U, 0x5FU, 0U },
  { 0x12A4U, 0x12U, 0U }, { 0x12E4U, 0x21U, 0U }, { 0x1408U, 0x0AU, 0U }, { 0x1414U, 0x06U, 0U },
  { 0x1430U, 0x2FU, 0U }, { 0x1434U, 0x7FU, 0U }, { 0x143CU, 0xFFU, 0U }, { 0x1440U, 0x0FU, 0U },
  { 0x1444U, 0x99U, 0U }, { 0x144CU, 0x08U, 0U }, { 0x1450U, 0x08U, 0U }, { 0x1454U, 0x00U, 0U },
  { 0x1458U, 0x0AU, 0U }, { 0x1460U, 0xA0U, 0U }, { 0x14D4U, 0x54U, 0U }, { 0x14D8U, 0x0FU, 0U },
  { 0x14DCU, 0x13U, 0U }, { 0x14ECU, 0x0FU, 0U }, { 0x14F0U, 0x4AU, 0U }, { 0x14F4U, 0x0AU, 0U },
  { 0x14F8U, 0x07U, 0U }, { 0x14FCU, 0x00U, 0U }, { 0x1510U, 0x47U, 0U }, { 0x151CU, 0x04U, 0U },
  { 0x1524U, 0x0EU, 0U }, { 0x155CU, 0x3FU, 0U }, { 0x1560U, 0xBFU, 0U }, { 0x1564U, 0xFFU, 0U },
  { 0x1568U, 0xDFU, 0U }, { 0x156CU, 0xEDU, 0U }, { 0x1570U, 0xDCU, 0U }, { 0x1574U, 0x5CU, 0U },
  { 0x1578U, 0x9CU, 0U }, { 0x157CU, 0x1DU, 0U }, { 0x1580U, 0x09U, 0U }, { 0x15A0U, 0x04U, 0U },
  { 0x15A4U, 0x38U, 0U }, { 0x15A8U, 0x0CU, 0U }, { 0x15B0U, 0x10U, 0U }, { 0x15E4U, 0x14U, 0U },
  { 0x15F8U, 0x08U, 0U }, { 0x1634U, 0x00U, 0U }, { 0x1638U, 0x00U, 0U }, { 0x163CU, 0x1FU, 0U },
  { 0x1640U, 0x09U, 0U }, { 0x1684U, 0xF5U, 0U }, { 0x168CU, 0x3FU, 0U }, { 0x1690U, 0x3FU, 0U },
  { 0x1694U, 0x5FU, 0U }, { 0x16A4U, 0x12U, 0U }, { 0x16E4U, 0x05U, 0U }, { 0x1808U, 0x0AU, 0U },
  { 0x1814U, 0x06U, 0U }, { 0x1830U, 0x2FU, 0U }, { 0x1834U, 0x7FU, 0U }, { 0x183CU, 0xFFU, 0U },
  { 0x1840U, 0x0FU, 0U }, { 0x1844U, 0x99U, 0U }, { 0x184CU, 0x08U, 0U }, { 0x1850U, 0x08U, 0U },
  { 0x1854U, 0x00U, 0U }, { 0x1858U, 0x0AU, 0U }, { 0x1860U, 0xA0U, 0U }, { 0x18D4U, 0x54U, 0U },
  { 0x18D8U, 0x0FU, 0U }, { 0x18DCU, 0x13U, 0U }, { 0x18ECU, 0x0FU, 0U }, { 0x18F0U, 0x4AU, 0U },
  { 0x18F4U, 0x0AU, 0U }, { 0x18F8U, 0x07U, 0U }, { 0x18FCU, 0x00U, 0U }, { 0x1910U, 0x47U, 0U },
  { 0x191CU, 0x04U, 0U }, { 0x1924U, 0x0EU, 0U }, { 0x195CU, 0xBFU, 0U }, { 0x1960U, 0xBFU, 0U },
  { 0x1964U, 0xBFU, 0U }, { 0x1968U, 0xDFU, 0U }, { 0x196CU, 0xFDU, 0U }, { 0x1970U, 0xDCU, 0U },
  { 0x1974U, 0x5CU, 0U }, { 0x1978U, 0x9CU, 0U }, { 0x197CU, 0x1DU, 0U }, { 0x1980U, 0x09U, 0U },
  { 0x19A0U, 0x04U, 0U }, { 0x19A4U, 0x38U, 0U }, { 0x19A8U, 0x0CU, 0U }, { 0x19B0U, 0x10U, 0U },
  { 0x19E4U, 0x14U, 0U }, { 0x19F8U, 0x08U, 0U }, { 0x1CC4U, 0xC4U, 0U }, { 0x1CC8U, 0x89U, 0U },
  { 0x1CCCU, 0x20U, 0U }, { 0x1CD8U, 0x13U, 0U }, { 0x1CDCU, 0x21U, 0U }, { 0x1D88U, 0x99U, 0U },
  { 0x1D90U, 0xE7U, 0U }, { 0x1D94U, 0x03U, 0U }, { 0x1DB0U, 0x0AU, 0U }, { 0x1DC0U, 0x88U, 0U },
  { 0x1DC4U, 0x13U, 0U }, { 0x1DD0U, 0x0CU, 0U }, { 0x1DDCU, 0x4BU, 0U }, { 0x1DECU, 0x10U, 0U },
  { 0x1F00U, 0x68U, 0U }, { 0x1F18U, 0xF8U, 0U }, { 0x1F3CU, 0x07U, 0U }, { 0x1F40U, 0x40U, 0U },
  { 0x1F44U, 0x00U, 0U }, { 0x1D38U, 0x1FU, 0U }, { 0x1D6CU, 0x16U, 0U }
};

STATIC EFI_EVENT                mProtocolNotifyEvent      = NULL;
STATIC VOID                     *mProtocolNotifyReg       = NULL;
STATIC EFI_EVENT                mReadyToBootEvent         = NULL;
STATIC EFI_EVENT                mExitBootServicesEvent    = NULL;

STATIC EFI_CLOCK_PROTOCOL       *mClockProtocol           = NULL;
STATIC QCOM_USB_CONFIG_PROTOCOL *mUsbConfig               = NULL;
STATIC QCOM_USB_PWR_CTRL_PROTOCOL *mUsbPwrCtrl            = NULL;
STATIC BOOLEAN                  mIdsCached                = FALSE;
STATIC BOOLEAN                  mHasGdscDomainId          = FALSE;
STATIC UINTN                    mGdscDomainId             = 0;
STATIC BOOLEAN                  mHasPrimaryClockIds[ARRAY_SIZE (mPrimaryClocks)];
STATIC UINTN                    mPrimaryClockIds[ARRAY_SIZE (mPrimaryClocks)];

STATIC BOOLEAN                  mConfigured               = FALSE;
STATIC BOOLEAN                  mExitBootServicesHandled  = FALSE;
STATIC VOID                     *mRpmhPogoHandle          = NULL;
STATIC BOOLEAN                  mPogoConfigured           = FALSE;
STATIC BOOLEAN                  mUsbRailsConfigured       = FALSE;
STATIC BOOLEAN                  mAdspPilAttempted         = FALSE;
STATIC UKE_POGO_POWER_TELEMETRY mPogoTel                  = { 0 };
STATIC UKE_USB_TELEMETRY        mUsbTel                   = { 0 };

STATIC
VOID
PublishPogoTelemetry (
  VOID
  )
{
  if (gRT == NULL) {
    return;
  }

  (VOID)gRT->SetVariable (
               L"UkePogoPower",
               &mUkePogoVarGuid,
               EFI_VARIABLE_BOOTSERVICE_ACCESS | EFI_VARIABLE_RUNTIME_ACCESS,
               sizeof (mPogoTel),
               &mPogoTel
               );
}

STATIC
VOID
PublishUsbTelemetry (
  VOID
  )
{
  if (gRT == NULL) {
    return;
  }

  mUsbTel.Version = 3U;
  (VOID)gRT->SetVariable (
               L"UkeUsbTelemetry",
               &mUkePogoVarGuid,
               EFI_VARIABLE_BOOTSERVICE_ACCESS | EFI_VARIABLE_RUNTIME_ACCESS,
               sizeof (mUsbTel),
               &mUsbTel
               );
}

STATIC
EFI_STATUS
EnableVrmLdoRail (
  IN  QCOM_RPMH_PROTOCOL *Rpmh,
  IN  VOID               *Handle,
  IN  UINT32             VrmAddr,
  IN  UINT32             MilliVolts,
  OUT UINT32             *OutReqId,
  OUT EFI_STATUS         *OutChurnStatus
  )
{
  EFI_STATUS           Status;
  UKE_RPMH_COMMAND_SET CmdSet;
  UINT32               ReqId = 0U;

  gBS->SetMem (&CmdSet, sizeof (CmdSet), 0);
  CmdSet.Set                    = UKE_RPMH_SET_ACTIVE;
  CmdSet.NumCommands            = 3U;
  CmdSet.Reserved               = 0U;
  CmdSet.Commands[0].Address    = VrmAddr + UKE_VRM_REG_VOLTAGE;
  CmdSet.Commands[0].Data       = MilliVolts;
  CmdSet.Commands[0].Completion = 1U;
  CmdSet.Commands[1].Address    = VrmAddr + UKE_VRM_REG_MODE;
  CmdSet.Commands[1].Data       = UKE_PMIC5_LDO_MODE_NPM;
  CmdSet.Commands[1].Completion = 1U;
  CmdSet.Commands[2].Address    = VrmAddr + UKE_VRM_REG_ENABLE;
  CmdSet.Commands[2].Data       = 1U;
  CmdSet.Commands[2].Completion = 1U;

  Status = Rpmh->IssueCommandSet (Handle, &CmdSet, &ReqId);
  *OutReqId = ReqId;
  *OutChurnStatus = EFI_SUCCESS;
  if (!EFI_ERROR (Status) && (ReqId != 0U) && (Rpmh->ChurnSingle != NULL)) {
    *OutChurnStatus = Rpmh->ChurnSingle (Handle, ReqId);
  }
  return Status;
}

STATIC
VOID
EnsurePogoPowerRails (
  IN BOOLEAN EmitDebug
  )
{
  EFI_STATUS           Status;
  QCOM_CMD_DB_PROTOCOL *CmdDb = NULL;
  QCOM_RPMH_PROTOCOL   *Rpmh  = NULL;
  EFI_STATUS           St22 = EFI_SUCCESS;
  EFI_STATUS           St23 = EFI_SUCCESS;
  EFI_STATUS           Churn22 = EFI_SUCCESS;
  EFI_STATUS           Churn23 = EFI_SUCCESS;
  UINT32               Req22 = 0U;
  UINT32               Req23 = 0U;

  if (mPogoConfigured) {
    return;
  }

  Status = gBS->LocateProtocol (&mQcomCmdDbProtocolGuid, NULL, (VOID **)&CmdDb);
  if (EFI_ERROR (Status) || (CmdDb == NULL) || (CmdDb->QueryAddr == NULL)) {
    mPogoTel.L22QueryStatus = (UINT32)Status;
    mPogoTel.L23QueryStatus = (UINT32)Status;
    PublishPogoTelemetry ();
    return;
  }

  mPogoTel.L22QueryStatus = (UINT32)CmdDb->QueryAddr (CmdDb, "ldob22", &mPogoTel.L22Addr);
  mPogoTel.L23QueryStatus = (UINT32)CmdDb->QueryAddr (CmdDb, "ldob23", &mPogoTel.L23Addr);

  Status = gBS->LocateProtocol (&mQcomRpmhProtocolGuid, NULL, (VOID **)&Rpmh);
  mPogoTel.RpmhLocateStatus = (UINT32)Status;
  if (EFI_ERROR (Status) || (Rpmh == NULL) || (Rpmh->CreateHandle == NULL) || (Rpmh->IssueCommandSet == NULL)) {
    PublishPogoTelemetry ();
    return;
  }

  if ((mPogoTel.L22Addr == 0U) || (mPogoTel.L23Addr == 0U)) {
    if (EmitDebug) {
      DEBUG ((EFI_D_ERROR, "UkePogo: CmdDb lookup missing L22=0x%x L23=0x%x\n", mPogoTel.L22Addr, mPogoTel.L23Addr));
    }
    PublishPogoTelemetry ();
    return;
  }

  if (mRpmhPogoHandle == NULL) {
    Status = Rpmh->CreateHandle (UKE_RSC_DRV_UEFI, "UkePogo", &mRpmhPogoHandle);
    mPogoTel.HandleStatus = (UINT32)Status;
    if (EFI_ERROR (Status) || (mRpmhPogoHandle == NULL)) {
      PublishPogoTelemetry ();
      return;
    }
  }

  St22 = EnableVrmLdoRail (Rpmh, mRpmhPogoHandle, mPogoTel.L22Addr, 3300U, &Req22, &Churn22);
  St23 = EnableVrmLdoRail (Rpmh, mRpmhPogoHandle, mPogoTel.L23Addr, 1800U, &Req23, &Churn23);

  Status = EFI_ERROR (St22) ? St22 : St23;
  mPogoTel.IssueStatus = (UINT32)Status;
  mPogoTel.ReqId       = (Req22 & 0xFFFFU) | ((Req23 & 0xFFFFU) << 16);
  mPogoTel.ChurnStatus = (UINT32)(EFI_ERROR (Churn22) ? Churn22 : Churn23);

  if (!EFI_ERROR (Status)) {
    mPogoConfigured = TRUE;
    mPogoTel.Configured = 1U;
    MicroSecondDelay (2000U);
  }

  if (EmitDebug) {
    DEBUG ((EFI_D_ERROR, "UkePogo: L22=0x%x L23=0x%x St22=%r St23=%r Req=0x%x\n",
      mPogoTel.L22Addr, mPogoTel.L23Addr, St22, St23, mPogoTel.ReqId));
  }
  PublishPogoTelemetry ();
}

STATIC
VOID
EnsureUsbPowerRails (
  IN BOOLEAN EmitDebug
  )
{
  STATIC CONST struct {
    CONST CHAR8 *Name;
    UINT32      MilliVolts;
  } UsbRails[] = {
    { "ldob2",  880U  }, /* hsphy vdd */
    { "ldob4",  1200U }, /* hsphy vdda12 + ssphy core */
    { "ldob7",  1800U }, /* eusb2-repeater vdd18 + wcd939x vdd-usb-cp */
    { "ldob17", 3075U }, /* eusb2-repeater vdd3 */
    { "ldob3",  880U  }  /* ssphy vdd */
  };
  EFI_STATUS           Status;
  QCOM_CMD_DB_PROTOCOL *CmdDb = NULL;
  QCOM_RPMH_PROTOCOL   *Rpmh  = NULL;
  UINTN                Index;
  UINT32               Mask = 0U;

  if (mUsbRailsConfigured) {
    return;
  }

  Status = gBS->LocateProtocol (&mQcomCmdDbProtocolGuid, NULL, (VOID **)&CmdDb);
  if (EFI_ERROR (Status) || (CmdDb == NULL) || (CmdDb->QueryAddr == NULL)) {
    return;
  }
  Status = gBS->LocateProtocol (&mQcomRpmhProtocolGuid, NULL, (VOID **)&Rpmh);
  if (EFI_ERROR (Status) || (Rpmh == NULL) || (Rpmh->CreateHandle == NULL) || (Rpmh->IssueCommandSet == NULL)) {
    return;
  }

  if (mRpmhPogoHandle == NULL) {
    Status = Rpmh->CreateHandle (UKE_RSC_DRV_UEFI, "UkePogo", &mRpmhPogoHandle);
    if (EFI_ERROR (Status) || (mRpmhPogoHandle == NULL)) {
      return;
    }
  }

  for (Index = 0; Index < ARRAY_SIZE (UsbRails); Index++) {
    UINT32     Addr = 0U;
    UINT32     ReqId = 0U;
    EFI_STATUS ChurnSt = EFI_SUCCESS;

    if (!EFI_ERROR (CmdDb->QueryAddr (CmdDb, UsbRails[Index].Name, &Addr)) && (Addr != 0U)) {
      if (!EFI_ERROR (EnableVrmLdoRail (Rpmh, mRpmhPogoHandle, Addr, UsbRails[Index].MilliVolts, &ReqId, &ChurnSt))) {
        Mask |= (1U << Index);
      }
    }
  }

  mUsbTel.RailsMask = Mask;
  if (Mask == ((1U << ARRAY_SIZE (UsbRails)) - 1U)) {
    mUsbRailsConfigured = TRUE;
    MicroSecondDelay (2000U);
  }
  if (EmitDebug) {
    DEBUG ((EFI_D_ERROR, "UkeUsbHostDxe: USB PHY rails mask=0x%x\n", Mask));
  }
}

STATIC
VOID
ConfigureUsbSmmuBypass (
  VOID
  )
{
  UINT32 Idr0;
  UINT32 Idr1;
  UINT32 NumSmrg;
  UINT32 NumCb;
  UINT32 PageSize;
  UINT32 GlobalSize;
  UINTN  Gr1Base;
  UINT32 Slot = 0xFFFFFFFFU;
  UINT32 ExistingSlot = 0xFFFFFFFFU;
  UINT32 Bank = 0xFFFFFFFFU;
  UINT32 i;
  UINTN  CbBase;

  Idr0 = MmioRead32 (UKE_SMMU_BASE + UKE_SMMU_GR0_IDR0);
  Idr1 = MmioRead32 (UKE_SMMU_BASE + UKE_SMMU_GR0_IDR1);
  if ((Idr0 == 0U) || (Idr0 == 0xFFFFFFFFU) || (Idr1 == 0U) || (Idr1 == 0xFFFFFFFFU)) {
    return;
  }

  NumSmrg    = Idr0 & 0xFFU;
  NumCb      = Idr1 & 0xFFU;
  PageSize   = ((Idr1 & BIT31) != 0U) ? 0x10000U : 0x1000U;
  GlobalSize = (1U << (((Idr1 >> 28U) & 0x7U) + 1U)) * PageSize;
  if ((NumSmrg == 0U) || (NumCb <= 1U)) {
    return;
  }
  Gr1Base = UKE_SMMU_BASE + PageSize;

  for (i = 0U; i < NumSmrg; i++) {
    UINT32 Smr = MmioRead32 (UKE_SMMU_BASE + UKE_SMMU_GR0_SMR_BASE + (i * 4U));
    if ((Smr & UKE_SMMU_SMR_VALID) != 0U) {
      if (((Smr & UKE_SMMU_SMR_ID_MASK) == UKE_SMMU_USB0_SID) &&
          (((Smr >> 16U) & UKE_SMMU_SMR_ID_MASK) == 0U)) {
        ExistingSlot = i;
      }
    } else if (Slot == 0xFFFFFFFFU) {
      Slot = i;
    }
  }

  if (ExistingSlot != 0xFFFFFFFFU) {
    UINT32 CurS2cr = MmioRead32 (UKE_SMMU_BASE + UKE_SMMU_GR0_S2CR_BASE + (ExistingSlot * 4U));
    UINT32 CurBank = CurS2cr & 0xFFU;
    Slot = ExistingSlot;
    if (((CurS2cr & (3U << 16U)) == 0U) && (CurBank > 0U) && (CurBank < NumCb)) {
      UINTN CurCbBase = UKE_SMMU_BASE + GlobalSize + (CurBank * PageSize);
      if ((MmioRead32 (CurCbBase + UKE_SMMU_CB_SCTLR) & BIT0) == 0U) {
        mUsbTel.SmmuSlot       = Slot;
        mUsbTel.SmmuBank       = CurBank;
        mUsbTel.SmmuSmr        = MmioRead32 (UKE_SMMU_BASE + UKE_SMMU_GR0_SMR_BASE + (Slot * 4U));
        mUsbTel.SmmuS2cr       = CurS2cr;
        mUsbTel.SmmuConfigured = 1U;
        return;
      }
    }
  } else if (Slot == 0xFFFFFFFFU) {
    return;
  }

  /* Allocate lowest truly free context bank (CBAR==0, SCTLR.M==0, not referenced by any valid SMR/S2CR),
   * avoiding CB 0 (display handoff) and high TZ/hypervisor-reserved banks. */
  for (i = 1U; i < NumCb; i++) {
    UINT32  j;
    BOOLEAN InUse = FALSE;
    if (MmioRead32 (Gr1Base + UKE_SMMU_GR1_CBAR_BASE + (i * 4U)) != 0U) {
      continue;
    }
    CbBase = UKE_SMMU_BASE + GlobalSize + (i * PageSize);
    if ((MmioRead32 (CbBase + UKE_SMMU_CB_SCTLR) & BIT0) != 0U) {
      continue;
    }
    for (j = 0U; j < NumSmrg; j++) {
      UINT32 Smr = MmioRead32 (UKE_SMMU_BASE + UKE_SMMU_GR0_SMR_BASE + (j * 4U));
      if ((Smr & UKE_SMMU_SMR_VALID) != 0U) {
        UINT32 S2cr = MmioRead32 (UKE_SMMU_BASE + UKE_SMMU_GR0_S2CR_BASE + (j * 4U));
        if (((S2cr & (3U << 16U)) == 0U) && ((S2cr & 0xFFU) == i)) {
          InUse = TRUE;
          break;
        }
      }
    }
    if (!InUse) {
      Bank = i;
      break;
    }
  }
  if (Bank == 0xFFFFFFFFU) {
    return;
  }

  CbBase = UKE_SMMU_BASE + GlobalSize + (Bank * PageSize);
  MmioWrite32 (CbBase + UKE_SMMU_CB_SCTLR, 0U);
  MmioWrite32 (CbBase + UKE_SMMU_CB_FSR, 0xFFFFFFFFU);
  MemoryFence ();

  MmioWrite32 (Gr1Base + UKE_SMMU_GR1_CBA2R_BASE + (Bank * 4U), UKE_SMMU_CBA2R_VA64);
  MmioWrite32 (Gr1Base + UKE_SMMU_GR1_CBAR_BASE + (Bank * 4U), UKE_SMMU_CBAR_S1_BYPASS);
  MemoryFence ();

  MmioWrite32 (UKE_SMMU_BASE + UKE_SMMU_GR0_S2CR_BASE + (Slot * 4U), (Bank & 0xFFU));
  MemoryFence ();

  MmioWrite32 (UKE_SMMU_BASE + UKE_SMMU_GR0_SMR_BASE + (Slot * 4U), UKE_SMMU_SMR_VALID | UKE_SMMU_USB0_SID);
  MemoryFence ();

  mUsbTel.SmmuSlot       = Slot;
  mUsbTel.SmmuBank       = Bank;
  mUsbTel.SmmuSmr        = MmioRead32 (UKE_SMMU_BASE + UKE_SMMU_GR0_SMR_BASE + (Slot * 4U));
  mUsbTel.SmmuS2cr       = MmioRead32 (UKE_SMMU_BASE + UKE_SMMU_GR0_S2CR_BASE + (Slot * 4U));
  mUsbTel.SmmuConfigured = ((mUsbTel.SmmuSmr & UKE_SMMU_SMR_VALID) != 0U) ? 1U : 0U;
}

STATIC
BOOLEAN
SpmiWaitDone (
  IN UINTN BaseAddr
  )
{
  UINT32 i;
  for (i = 0U; i < 1000U; i++) {
    UINT32 St = MmioRead32 (BaseAddr + UKE_SPMI_REG_STATUS);
    if (St == 0xFFFFFFFFU) {
      return FALSE;
    }
    if ((St & BIT0) != 0U) {
      return ((St & 0x0EU) == 0U);
    }
    MicroSecondDelay (1U);
  }
  return FALSE;
}

STATIC
BOOLEAN
SpmiReadReg8 (
  IN  UINT32 Apid,
  IN  UINT8  RegOff,
  OUT UINT8  *OutVal
  )
{
  UINTN  ObsBase = UKE_SPMI_OBSRVR_BASE + (Apid * 0x20U);
  UINT32 Cmd = (UKE_SPMI_OP_EXT_READL << 27U) | ((UINT32)RegOff << 4U);

  *OutVal = 0U;
  MmioWrite32 (ObsBase + UKE_SPMI_REG_CMD, Cmd);
  MemoryFence ();
  if (!SpmiWaitDone (ObsBase)) {
    return FALSE;
  }
  *OutVal = (UINT8)(MmioRead32 (ObsBase + UKE_SPMI_REG_RDATA0) & 0xFFU);
  return TRUE;
}

STATIC
BOOLEAN
SpmiWriteReg8 (
  IN UINT32 Apid,
  IN UINT8  RegOff,
  IN UINT8  Val
  )
{
  UINTN  ChnlBase = UKE_SPMI_CHNLS_BASE + (Apid * 0x1000U);
  UINT32 Cmd = (UKE_SPMI_OP_EXT_WRITEL << 27U) | ((UINT32)RegOff << 4U);

  MmioWrite32 (ChnlBase + UKE_SPMI_REG_WDATA0, (UINT32)Val);
  MemoryFence ();
  MmioWrite32 (ChnlBase + UKE_SPMI_REG_CMD, Cmd);
  MemoryFence ();
  return SpmiWaitDone (ChnlBase);
}

STATIC
BOOLEAN
SpmiUpdateBits8 (
  IN UINT32 Apid,
  IN UINT8  RegOff,
  IN UINT8  Mask,
  IN UINT8  Val
  )
{
  UINT8 Cur = 0U;
  if (!SpmiReadReg8 (Apid, RegOff, &Cur)) {
    return FALSE;
  }
  return SpmiWriteReg8 (Apid, RegOff, (UINT8)((Cur & (UINT8)(~Mask)) | (Val & Mask)));
}

STATIC
VOID
ConfigureEusb2RepeaterHost (
  VOID
  )
{
  UINT32 Ver;
  UINT32 Limit;
  UINT32 Apid = 0xFFFFFFFFU;
  UINT32 i;
  UINT8  r08 = 0U, r46 = 0U, rE8 = 0U, rED = 0U;

  Ver = MmioRead32 (UKE_SPMI_CORE_BASE + UKE_SPMI_CORE_VER);
  if ((Ver == 0U) || (Ver == 0xFFFFFFFFU) || ((Ver >> 28U) != 7U)) {
    return;
  }

  Limit = MmioRead32 (UKE_SPMI_CORE_BASE + UKE_SPMI_CORE_FEATURES) & 0x07FFU;
  if ((Limit == 0U) || (Limit > UKE_SPMI_MAX_APIDS)) {
    Limit = UKE_SPMI_MAX_APIDS;
  }

  for (i = 0U; i < Limit; i++) {
    UINT32 Entry = MmioRead32 (UKE_SPMI_CORE_BASE + UKE_SPMI_CORE_APID_MAP + (i * 4U));
    if (((Entry >> 8U) & 0x0FFFU) == UKE_EUSB2_PPID) {
      UINT32 Owner = MmioRead32 (UKE_SPMI_CNFG_BASE + (i * 4U)) & 0x07U;
      if (Owner == 0U) {
        Apid = i;
        break;
      }
    }
  }

  mUsbTel.RepeaterApid = Apid;
  if (Apid == 0xFFFFFFFFU) {
    return;
  }

  /* Reset PM7550BA eUSB2 repeater (EN_CTL1 bit 7: 0 -> 1) to clear XBL/ABL Device mode latch. */
  if (!SpmiUpdateBits8 (Apid, UKE_EUSB2_REG_EN_CTL1, 0x80U, 0x00U)) {
    return;
  }
  MicroSecondDelay (200U);
  if (!SpmiUpdateBits8 (Apid, UKE_EUSB2_REG_EN_CTL1, 0x80U, 0x80U)) {
    return;
  }
  MicroSecondDelay (100U);

  for (i = 0U; i < ARRAY_SIZE (mEusb2HostTune); i++) {
    (VOID)SpmiWriteReg8 (Apid, mEusb2HostTune[i].Offset, mEusb2HostTune[i].Value);
  }
  (VOID)SpmiUpdateBits8 (Apid, UKE_EUSB2_REG_HOST_E8, 0x40U, 0x40U);
  (VOID)SpmiUpdateBits8 (Apid, UKE_EUSB2_REG_HOST_ED, 0x40U, 0x40U);

  for (i = 0U; i < 40U; i++) {
    if (SpmiReadReg8 (Apid, UKE_EUSB2_REG_STATUS, &r08) && ((r08 & 0x80U) != 0U)) {
      break;
    }
    MicroSecondDelay (20U);
  }

  (VOID)SpmiReadReg8 (Apid, UKE_EUSB2_REG_STATUS, &r08);
  (VOID)SpmiReadReg8 (Apid, UKE_EUSB2_REG_EN_CTL1, &r46);
  (VOID)SpmiReadReg8 (Apid, UKE_EUSB2_REG_HOST_E8, &rE8);
  (VOID)SpmiReadReg8 (Apid, UKE_EUSB2_REG_HOST_ED, &rED);

  mUsbTel.RepeaterReg08      = r08;
  mUsbTel.RepeaterReg46      = r46;
  mUsbTel.RepeaterRegE8      = rE8;
  mUsbTel.RepeaterRegED      = rED;
  mUsbTel.RepeaterConfigured = ((r46 & 0x80U) != 0U) ? 1U : 0U;
}

STATIC
VOID
Eusb2PhyUpdateBits (
  IN UINTN  Addr,
  IN UINT32 Mask,
  IN UINT32 Val
  )
{
  UINT32 Cur = MmioRead32 (Addr);
  MmioWrite32 (Addr, (Cur & ~Mask) | (Val & Mask));
  MemoryFence ();
}

STATIC
VOID
EnsureSnpsEusb2PhyHost (
  VOID
  )
{
  /* 1. Reset SNPS eUSB2 HSPHY block via GCC_QUSB2PHY_PRIM_BCR (0x00112000). */
  MmioOr32 (UKE_GCC_QUSB2PHY_PRIM_BCR, BIT0);
  MemoryFence ();
  MicroSecondDelay (150U);
  MmioAnd32 (UKE_GCC_QUSB2PHY_PRIM_BCR, ~BIT0);
  MemoryFence ();
  MicroSecondDelay (20U);

  /* 2. Assert POR and initialize base control registers (38.4 MHz ref_clk, Host mode). */
  Eusb2PhyUpdateBits (UKE_EUSB2_PHY_RESET_CTRL,    0x02U, 0x02U);
  Eusb2PhyUpdateBits (UKE_EUSB2_PHY_UTMI_CTRL0,    0x02U, 0x02U);
  Eusb2PhyUpdateBits (UKE_EUSB2_PHY_USB_PHY_CTRL0, 0x09U, 0x09U);
  Eusb2PhyUpdateBits (UKE_EUSB2_PHY_RAP_CTRL,      0x04U, 0x04U);
  Eusb2PhyUpdateBits (UKE_EUSB2_PHY_MODE_CTRL,     0x40U, 0x00U);
  Eusb2PhyUpdateBits (UKE_EUSB2_PHY_MISC_CTRL,     0x01U, 0x01U);

  /* 3. 38.4 MHz reference clock PLL divider tuning (verified on Pad 7 SM7675). */
  Eusb2PhyUpdateBits (UKE_EUSB2_PHY_USB_PHY_CTRL0, 0x70U, 0x40U);
  Eusb2PhyUpdateBits (UKE_EUSB2_PHY_FSEL_CTRL0,    0xFFU, 0xC8U);
  Eusb2PhyUpdateBits (UKE_EUSB2_PHY_FSEL_CTRL1,    0xFFU, 0x00U);

  /* 4. Analog / PHY tuning + Pad 7 DTS param-override-seq (0x58 = 0x00). */
  Eusb2PhyUpdateBits (UKE_EUSB2_PHY_USB_PHY_CTRL1, 0xFEU, 0x02U);
  Eusb2PhyUpdateBits (UKE_EUSB2_PHY_CFG_CTRL4,     0xFFU, 0x21U);
  Eusb2PhyUpdateBits (UKE_EUSB2_PHY_CFG_CTRL5,     0xDFU, 0x50U);
  Eusb2PhyUpdateBits (UKE_EUSB2_PHY_CFG_CTRL6,     0x07U, 0x00U);
  Eusb2PhyUpdateBits (UKE_EUSB2_PHY_CFG_CTRL3,     0x10U, 0x10U);
  Eusb2PhyUpdateBits (UKE_EUSB2_PHY_CFG_CTRL9,     0x7FU, 0x48U);
  Eusb2PhyUpdateBits (UKE_EUSB2_PHY_CFG_CTRL8,     0xF8U, 0x18U);
  MmioWrite32 (UKE_EUSB2_PHY_USB_PHY_CTRL1, 0x00U);
  MemoryFence ();

  /* 5. Select Host mode (CTRL0 bit 1 = 1, bit 2 = 0) and release POR. */
  Eusb2PhyUpdateBits (UKE_EUSB2_PHY_CFG_CTRL3,     0x0CU, 0x0CU);
  Eusb2PhyUpdateBits (UKE_EUSB2_PHY_USB_PHY_CFG,   0x01U, 0x01U);
  Eusb2PhyUpdateBits (UKE_EUSB2_PHY_USB_PHY_CTRL0, 0x02U, 0x02U);
  Eusb2PhyUpdateBits (UKE_EUSB2_PHY_USB_PHY_CTRL0, 0x04U, 0x00U);
  Eusb2PhyUpdateBits (UKE_EUSB2_PHY_UTMI_CTRL0,    0x02U, 0x00U);
  Eusb2PhyUpdateBits (UKE_EUSB2_PHY_CFG_CTRL3,     0x08U, 0x00U);
  Eusb2PhyUpdateBits (UKE_EUSB2_PHY_RESET_CTRL,    0x02U, 0x00U);
  MicroSecondDelay (100U);

  /* 6. Pulse DWC3 USB2 PHY soft reset (GUSB2PHYCFG bit 31) and keep SUSPHY/ENBLSLPM disabled. */
  MmioOr32 (DWC3_GUSB2PHYCFG_ADDR, BIT31);
  MemoryFence ();
  MicroSecondDelay (100U);
  MmioAnd32 (DWC3_GUSB2PHYCFG_ADDR, ~(BIT31 | BIT8 | BIT6));
  MemoryFence ();
  MicroSecondDelay (100U);
}

STATIC
VOID
EnsureTcsrAndGpio122 (
  VOID
  )
{
  MmioOr32 (UKE_TCSR_USB2_CLKREF_EN, BIT0);
  MmioOr32 (UKE_TCSR_USB3_CLKREF_EN, BIT0);
  MmioWrite32 (UKE_TLMM_GPIO122_CFG, UKE_TLMM_GPIO122_USB_PS);
  MemoryFence ();

  mUsbTel.TcsrUsb2   = MmioRead32 (UKE_TCSR_USB2_CLKREF_EN);
  mUsbTel.TcsrUsb3   = MmioRead32 (UKE_TCSR_USB3_CLKREF_EN);
  mUsbTel.Gpio122Cfg = MmioRead32 (UKE_TLMM_GPIO122_CFG);
}

STATIC
BOOLEAN
WaitRegMask (
  IN UINTN  Address,
  IN UINT32 Mask,
  IN UINT32 Expected,
  IN UINT32 TimeoutUs
  )
{
  UINT32 ElapsedUs;

  for (ElapsedUs = 0; ElapsedUs <= TimeoutUs; ElapsedUs += 100U) {
    if ((MmioRead32 (Address) & Mask) == Expected) {
      return TRUE;
    }
    MicroSecondDelay (100U);
  }

  return (MmioRead32 (Address) & Mask) == Expected;
}

STATIC
VOID
EnsureQmpUsb3Phy (
  VOID
  )
{
  UINT32 PcsBefore;
  UINTN  Index;

  /* Ensure GCC USB3 PHY GDSC + clocks are active before reading QMP registers */
  MmioAnd32 (UKE_GCC_USB3_PHY_GDSCR, ~BIT0);
  (VOID)WaitRegMask (UKE_GCC_USB3_PHY_CFG_GDSCR, BIT16, BIT16, 10000U);
  MmioWrite32 (UKE_GCC_USB3_PHY_AUX_CFG, 0U);
  MmioOr32 (UKE_GCC_USB3_PHY_AUX_CMD, BIT0);
  (VOID)WaitRegMask (UKE_GCC_USB3_PHY_AUX_CMD, BIT0, 0U, 5000U);
  MmioOr32 (UKE_GCC_USB3_PHY_AUX_CBCR, BIT0);
  MmioOr32 (UKE_GCC_USB3_PHY_COM_AUX, BIT0);
  MmioWrite32 (UKE_GCC_USB3_PHY_PIPE_MUX, 0U);
  MmioOr32 (UKE_GCC_USB3_PHY_PIPE_CBCR, BIT0);
  MemoryFence ();

  PcsBefore = MmioRead32 (UKE_QMP_PCS_STATUS);
  mUsbTel.QmpPcsBefore = PcsBefore;
  if ((PcsBefore & UKE_QMP_PCS_PHYSTATUS_BIT) == 0U) {
    mUsbTel.QmpPcsAfter = PcsBefore;
    return;
  }

  /* Assert & deassert QMP PHY block resets, then run Pad 7 DTS init sequence */
  MmioOr32 (UKE_GCC_USB3_DP_PHY_BCR, BIT0);
  MmioOr32 (UKE_GCC_USB3_PHY_BCR, BIT0);
  MicroSecondDelay (20U);
  MmioAnd32 (UKE_GCC_USB3_DP_PHY_BCR, ~BIT0);
  MmioAnd32 (UKE_GCC_USB3_PHY_BCR, ~BIT0);
  MicroSecondDelay (20U);

  MmioWrite32 (UKE_QMP_COM_SW_RESET, 0x00U);
  MmioWrite32 (UKE_QMP_COM_PHY_MODE_CTRL, 0x01U); /* USB3-only mode */
  MmioWrite32 (UKE_QMP_PCS_PWR_DWN_CTRL, 0x01U);
  MmioWrite32 (UKE_QMP_PCS_SW_RESET, 0x01U);
  MemoryFence ();

  for (Index = 0; Index < ARRAY_SIZE (mQmpUsb3InitSeq); Index++) {
    MmioWrite32 (UKE_QMP_PHY_BASE + mQmpUsb3InitSeq[Index].Offset, mQmpUsb3InitSeq[Index].Value);
  }
  MemoryFence ();

  MmioWrite32 (UKE_QMP_PCS_SW_RESET, 0x00U);
  MmioWrite32 (UKE_QMP_PCS_START_CTRL, 0x03U);
  MemoryFence ();

  (VOID)WaitRegMask (UKE_QMP_PCS_STATUS, UKE_QMP_PCS_PHYSTATUS_BIT, 0U, 10000U);
  mUsbTel.QmpInitRan  = 1U;
  mUsbTel.QmpPcsAfter = MmioRead32 (UKE_QMP_PCS_STATUS);
}

STATIC
EFI_STATUS
CacheProtocolsAndClockIds (
  VOID
  )
{
  UINTN      Index;
  EFI_STATUS Status;

  if (mClockProtocol == NULL) {
    (VOID)gBS->LocateProtocol (&gEfiClockProtocolGuid, NULL, (VOID **)&mClockProtocol);
  }
  if (mUsbConfig == NULL) {
    (VOID)gBS->LocateProtocol (&mQcomUsbConfigProtocolGuid, NULL, (VOID **)&mUsbConfig);
  }
  if ((mClockProtocol == NULL) || (mUsbConfig == NULL) || (mUsbConfig->ConfigUsb == NULL)) {
    return EFI_NOT_READY;
  }

  if (!mIdsCached) {
    mGdscDomainId = 0;
    Status = mClockProtocol->GetClockPowerDomainID (mClockProtocol, "gcc_usb30_prim_gdsc", &mGdscDomainId);
    mHasGdscDomainId = !EFI_ERROR (Status);

    for (Index = 0; Index < ARRAY_SIZE (mPrimaryClocks); Index++) {
      mPrimaryClockIds[Index] = 0;
      Status = mClockProtocol->GetClockID (mClockProtocol, mPrimaryClocks[Index], &mPrimaryClockIds[Index]);
      mHasPrimaryClockIds[Index] = !EFI_ERROR (Status);
    }
    mIdsCached = TRUE;
  }

  return EFI_SUCCESS;
}

STATIC
VOID
EnableCachedPowerAndClocks (
  VOID
  )
{
  UINTN Index;

  if (mClockProtocol == NULL) {
    return;
  }

  if (mHasGdscDomainId) {
    (VOID)mClockProtocol->EnableClockPowerDomain (mClockProtocol, mGdscDomainId);
  }

  for (Index = 0; Index < ARRAY_SIZE (mPrimaryClockIds); Index++) {
    if (mHasPrimaryClockIds[Index]) {
      (VOID)mClockProtocol->EnableClock (mClockProtocol, mPrimaryClockIds[Index]);
    }
  }
}

STATIC
VOID
HaltUsbController (
  VOID
  )
{
  if ((MmioRead32 (DWC3_DCTL_ADDR) & DWC3_DCTL_RUN_STOP) != 0U) {
    MmioAnd32 (DWC3_DCTL_ADDR, ~DWC3_DCTL_RUN_STOP);
    (VOID)WaitRegMask (DWC3_DSTS_ADDR, DWC3_DSTS_DEVCTRLHLT, DWC3_DSTS_DEVCTRLHLT, 20000U);
  }
  if ((MmioRead32 (XHCI_USBCMD_ADDR) & XHCI_USBCMD_RS) != 0U) {
    MmioAnd32 (XHCI_USBCMD_ADDR, ~XHCI_USBCMD_RS);
    (VOID)WaitRegMask (XHCI_USBSTS_ADDR, XHCI_USBSTS_HCH, XHCI_USBSTS_HCH, 20000U);
  }
}

STATIC
VOID
SwitchPipeClkToUtmiFallback (
  VOID
  )
{
  MmioOr32 (QSCRATCH_GENERAL_CFG_ADDR, QSCRATCH_PIPE_UTMI_CLK_DIS);
  MicroSecondDelay (100U);
  MmioOr32 (QSCRATCH_GENERAL_CFG_ADDR, QSCRATCH_PIPE_UTMI_CLK_SEL);
  MmioAnd32 (QSCRATCH_GENERAL_CFG_ADDR, ~QSCRATCH_PIPE_CLK_MUX_CLR);
  MicroSecondDelay (100U);
  MmioAnd32 (QSCRATCH_GENERAL_CFG_ADDR, ~QSCRATCH_PIPE_UTMI_CLK_DIS);
  mUsbTel.UtmiFallbackUsed = 1U;
}

STATIC
VOID
EnsureDwc3HostMode (
  VOID
  )
{
  UINT32 Gctl;

  Gctl = MmioRead32 (DWC3_GCTL_ADDR);
  if ((Gctl & DWC3_GCTL_PRTCAPDIR_MASK) != DWC3_GCTL_PRTCAP_HOST) {
    Gctl = (Gctl & ~DWC3_GCTL_PRTCAPDIR_MASK) | DWC3_GCTL_PRTCAP_HOST;
  }
  Gctl |= (DWC3_GCTL_DSBLCLKGTNG | DWC3_GCTL_U2EXIT_LFPS);
  MmioWrite32 (DWC3_GCTL_ADDR, Gctl);

  MmioWrite32 (DWC3_GRXTHRCFG_ADDR, 0U);
  MmioAnd32 (DWC3_GUSB2PHYCFG_ADDR, ~(BIT8 | BIT6));
  MmioOr32 (DWC3_GUSB3PIPECTL_ADDR, (BIT10 | BIT27));

  /* Mask and clear Qualcomm QSCRATCH pwr_event_irq (GSI 0xA2) so inbox USBXHCI never sees wrapper events. */
  MmioWrite32 (QSCRATCH_PWR_EVNT_IRQ_MASK, 0U);
  {
    UINT32 PwrStat = MmioRead32 (QSCRATCH_PWR_EVNT_IRQ_STAT);
    if (PwrStat != 0U) {
      MmioWrite32 (QSCRATCH_PWR_EVNT_IRQ_STAT, PwrStat);
    }
  }
}

STATIC
BOOLEAN
IsUsbHostStateClean (
  VOID
  )
{
  UINT32 Gctl;

  Gctl = MmioRead32 (DWC3_GCTL_ADDR);
  if ((Gctl & DWC3_GCTL_PRTCAPDIR_MASK) != DWC3_GCTL_PRTCAP_HOST) {
    return FALSE;
  }
  if ((Gctl & (DWC3_GCTL_DSBLCLKGTNG | DWC3_GCTL_U2EXIT_LFPS)) !=
      (DWC3_GCTL_DSBLCLKGTNG | DWC3_GCTL_U2EXIT_LFPS)) {
    return FALSE;
  }
  if (MmioRead32 (DWC3_GRXTHRCFG_ADDR) != 0U) {
    return FALSE;
  }
  if ((MmioRead32 (DWC3_DCTL_ADDR) & DWC3_DCTL_RUN_STOP) != 0U) {
    return FALSE;
  }
  if ((MmioRead32 (DWC3_GUSB2PHYCFG_ADDR) & (BIT8 | BIT6)) != 0U) {
    return FALSE;
  }
  if ((MmioRead32 (DWC3_GUSB3PIPECTL_ADDR) & (BIT10 | BIT27)) != (BIT10 | BIT27)) {
    return FALSE;
  }
  if ((MmioRead32 (XHCI_USBCMD_ADDR) & XHCI_USBCMD_RS) != 0U) {
    return FALSE;
  }
  if ((MmioRead32 (XHCI_USBSTS_ADDR) & XHCI_USBSTS_CNR) != 0U) {
    return FALSE;
  }
  return TRUE;
}

STATIC
BOOLEAN
VerifyOrResetXhciReady (
  IN BOOLEAN AllowPipeUtmiFallback
  )
{
  BOOLEAN Ready;

  (VOID)WaitRegMask (XHCI_USBSTS_ADDR, XHCI_USBSTS_CNR, 0U, 50000U);

  MmioOr32 (XHCI_USBCMD_ADDR, XHCI_USBCMD_HCRST);
  Ready = WaitRegMask (XHCI_USBCMD_ADDR, XHCI_USBCMD_HCRST, 0U, 100000U) &&
          WaitRegMask (XHCI_USBSTS_ADDR, XHCI_USBSTS_CNR, 0U, 100000U);

  if (!Ready && AllowPipeUtmiFallback) {
    SwitchPipeClkToUtmiFallback ();
    MmioOr32 (DWC3_GCTL_ADDR, DWC3_GCTL_CORESOFTRESET);
    MicroSecondDelay (1000U);
    MmioAnd32 (DWC3_DCTL_ADDR, ~DWC3_DCTL_RUN_STOP);
    MmioAnd32 (DWC3_GCTL_ADDR, ~DWC3_GCTL_CORESOFTRESET);
    EnsureDwc3HostMode ();

    MmioOr32 (XHCI_USBCMD_ADDR, XHCI_USBCMD_HCRST);
    Ready = WaitRegMask (XHCI_USBCMD_ADDR, XHCI_USBCMD_HCRST, 0U, 100000U) &&
            WaitRegMask (XHCI_USBSTS_ADDR, XHCI_USBSTS_CNR, 0U, 100000U);
  }

  HaltUsbController ();
  EnsureDwc3HostMode ();
  return Ready;
}

STATIC
VOID
PatchPilCfgForModemA (
  IN OUT UINT8   *CfgBuf,
  IN     BOOLEAN ClearPreImage
  )
{
  STATIC CONST CHAR16 ModemLabel[] = L"modem_a";

  gBS->SetMem (CfgBuf + UKE_PIL_CFG_PARTI_LABEL_OFF, 64U, 0);
  gBS->CopyMem (CfgBuf + UKE_PIL_CFG_PARTI_LABEL_OFF, (VOID *)ModemLabel, sizeof (ModemLabel));
  gBS->SetMem (CfgBuf + UKE_PIL_CFG_ROOT_GUID_OFF, 16U, 0);
  gBS->SetMem (CfgBuf + UKE_PIL_CFG_PARTI_GUID_OFF, 16U, 0);
  if (ClearPreImage) {
    gBS->SetMem (CfgBuf + UKE_PIL_CFG_PRE_IMAGE_OFF, 64U, 0);
  }
}

STATIC
UINTN
AppendAsciiStr (
  OUT CHAR8       *Dst,
  IN  UINTN       Pos,
  IN  UINTN       Cap,
  IN  CONST CHAR8 *Str
  )
{
  while ((*Str != '\0') && (Pos + 1U < Cap)) {
    Dst[Pos++] = *Str++;
  }
  return Pos;
}

STATIC
UINTN
AppendHex32 (
  OUT CHAR8  *Dst,
  IN  UINTN  Pos,
  IN  UINTN  Cap,
  IN  UINT32 Val
  )
{
  STATIC CONST CHAR8 Hex[] = "0123456789abcdef";
  INTN Shift;
  for (Shift = 28; Shift >= 0; Shift -= 4) {
    if (Pos + 1U >= Cap) {
      break;
    }
    Dst[Pos++] = Hex[(Val >> Shift) & 0xFU];
  }
  return Pos;
}

STATIC
UINTN
ScanMemForSubstr (
  IN CONST UINT8 *Buf,
  IN UINTN       Len,
  IN CONST CHAR8 *Needle,
  IN UINTN       NeedleLen
  )
{
  UINTN i, j;
  if (Len < NeedleLen) {
    return Len;
  }
  for (i = 0; i <= Len - NeedleLen; i++) {
    for (j = 0; j < NeedleLen; j++) {
      if (Buf[i + j] != (UINT8)Needle[j]) {
        break;
      }
    }
    if (j == NeedleLen) {
      return i;
    }
  }
  return Len;
}

STATIC
VOID
CaptureAndPublishPilLog (
  IN UINT32 BlkCount,
  IN UINT32 FsCount,
  IN UINT32 FoundAdspFs,
  IN UINT32 Steps,
  IN UINT32 DtbSt,
  IN UINT32 AdspSt
  )
{
  CHAR8        Out[1024];
  UINTN        Pos = 0;
  UINTN        i;
  CONST UINT8  *Regions[2] = { (CONST UINT8 *)(UINTN)0xA7605000ULL, (CONST UINT8 *)(UINTN)0x81CE4000ULL };
  CONST UINTN  Sizes[2]    = { 0x8000U, 0x10000U };
  CONST CHAR8  *Names[2]   = { " LOGBUF:", " UEFILOG:" };
  UINTN        r;

  gBS->SetMem (Out, sizeof (Out), 0);
  Pos = AppendAsciiStr (Out, Pos, sizeof (Out), "BLK=");
  Pos = AppendHex32 (Out, Pos, sizeof (Out), BlkCount);
  Pos = AppendAsciiStr (Out, Pos, sizeof (Out), " FS=");
  Pos = AppendHex32 (Out, Pos, sizeof (Out), FsCount);
  Pos = AppendAsciiStr (Out, Pos, sizeof (Out), " ADSPFS=");
  Pos = AppendHex32 (Out, Pos, sizeof (Out), FoundAdspFs);
  Pos = AppendAsciiStr (Out, Pos, sizeof (Out), " ST=");
  Pos = AppendHex32 (Out, Pos, sizeof (Out), Steps);
  Pos = AppendAsciiStr (Out, Pos, sizeof (Out), " DTB=");
  Pos = AppendHex32 (Out, Pos, sizeof (Out), DtbSt);
  Pos = AppendAsciiStr (Out, Pos, sizeof (Out), " ADSP=");
  Pos = AppendHex32 (Out, Pos, sizeof (Out), AdspSt);

  for (r = 0; r < 2; r++) {
    UINTN Hit = ScanMemForSubstr (Regions[r], Sizes[r], "pil-", 4);
    if (Hit >= Sizes[r]) {
      Hit = ScanMemForSubstr (Regions[r], Sizes[r], "UkeUsbHostDxe", 13);
    }
    Pos = AppendAsciiStr (Out, Pos, sizeof (Out), Names[r]);
    if (Hit < Sizes[r]) {
      UINTN Start = (Hit > 32U) ? (Hit - 32U) : 0U;
      UINTN Limit = Sizes[r];
      UINTN Copied = 0;
      for (i = Start; (i < Limit) && (Copied < 380U) && (Pos + 1U < sizeof (Out)); i++) {
        UINT8 c = Regions[r][i];
        if (c == 0) {
          continue;
        }
        Out[Pos++] = (c >= 0x20U && c < 0x7FU) ? (CHAR8)c : '|';
        Copied++;
      }
    } else {
      Pos = AppendAsciiStr (Out, Pos, sizeof (Out), "NO_MATCH");
    }
  }

  if (gRT != NULL && Pos > 0) {
    (VOID)gRT->SetVariable (
                 L"UkePilLog",
                 &mUkePogoVarGuid,
                 EFI_VARIABLE_BOOTSERVICE_ACCESS | EFI_VARIABLE_RUNTIME_ACCESS,
                 Pos,
                 Out
                 );
  }
}

STATIC
VOID
ProbeAndConnectStorage (
  OUT UINT32 *OutBlkCount,
  OUT UINT32 *OutFsCount,
  OUT UINT32 *OutFoundAdspFs
  )
{
  EFI_HANDLE *Handles = NULL;
  UINTN       Count = 0;
  UINTN       i;

  *OutBlkCount    = 0U;
  *OutFsCount     = 0U;
  *OutFoundAdspFs = 0xFFFFFFFFU;

  if (!EFI_ERROR (gBS->LocateHandleBuffer (ByProtocol, &gEfiBlockIoProtocolGuid, NULL, &Count, &Handles)) && Handles != NULL) {
    *OutBlkCount = (UINT32)Count;
    for (i = 0; i < Count; i++) {
      (VOID)gBS->ConnectController (Handles[i], NULL, NULL, TRUE);
    }
    gBS->FreePool (Handles);
    Handles = NULL;
  }

  Count = 0;
  if (!EFI_ERROR (gBS->LocateHandleBuffer (ByProtocol, &gEfiSimpleFileSystemProtocolGuid, NULL, &Count, &Handles)) && Handles != NULL) {
    *OutFsCount = (UINT32)Count;
    for (i = 0; i < Count; i++) {
      EFI_SIMPLE_FILE_SYSTEM_PROTOCOL *Fs = NULL;
      EFI_FILE_PROTOCOL               *Root = NULL;
      EFI_FILE_PROTOCOL               *File = NULL;
      if (!EFI_ERROR (gBS->HandleProtocol (Handles[i], &gEfiSimpleFileSystemProtocolGuid, (VOID **)&Fs)) && Fs != NULL) {
        if (!EFI_ERROR (Fs->OpenVolume (Fs, &Root)) && Root != NULL) {
          if (*OutFoundAdspFs == 0xFFFFFFFFU &&
              !EFI_ERROR (Root->Open (Root, &File, L"\\image\\adsp_dtb.mdt", EFI_FILE_MODE_READ, 0)) && File != NULL) {
            EFI_FILE_PROTOCOL *File2 = NULL;
            (VOID)File->Close (File);
            if (!EFI_ERROR (Root->Open (Root, &File2, L"\\image\\adsp.mdt", EFI_FILE_MODE_READ, 0)) && File2 != NULL) {
              (VOID)File2->Close (File2);
              *OutFoundAdspFs = (UINT32)i;
              if (!mModemARecordInstalled) {
                STATIC CONST CHAR16 ModemName[] = L"modem_a";
                VOID *Existing = NULL;
                gBS->SetMem (mModemAPartitionRecord, sizeof (mModemAPartitionRecord), 0);
                gBS->CopyMem (mModemAPartitionRecord + 0x38U, (VOID *)ModemName, sizeof (ModemName));
                if (EFI_ERROR (gBS->HandleProtocol (Handles[i], &mQcomPartitionRecordGuid, &Existing))) {
                  if (!EFI_ERROR (gBS->InstallProtocolInterface (
                                        &Handles[i],
                                        &mQcomPartitionRecordGuid,
                                        EFI_NATIVE_INTERFACE,
                                        mModemAPartitionRecord
                                        ))) {
                    mModemARecordInstalled = TRUE;
                  }
                } else {
                  mModemARecordInstalled = TRUE;
                }
              }
            }
          }
          (VOID)Root->Close (Root);
        }
      }
    }
    gBS->FreePool (Handles);
  }
}

STATIC
VOID
EnsureAdspPilLoaded (
  IN BOOLEAN EmitDebug
  )
{
  EFI_STATUS        Status;
  EFI_STATUS        DtbGetSt   = EFI_NOT_READY;
  EFI_STATUS        DtbLoadSt  = EFI_NOT_READY;
  EFI_STATUS        AdspGetSt  = EFI_NOT_READY;
  EFI_STATUS        AdspLoadSt = EFI_NOT_READY;
  QCOM_PIL_PROTOCOL *Pil = NULL;
  UINT8             DtbCfg[UKE_PIL_CFG_SIZE];
  UINT8             AdspCfg[UKE_PIL_CFG_SIZE];
  UINT32            Steps = 0U;
  UINT32            BlkCount = 0U, FsCount = 0U, FoundAdspFs = 0xFFFFFFFFU;

  if (mAdspPilAttempted) {
    return;
  }
  mAdspPilAttempted = TRUE;

  ProbeAndConnectStorage (&BlkCount, &FsCount, &FoundAdspFs);

  Status = gBS->LocateProtocol (&mQcomPilProtocolGuid, NULL, (VOID **)&Pil);
  mUsbTel.AdspPilLocateSt = (UINT32)Status;
  if (EFI_ERROR (Status) || (Pil == NULL) || (Pil->ProcessPilImageExt == NULL) || (Pil->GetCfgByName == NULL)) {
    if (EmitDebug) {
      DEBUG ((EFI_D_ERROR, "UkeUsbHostDxe: PIL locate failed: %r\n", Status));
    }
    CaptureAndPublishPilLog (BlkCount, FsCount, FoundAdspFs, Steps, (UINT32)DtbLoadSt, (UINT32)AdspLoadSt);
    PublishUsbTelemetry ();
    return;
  }

  Steps |= 0x1U;
  if (mModemARecordInstalled) { Steps |= 0x20U; }
  gBS->SetMem (DtbCfg, sizeof (DtbCfg), 0);
  gBS->SetMem (AdspCfg, sizeof (AdspCfg), 0);

  DtbGetSt = Pil->GetCfgByName (L"FULL_ADSP_DTB", DtbCfg);
  if (!EFI_ERROR (DtbGetSt)) {
    Steps |= 0x2U;
    PatchPilCfgForModemA (DtbCfg, FALSE);
    DtbLoadSt = Pil->ProcessPilImageExt (DtbCfg);
    if (!EFI_ERROR (DtbLoadSt)) {
      Steps |= 0x4U;
    }
  }

  AdspGetSt = Pil->GetCfgByName (L"FULL_ADSP", AdspCfg);
  if (!EFI_ERROR (AdspGetSt)) {
    Steps |= 0x8U;
    PatchPilCfgForModemA (AdspCfg, !EFI_ERROR (DtbLoadSt));
    AdspLoadSt = Pil->ProcessPilImageExt (AdspCfg);
    if (!EFI_ERROR (AdspLoadSt)) {
      Steps |= 0x10U;
    }
  }

  mUsbTel.AdspPilCalled = Steps;
  mUsbTel.AdspPilStatus = ((UINT32)(DtbLoadSt & 0xFFFFU) << 16) | ((UINT32)(AdspLoadSt & 0xFFFFU));
  mUsbTel.AdspPilExtra  = ((UINT32)(DtbGetSt & 0xFFU) << 24) |
                          ((UINT32)(AdspGetSt & 0xFFU) << 16) |
                          ((UINT32)(Pil->Revision & 0xFFFFU));
  if (EmitDebug) {
    DEBUG ((EFI_D_ERROR, "UkeUsbHostDxe: PIL modem_a blk=%u fs=%u adspfs=%u steps=0x%x dtb=%r adsp=%r\n",
      BlkCount, FsCount, FoundAdspFs, Steps, DtbLoadSt, AdspLoadSt));
  }
  CaptureAndPublishPilLog (BlkCount, FsCount, FoundAdspFs, Steps, (UINT32)DtbLoadSt, (UINT32)AdspLoadSt);
  PublishUsbTelemetry ();
}

STATIC
VOID
EnsureUsbVbusSource (
  IN BOOLEAN EmitDebug
  )
{
  EFI_STATUS Status;
  BOOLEAN    VbusOk = FALSE;

  if (mUsbPwrCtrl == NULL) {
    Status = gBS->LocateProtocol (&mQcomUsbPwrCtrlProtocolGuid, NULL, (VOID **)&mUsbPwrCtrl);
    mUsbTel.VbusLocateStatus = (UINT32)Status;
    if (EFI_ERROR (Status) || (mUsbPwrCtrl == NULL)) {
      return;
    }
  } else {
    mUsbTel.VbusLocateStatus = 0U;
  }

  /* Leave PM7550BA/ADSP Type-C hardware DRP in charge of VBUS/VCONN so passive peripherals never latch OTG boost. */
  mUsbTel.VbusEnStatus  = 0x534B4950U;
  mUsbTel.VconnEnStatus = 0x534B4950U;
  if (mUsbPwrCtrl->GetVbusSourceOK != NULL) {
    if (!EFI_ERROR (mUsbPwrCtrl->GetVbusSourceOK (0U, &VbusOk))) {
      mUsbTel.VbusSourceOk = VbusOk ? 1U : 0U;
    }
  }
  if (EmitDebug) {
    DEBUG ((EFI_D_ERROR, "UkeUsbHostDxe: VBUS enSt=0x%x vconnSt=0x%x srcOk=%u\n",
      mUsbTel.VbusEnStatus, mUsbTel.VconnEnStatus, mUsbTel.VbusSourceOk));
  }
}

STATIC
EFI_STATUS
ReenforceUsbHost (
  IN BOOLEAN ForceConfigUsb,
  IN BOOLEAN EmitDebug
  )
{
  EFI_STATUS Status;
  BOOLEAN    NeedConfig;
  BOOLEAN    Ready;

  EnsureUsbPowerRails (EmitDebug);
  EnsureUsbVbusSource (EmitDebug);
  ConfigureUsbSmmuBypass ();
  EnsureTcsrAndGpio122 ();

  Status = CacheProtocolsAndClockIds ();
  if (EFI_ERROR (Status)) {
    ConfigureEusb2RepeaterHost ();
    PublishUsbTelemetry ();
    return Status;
  }

  EnableCachedPowerAndClocks ();
  EnsureQmpUsb3Phy ();
  HaltUsbController ();

  NeedConfig = ForceConfigUsb || !mConfigured || !IsUsbHostStateClean ();
  if (NeedConfig) {
    Status = mUsbConfig->ConfigUsb (mUsbConfig, USB_HOST_MODE_XHCI, USB_CORE_PRIMARY);
    if (EmitDebug && EFI_ERROR (Status)) {
      DEBUG ((EFI_D_ERROR, "UkeUsbHostDxe: ConfigUsb(HOST) failed: %r\n", Status));
    }
    EnableCachedPowerAndClocks ();
    EnsureTcsrAndGpio122 ();
    HaltUsbController ();
    ConfigureEusb2RepeaterHost ();
    EnsureSnpsEusb2PhyHost ();
    EnsureQmpUsb3Phy ();
    HaltUsbController ();
  }

  EnsureDwc3HostMode ();
  Ready = VerifyOrResetXhciReady (NeedConfig);

  if (!Ready && !NeedConfig) {
    Status = mUsbConfig->ConfigUsb (mUsbConfig, USB_HOST_MODE_XHCI, USB_CORE_PRIMARY);
    if (EmitDebug && EFI_ERROR (Status)) {
      DEBUG ((EFI_D_ERROR, "UkeUsbHostDxe: ConfigUsb(HOST) recovery failed: %r\n", Status));
    }
    EnableCachedPowerAndClocks ();
    EnsureTcsrAndGpio122 ();
    HaltUsbController ();
    ConfigureEusb2RepeaterHost ();
    EnsureSnpsEusb2PhyHost ();
    EnsureQmpUsb3Phy ();
    HaltUsbController ();
    EnsureDwc3HostMode ();
    Ready = VerifyOrResetXhciReady (TRUE);
  }

  ConfigureUsbSmmuBypass ();
  EnsureUsbVbusSource (EmitDebug);
  mConfigured = TRUE;

  mUsbTel.Dwc3Gctl    = MmioRead32 (DWC3_GCTL_ADDR);
  mUsbTel.XhciUsbSts  = MmioRead32 (XHCI_USBSTS_ADDR);
  mUsbTel.XhciPortSc1 = MmioRead32 (XHCI_PORTSC1_ADDR);
  mUsbTel.XhciPortSc2 = MmioRead32 (XHCI_PORTSC2_ADDR);
  PublishUsbTelemetry ();

  if (EmitDebug && !Ready) {
    DEBUG ((EFI_D_ERROR, "UkeUsbHostDxe: xHCI HCRST/CNR timeout, USBSTS=0x%08x GCTL=0x%08x\n",
      mUsbTel.XhciUsbSts, mUsbTel.Dwc3Gctl));
  }

  return EFI_SUCCESS;
}

STATIC
VOID
SilenceNonWindowsIpccSignals (
  VOID
  )
{
  STATIC CONST UINT16 Clients[] = { 0x0002U, 0x0003U, 0x0006U, 0x0017U };
  UINT32              Cfg;
  UINT32              Iter;
  UINT32              Cleared = 0U;
  UINTN               c;
  UINT32              Sig;

  /* Explicit clear mode (matches qcom-ipcc / uke_wpss). */
  Cfg = MmioRead32 (UKE_IPCC_CLIENT_CONFIG);
  if ((Cfg & 1U) != 0U) {
    MmioWrite32 (UKE_IPCC_CLIENT_CONFIG, Cfg & ~1U);
  }

  /* Proactively mask & clear ADSP(3), MPSS(2), CDSP(6), TME(0x17) signals so GSI 0x105 never storms Windows. */
  for (c = 0U; c < (sizeof (Clients) / sizeof (Clients[0])); c++) {
    for (Sig = 0U; Sig < 16U; Sig++) {
      UINT32 Enc = ((UINT32)Clients[c] << 16U) | Sig;
      MmioWrite32 (UKE_IPCC_RECV_SIG_DISABLE, Enc);
      MmioWrite32 (UKE_IPCC_RECV_SIG_CLEAR, Enc);
    }
  }

  /* Drain any remaining UEFI-enabled pending IPCC signals (e.g. GlinkDxe/PILDxe) before Windows takes over GIC. */
  for (Iter = 0U; Iter < 64U; Iter++) {
    UINT32 Id = MmioRead32 (UKE_IPCC_RECV_ID);
    if (Id == 0xFFFFFFFFU) {
      break;
    }
    MmioWrite32 (UKE_IPCC_RECV_SIG_DISABLE, Id);
    MmioWrite32 (UKE_IPCC_RECV_SIG_CLEAR, Id);
    Cleared++;
  }

  mUsbTel.AdspPilCalled |= 0x40U | ((Cleared & 0xFFU) << 8U);
}

STATIC
VOID
EFIAPI
OnExitBootServices (
  IN EFI_EVENT Event,
  IN VOID      *Context
  )
{
  (VOID)Event;
  (VOID)Context;

  if (mExitBootServicesHandled) {
    return;
  }
  mExitBootServicesHandled = TRUE;

  (VOID)ReenforceUsbHost (FALSE, FALSE);
  SilenceNonWindowsIpccSignals ();
  PublishUsbTelemetry ();
}

STATIC
VOID
RegisterExitBootServicesEvent (
  IN BOOLEAN MoveToTail
  )
{
  EFI_STATUS Status;
  EFI_EVENT  NewEvent;

  if (MoveToTail && (mExitBootServicesEvent != NULL)) {
    (VOID)gBS->CloseEvent (mExitBootServicesEvent);
    mExitBootServicesEvent = NULL;
  }

  if (mExitBootServicesEvent != NULL) {
    return;
  }

  NewEvent = NULL;
  Status = gBS->CreateEventEx (
                  EVT_NOTIFY_SIGNAL,
                  TPL_CALLBACK,
                  OnExitBootServices,
                  NULL,
                  &gEfiEventExitBootServicesGuid,
                  &NewEvent
                  );
  if (!EFI_ERROR (Status)) {
    mExitBootServicesEvent = NewEvent;
  }
}

STATIC
VOID
EFIAPI
OnReadyToBoot (
  IN EFI_EVENT Event,
  IN VOID      *Context
  )
{
  (VOID)Event;
  (VOID)Context;

  if (mProtocolNotifyEvent != NULL) {
    (VOID)gBS->CloseEvent (mProtocolNotifyEvent);
    mProtocolNotifyEvent = NULL;
  }

  EnsurePogoPowerRails (TRUE);
  EnsureAdspPilLoaded (TRUE);
  (VOID)ReenforceUsbHost (TRUE, TRUE);
  RegisterExitBootServicesEvent (TRUE);
}

STATIC
VOID
EFIAPI
OnProtocolNotify (
  IN EFI_EVENT Event,
  IN VOID      *Context
  )
{
  (VOID)Event;
  (VOID)Context;

  EnsurePogoPowerRails (TRUE);
  if (!EFI_ERROR (ReenforceUsbHost (TRUE, TRUE)) && (mProtocolNotifyEvent != NULL)) {
    (VOID)gBS->CloseEvent (mProtocolNotifyEvent);
    mProtocolNotifyEvent = NULL;
  }
}

EFI_STATUS
EFIAPI
UkeUsbHostEntryPoint (
  IN EFI_HANDLE       ImageHandle,
  IN EFI_SYSTEM_TABLE *SystemTable
  )
{
  EFI_STATUS Status;

  (VOID)ImageHandle;
  (VOID)SystemTable;

  EnsurePogoPowerRails (TRUE);
  Status = ReenforceUsbHost (TRUE, TRUE);
  if (Status == EFI_NOT_READY) {
    Status = gBS->CreateEvent (
                    EVT_NOTIFY_SIGNAL,
                    TPL_CALLBACK,
                    OnProtocolNotify,
                    NULL,
                    &mProtocolNotifyEvent
                    );
    if (!EFI_ERROR (Status)) {
      (VOID)gBS->RegisterProtocolNotify (
                   &mQcomUsbConfigProtocolGuid,
                   mProtocolNotifyEvent,
                   &mProtocolNotifyReg
                   );
    }
  }

  (VOID)gBS->CreateEventEx (
               EVT_NOTIFY_SIGNAL,
               TPL_CALLBACK,
               OnReadyToBoot,
               NULL,
               &gEfiEventReadyToBootGuid,
               &mReadyToBootEvent
               );

  RegisterExitBootServicesEvent (FALSE);
  return EFI_SUCCESS;
}
