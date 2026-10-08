#ifndef AURORA_PCI_H
#define AURORA_PCI_H
#include <stdint.h>
uint32_t pci_read32(uint8_t bus, uint8_t slot, uint8_t function, uint8_t offset);
void pci_scan(void);
#endif
