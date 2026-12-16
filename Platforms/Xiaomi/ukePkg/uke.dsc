##
#
#  Copyright (c) 2011 - 2022, ARM Limited. All rights reserved.
#  Copyright (c) 2014, Linaro Limited. All rights reserved.
#  Copyright (c) 2015 - 2020, Intel Corporation. All rights reserved.
#  Copyright (c) 2018, Bingxing Wang. All rights reserved.
#  Copyright (c) Microsoft Corporation.
#
#  SPDX-License-Identifier: BSD-2-Clause-Patent
#
##

################################################################################
#
# Defines Section - statements that will be processed to create a Makefile.
#
################################################################################
[Defines]
  PLATFORM_NAME                  = uke
  PLATFORM_GUID                  = 8A4259A8-F7EB-4D0F-9F12-70784D12B1C2
  PLATFORM_VERSION               = 0.1
  DSC_SPECIFICATION              = 0x00010005
  OUTPUT_DIRECTORY               = Build/ukePkg
  SUPPORTED_ARCHITECTURES        = AARCH64
  BUILD_TARGETS                  = RELEASE|DEBUG
  SKUID_IDENTIFIER               = DEFAULT
  FLASH_DEFINITION               = ukePkg/uke.fdf
  USE_CUSTOM_DISPLAY_DRIVER      = 0

  #
  # 0 = SM8635
  # 1 = SM7675
  #
  SOC_TYPE                       = 1

!include PalawanPkg/PalawanPkg.dsc.inc

[PcdsFixedAtBuild]
!if $(TARGET) == DEBUG
  # uke: retain only ERROR; suppress WARN and all routine progress traces.
  gEfiMdePkgTokenSpaceGuid.PcdDebugPrintErrorLevel|0x80000000
!endif
  gEfiMdePkgTokenSpaceGuid.PcdPlatformBootTimeOut|0
  gEfiMdeModulePkgTokenSpaceGuid.PcdStatusCodeUseSerial|FALSE
  #
  # DDR Memory
  #
  gArmTokenSpaceGuid.PcdSystemMemoryBase|0x80000000

  #
  # UEFI Stack
  #
  gArmPlatformTokenSpaceGuid.PcdCPUCoresStackBase|0xA760D000
  gArmPlatformTokenSpaceGuid.PcdCPUCorePrimaryStackSize|0x40000

  #
  # SMBIOS
  #
  gSiliciumPkgTokenSpaceGuid.PcdSmbiosSystemManufacturer|"Xiaomi"
  gSiliciumPkgTokenSpaceGuid.PcdSmbiosSystemModel|"Pad 7"
  gSiliciumPkgTokenSpaceGuid.PcdSmbiosSystemRetailModel|"uke"
  gSiliciumPkgTokenSpaceGuid.PcdSmbiosSystemRetailSku|"Pad_7_uke"
  gSiliciumPkgTokenSpaceGuid.PcdSmbiosSystemBoardModel|"Pad 7"

  #
  # Simple Frame Buffer
  #
  gSiliciumPkgTokenSpaceGuid.PcdFrameBufferWidth|3200
  gSiliciumPkgTokenSpaceGuid.PcdFrameBufferHeight|2136
  gSiliciumPkgTokenSpaceGuid.PcdFrameBufferColorDepth|32

  #
  # Platform PEI
  #
  gQcomPkgTokenSpaceGuid.PcdPlatformType|"LA"

  #
  # XBL Protocols
  #
  gQcomPkgTokenSpaceGuid.PcdSchedulerInterfaceAddr|0xA703FD38
  gQcomPkgTokenSpaceGuid.PcdDtbExtensionAddr|0xA703F0E8

[LibraryClasses]
  #
  # Memory Libraries
  #
  MemoryMapLib|ukePkg/Library/MemoryMapLib/MemoryMapLib.inf

  #
  # QCOM Libraries
  #
  ConfigurationMapLib|ukePkg/Library/ConfigurationMapLib/ConfigurationMapLib.inf

[LibraryClasses.common.DXE_RUNTIME_DRIVER]
  # Keep reset and status reporting independent of the boot-time console.
  DebugLib|MdePkg/Library/BaseDebugLibNull/BaseDebugLibNull.inf
  SerialPortLib|MdePkg/Library/BaseSerialPortLibNull/BaseSerialPortLibNull.inf
  ReportStatusCodeLib|MdePkg/Library/BaseReportStatusCodeLibNull/BaseReportStatusCodeLibNull.inf
  HwResetSystemLib|ukePkg/Library/UkeResetSystemLib/UkeResetSystemLib.inf

[Components]
  ukePkg/Drivers/UkeUsbHostDxe/UkeUsbHostDxe.inf
  ukePkg/Drivers/UkeSlotGuardDxe/UkeSlotGuardDxe.inf
  ukePkg/Drivers/UkePdcWakeDxe/UkePdcWakeDxe.inf
