===========
ROADMAP
===========

| This is a list of things that are planned for this fork (in no particular order)
| Please note that the plans listed here are not 100% guaranteed to happen.

PRINTER EMULATION
=============

| Lossless compression for printing results
| (MORE TO COME)

GPU EMULATION
=============

| Vermont Microsystems Image Manager 1024
| Paradise Vga Plus 16 (Already in the project, but it's marked as broken, see the BROKEN DEVICES section in README.rst)
| 3DFX voodoo series
| Diamond Edge 3D (nV1)
| nVIDIA riva 128 series
| nVIDIA riva TNT series
| (MORE TO COME)

NETWORK ADAPTER EMULATION
=============

| Dialup emulation (will still be a passthrough to the host's network adapters)
| Wireless emulation (will still be a passthrough to the host's network adapters)
| (MORE TO COME)

BUG FIXES
=============

| "-serial mouse" not working under Windows 1.0 without copying mouse.drv from Windows 2.0
| Windows 98 freezing and causing screen corruption during Plug and Play detection
| (MORE TO COME)

IMPROVEMENTS
=============

| A new commandline program for easily creating floppy/cd images from folders
| Menu bar for the sdl backend
| Automatic terminal opening/hooking for interfacing with the runtime QEMU commandline when it's otherwise not available
| Gui for launching/managing virtual machines
| Menu option for swapping disks
| Automatic VFIO loading for host device passthrough
| .bin/.cue support in -cdrom
| Shared folders that report themselves as (USB Sticks/CDs/Floppy Disks/Hard drives) to the guest
| Improved help text for devices
| --enable-modules flag support for Windows
| (MORE TO COME)
