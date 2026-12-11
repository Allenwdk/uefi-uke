FILE FREEFORM = 7E374E25-8E01-4FEE-87F2-390C23C606CD {
  SECTION RAW = Palawan/APIC.aml
# SECTION RAW = Palawan/BERT.aml
# SECTION RAW = Palawan/CSRT.aml
!if $(ENABLE_SECUREBOOT) == 0
# SECTION RAW = Palawan/DBG2.aml
!endif
  SECTION RAW = Palawan/DSDT_minimal.aml
  SECTION RAW = ukePkg/Acpi/UkeSsdtEmpty.aml
  SECTION RAW = ukePkg/Acpi/UkePeripherals.aml
  SECTION RAW = ukePkg/Acpi/UkeUsb.aml
  SECTION RAW = ukePkg/Acpi/UkeUfs.aml
  # CPU CPPC and optional ACPI-native WFI for the eight Palawan ACPI0007 devices.
  SECTION RAW = ukePkg/Acpi/UkeCpuCppc_amu.aml
  SECTION RAW = ukePkg/Acpi/PPTT.aml
  SECTION RAW = Palawan/FACP.aml
# SECTION RAW = Palawan/FPDT.aml
  SECTION RAW = Palawan/GTDT.aml
# SECTION RAW = Palawan/IORT.aml
# SECTION RAW = Palawan/MCFG.aml
# SECTION RAW = Palawan/MSDM.aml
# SECTION RAW = Palawan/SPCR.aml
  SECTION UI = "AcpiTables"
}
