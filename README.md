# EFI64-DOS DOS emulator

Integrates emu2 with the kernel. The [JIT](src/jit.c) handles selected register-only loops. Configure with `-DTRACE_DOSX=ON` to enable DOSX and XMS tracing over serial.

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
