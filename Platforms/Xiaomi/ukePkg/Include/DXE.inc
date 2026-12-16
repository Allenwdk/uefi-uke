  INF MdeModulePkg/Core/Dxe/DxeMain.inf
  INF MdeModulePkg/Universal/PCD/Dxe/Pcd.inf

  INF Binaries/uke/QcomPkg/Drivers/EnvDxe/EnvDxeEnhanced.inf

  INF MdeModulePkg/Universal/ReportStatusCodeRouter/RuntimeDxe/ReportStatusCodeRouterRuntimeDxe.inf
  INF MdeModulePkg/Universal/StatusCodeHandler/RuntimeDxe/StatusCodeHandlerRuntimeDxe.inf
  INF ArmPkg/Drivers/CpuDxe/CpuDxe.inf
  INF MdeModulePkg/Core/RuntimeDxe/RuntimeDxe.inf
  INF MdeModulePkg/Universal/SecurityStubDxe/SecurityStubDxe.inf

  INF Binaries/uke/QcomPkg/Drivers/ShmBridgeDxe/ShmBridgeDxeLA.inf
  INF Binaries/uke/QcomPkg/Drivers/TzDxe/ScmDxeCompat.inf
  INF Binaries/uke/QcomPkg/Drivers/TzDxe/TzDxeLA.inf
#   INF Binaries/uke/QcomPkg/Drivers/PsStateDxe/PsStateDxe.inf

  INF MdeModulePkg/Universal/WatchdogTimerDxe/WatchdogTimer.inf
  INF MdeModulePkg/Universal/CapsuleRuntimeDxe/CapsuleRuntimeDxe.inf
  INF MdeModulePkg/Universal/Variable/RuntimeDxe/VariableRuntimeDxe.inf
  INF EmbeddedPkg/EmbeddedMonotonicCounter/EmbeddedMonotonicCounter.inf
  INF MdeModulePkg/Universal/ResetSystemRuntimeDxe/ResetSystemRuntimeDxe.inf
  INF EmbeddedPkg/RealTimeClockRuntimeDxe/RealTimeClockRuntimeDxe.inf
  INF EmbeddedPkg/MetronomeDxe/MetronomeDxe.inf
  INF MdeModulePkg/Universal/HiiDatabaseDxe/HiiDatabaseDxe.inf

  INF Binaries/uke/QcomPkg/Drivers/FontDxe/FontDxe.inf
  INF Binaries/uke/QcomPkg/Drivers/QcomWDogDxe/QcomWDogDxe.inf

  INF ArmPkg/Drivers/ArmGicDxe/ArmGicDxe.inf
  INF ArmPkg/Drivers/TimerDxe/TimerDxe.inf

  INF Binaries/uke/QcomPkg/Drivers/ChipInfoDxe/ChipInfoDxe.inf
  INF Binaries/uke/QcomPkg/Drivers/PlatformInfoDxe/PlatformInfoDxe.inf
  INF Binaries/uke/QcomPkg/Drivers/ProjectInfoDxe/ProjectInfoDxe.inf
  INF Binaries/uke/QcomPkg/Drivers/DALSYSDxe/DALSYSDxe.inf
  INF Binaries/uke/QcomPkg/Drivers/HALIOMMUDxe/HALIOMMUDxe.inf
  INF Binaries/uke/QcomPkg/Drivers/HWIODxe/HWIODxe.inf
  INF Binaries/uke/QcomPkg/Drivers/I2CDxe/I2CDxe.inf
  INF Binaries/uke/QcomPkg/Drivers/TLMMDxe/TLMMDxe.inf
  INF Binaries/uke/QcomPkg/Drivers/PmicDxe/PmicDxeLa.inf

  INF MdeModulePkg/Universal/DevicePathDxe/DevicePathDxe.inf
  INF MdeModulePkg/Universal/Disk/DiskIoDxe/DiskIoDxe.inf
  INF MdeModulePkg/Universal/Disk/PartitionDxe/PartitionDxe.inf
  INF FatPkg/EnhancedFatDxe/Fat.inf
  INF MdeModulePkg/Universal/Disk/UnicodeCollation/EnglishDxe/EnglishDxe.inf

  INF Binaries/uke/QcomPkg/Drivers/UFSDxe/UFSDxe.inf
  INF Binaries/uke/QcomPkg/Drivers/CmdDbDxe/CmdDbDxe.inf
  INF Binaries/uke/QcomPkg/Drivers/PwrUtilsDxe/PwrUtilsDxe.inf
  INF Binaries/uke/QcomPkg/Drivers/RpmhDxe/RpmhDxe.inf
  INF Binaries/uke/QcomPkg/Drivers/NpaDxe/NpaDxe.inf
  INF Binaries/uke/QcomPkg/Drivers/ULogDxe/ULogDxe.inf
  INF Binaries/uke/QcomPkg/Drivers/VcsDxe/VcsDxe.inf
  INF Binaries/uke/QcomPkg/Drivers/ClockDxe/ClockDxe.inf
  INF Binaries/uke/QcomPkg/Drivers/SPMIDxe/SPMIDxe.inf
  INF Binaries/uke/QcomPkg/Drivers/ICBDxe/ICBDxe.inf
  INF Binaries/uke/QcomPkg/Drivers/SmemDxe/SmemDxe.inf
  INF MdeModulePkg/Universal/BdsDxe/BdsDxe.inf

  #INF Binaries/uke/QcomPkg/Drivers/RscDxe/RscDxe.inf
  INF Binaries/uke/QcomPkg/Drivers/BatterySecretDxe/ac_slg/OneWireDxe.inf

  INF EmbeddedPkg/SimpleTextInOutSerial/SimpleTextInOutSerial.inf
  INF MdeModulePkg/Universal/PrintDxe/PrintDxe.inf
  INF MdeModulePkg/Universal/Console/ConPlatformDxe/ConPlatformDxe.inf
  INF MdeModulePkg/Universal/Console/ConSplitterDxe/ConSplitterDxe.inf
  INF MdeModulePkg/Universal/Console/GraphicsConsoleDxe/GraphicsConsoleDxe.inf

!if $(USE_CUSTOM_DISPLAY_DRIVER) == 1
  INF Binaries/uke/QcomPkg/Drivers/CPRDxe/CPRDxe.inf
!endif
  INF Binaries/uke/QcomPkg/Drivers/GpiDxe/GpiDxe.inf
  INF Binaries/uke/QcomPkg/Drivers/SPIDxe/SPIDxe.inf
  INF Binaries/uke/QcomPkg/Drivers/HSUartDxe/HSUartDxe.inf
#   INF Binaries/uke/QcomPkg/Drivers/SdccDxe/SdccDxe.inf
  INF Binaries/uke/QcomPkg/Drivers/FeatureEnablerDxe/FeatureEnablerDxe.inf

!if $(USE_CUSTOM_DISPLAY_DRIVER) == 1
  INF Binaries/uke/QcomPkg/Drivers/DisplayDxe/DisplayDxe.inf
!else
  INF SiliciumPkg/Drivers/SimpleFbDxe/SimpleFbDxe.inf
!endif

#   INF Binaries/uke/QcomPkg/Drivers/ButtonsDxe/ButtonsDxe.inf
  INF Binaries/uke/QcomPkg/Drivers/ChargerExDxe/ChargerExDxe.inf
  INF Binaries/uke/QcomPkg/Drivers/IPCCDxe/IPCCDxe.inf
#   INF Binaries/uke/QcomPkg/Drivers/Smp2pDxe/Smp2pDxe.inf
  #INF Binaries/uke/QcomPkg/Drivers/GLinkDxe/GLinkDxe.inf
  INF Binaries/uke/QcomPkg/Drivers/PmicGlinkDxe/PmicGlinkDxe.inf
  INF Binaries/uke/QcomPkg/Drivers/QcomChargerDxe/QcomChargerDxeLA.inf
  INF Binaries/uke/QcomPkg/Drivers/UsbPwrCtrlDxe/UsbPwrCtrlDxe.inf
  INF Binaries/uke/QcomPkg/Drivers/TsensDxe/TsensDxe.inf
  INF Binaries/uke/QcomPkg/Drivers/LimitsDxe/LimitsDxe.inf
  INF Binaries/uke/QcomPkg/Drivers/DDRInfoDxe/DDRInfoDxe.inf
  INF Binaries/uke/QcomPkg/Drivers/UsbfnDwc3Dxe/UsbfnDwc3Dxe.inf
  INF Binaries/uke/QcomPkg/Drivers/XhciPciEmulationDxe/XhciPciEmulationDxe.inf
  INF Binaries/uke/QcomPkg/Drivers/XhciDxe/XhciDxe.inf

  INF MdeModulePkg/Bus/Usb/UsbBusDxe/UsbBusDxe.inf
  INF MdeModulePkg/Bus/Usb/UsbKbDxe/UsbKbDxe.inf
  INF MdeModulePkg/Bus/Usb/UsbMassStorageDxe/UsbMassStorageDxe.inf

  # INF Binaries/uke/QcomPkg/Drivers/UsbMsdDxe/UsbMsdDxe.inf
  # INF Binaries/uke/QcomPkg/Drivers/UsbDeviceDxe/UsbDeviceDxe.inf
  INF Binaries/uke/QcomPkg/Drivers/UsbConfigDxe/UsbConfigDxe.inf
  INF ukePkg/Drivers/UkeUsbHostDxe/UkeUsbHostDxe.inf
  INF ukePkg/Drivers/UkeSlotGuardDxe/UkeSlotGuardDxe.inf
  INF ukePkg/Drivers/UkePdcWakeDxe/UkePdcWakeDxe.inf
  INF Binaries/uke/QcomPkg/Drivers/UsbInitDxe/UsbInitDxe.inf
  INF Binaries/uke/QcomPkg/Drivers/UCDxe/UCDxe.inf
  INF Binaries/uke/QcomPkg/Drivers/RNGDxe/RngDxe.inf
  INF Binaries/uke/QcomPkg/Drivers/PILDxe/PILDxe.inf
  INF Binaries/uke/QcomPkg/Drivers/PILProxyDxe/PILProxyDxe.inf
  INF Binaries/uke/QcomPkg/Drivers/SPSSDxe/SPSSDxe.inf
  INF Binaries/uke/QcomPkg/Drivers/FvUtilsDxe/FvUtilsEnhancedDxe.inf
#   INF Binaries/uke/QcomPkg/Drivers/SSRDxe/SSRDxe.inf
  INF Binaries/uke/QcomPkg/Drivers/RmVmDxe/RmVmDxe.inf
  INF Binaries/uke/QcomPkg/Drivers/ParserDxe/ParserEnhancedDxe.inf
  INF Binaries/uke/QcomPkg/Drivers/SerialPortDxe/SerialPortDxe.inf
