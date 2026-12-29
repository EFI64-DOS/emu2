//
// Created by Jiamei on 2026/12/17.
//

#ifndef EFI64_DOS_EMU2_H
#define EFI64_DOS_EMU2_H

void Emu2ReportError(void);
int Emu2UsesDisplay(void);
void Emu2Reset(void);
extern int v3_enabled;
int Emu2Run(int argc, char **argv);
// Outside the range of DOS process exit codes.
enum { EMU2_REBOOT = 256 };

// Selected at the DOS prompt and shared by all subsequent EXEC children.
enum Emu2Cpu { EMU2_386, EMU2_486SX };
enum Emu2Cpu Emu2GetCpu(void);
void Emu2SetCpu(enum Emu2Cpu cpu);

#endif //EFI64_DOS_EMU2_H
