#include <stdint.h>
#include <aurora/io.h>
#include <aurora/pci.h>
#include <aurora/terminal.h>

uint32_t pci_read32(uint8_t bus, uint8_t slot, uint8_t function, uint8_t offset) {
    uint32_t address = 0x80000000u |
        ((uint32_t)bus << 16) |
        ((uint32_t)slot << 11) |
        ((uint32_t)function << 8) |
        (offset & 0xFC);
    outl(0xCF8, address);
    return inl(0xCFC);
}

static void scan_function(uint8_t bus, uint8_t slot, uint8_t fn) {
    uint32_t id = pci_read32(bus, slot, fn, 0);
    uint16_t vendor = id & 0xFFFF;
    if (vendor == 0xFFFF) return;

    uint16_t device = (id >> 16) & 0xFFFF;
    uint32_t classreg = pci_read32(bus, slot, fn, 8);
    uint8_t class_code = (classreg >> 24) & 0xFF;
    uint8_t subclass = (classreg >> 16) & 0xFF;

    terminal_write("PCI ");
    terminal_write_dec(bus); terminal_write(":");
    terminal_write_dec(slot); terminal_write(".");
    terminal_write_dec(fn);
    terminal_write(" vendor="); terminal_write_hex(vendor);
    terminal_write(" device="); terminal_write_hex(device);
    terminal_write(" class="); terminal_write_hex(class_code);
    terminal_write(" sub="); terminal_write_hex(subclass);
    terminal_write("\n");
}

void pci_scan(void) {
    terminal_write("\n[Aurora PCI] scanning buses...\n");
    for (uint16_t bus = 0; bus < 256; ++bus) {
        for (uint8_t slot = 0; slot < 32; ++slot) {
            uint32_t id = pci_read32((uint8_t)bus, slot, 0, 0);
            if ((id & 0xFFFF) == 0xFFFF) continue;
            scan_function((uint8_t)bus, slot, 0);
            uint32_t hdr = pci_read32((uint8_t)bus, slot, 0, 0x0C);
            if ((hdr >> 23) & 1) {
                for (uint8_t fn = 1; fn < 8; ++fn) scan_function((uint8_t)bus, slot, fn);
            }
        }
    }
}
