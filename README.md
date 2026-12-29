# EFI64-DOS DOS emulator

Integrates emu2 with the kernel. The [JIT](src/jit.c) handles selected register-only loops. Configure with `-DTRACE_DOSX=ON` to enable DOSX and XMS tracing over serial.

## Running DOS programs

From the installed root Bash shell, use `dos program.com` or `dos program.exe`.
The shell keeps ordinary DOS console output visible. Check the program's
exit code with `echo $?` immediately afterwards. Programs that take over
the video display get a separate screen until they exit.

## Windows for Workgroups 3.11

With your own installed Windows tree on C:, run these commands in Bash.

```sh
cd /windows
dos win.com
```

The tested Windows for Workgroups launcher uses WIN386.EXE. To exercise
DOSX directly on a disposable copy, run `dos system/dosx.exe krnl386.exe /b`
from the same directory. Allow time for Program Manager to draw. Press Enter
on File Manager and wait for the directory listing to confirm that the UI
responds. These checks cover startup and file browsing, not every driver
or Windows application.

### Diagnosing a repeating DOSX fault

With `TRACE_DOSX` enabled, inspect the serial log for the first trap before
the repeated copy calls. DOSX can map the same code under different selectors.
The trace checks the copy instructions and reports the caller, source selector,
cached descriptor base and limit, and the first source byte.

A QEMU comparison with the INT 25h return deliberately changed to IRET in
a diagnostic build reproduced a repeating fault while opening File Manager.
DOSX called the vector with a far call. Only the return IP and CS belonged
to the return frame. IRET also consumed the caller's next word as FLAGS.
The repeating copy at offset 058Ch returned to 03F4h and copied the
dollar-terminated message “Standard Mode: Bad Fault in MS-DOS Extender.”
The current INT 25h and 26h handlers use RETF. An INT caller removes its own
saved FLAGS word. A far caller has no such word. Preserve this distinction
and check the first fault before attributing a copy loop to the command tail.

## Workspace build

This repository is part of the [EFI64-DOS organization](https://github.com/EFI64-DOS). Follow the [workspace clone instructions](https://github.com/EFI64-DOS/system#clone-the-workspace) and [build prerequisites](https://github.com/EFI64-DOS/system#build). Keep `emu2/` alongside `system/` and run the following commands from their parent directory.

```sh
cmake -S system -B cmake-build-debug -G Ninja \
  -DCMAKE_TOOLCHAIN_FILE="$PWD/system/x86_64-efi-toolchain.cmake"
cmake --build cmake-build-debug --target KERNEL.EXE -j4
```

CMake fetches the revision pinned in [CMakeLists.txt](CMakeLists.txt) into the ignored `upstream/` directory. Existing checkouts are preserved.

## License

Original EFI64-DOS contributions use [GPL-2.0-only OR GPL-3.0-or-later](LICENSE).

[dmsc/emu2 at 9d8698d](https://github.com/dmsc/emu2/tree/9d8698d06e67359bc8b230c2d19d5b1503e60819) · [GPL version 2](LICENSE.GPL-2.0)

Daniel Serpell and other emu2 contributors. The upstream CPU header credits David Hedley’s pcemu. The EFI64-DOS port changes the emulator, DOS services, devices and host integration. The changes are distributed in `emu2.patch`.
