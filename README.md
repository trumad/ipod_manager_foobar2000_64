# iPod manager

http://yuo.be/ipod-manager

[![Build status](https://reupen.visualstudio.com/Columns%20UI/_apis/build/status/reupen.ipod_manager?branchName=master)](https://reupen.visualstudio.com/Columns%20UI/_build/latest?definitionId=7&branchName=master)

## Licence

The iPod manager source code (contained in the `foo_dop` directory) is released under the Lesser GNU Public Licence (LGPL) (see `foo_dop/COPYING` and `foo_dop/COPYING.LESSER`).

The iPod manager SDK source code (contained in the `dop-sdk` directory) is released under the BSD Zero Clause (0BSD) licence (see `dop-sdk/LICENCE`).

## Building

1. Clone the repo (use `git clone --recursive` to clone all submodules at the same time).

2. Install `ms-gsl` and `wil` using [Vcpkg](https://github.com/Microsoft/vcpkg).

3. Open the solution in the `vc16` folder using Visual Studio 2019, and build the solution from the Build menu. 

Produced builds require `iTunesCrypt.dll` found in the `MobileDeviceSign` folder.

## Cross-compiling on macOS/Linux with clang-cl + xwin

A CMake build (`CMakeLists.txt`) is also provided for cross-compiling x64 and x86 builds with clang-cl and lld-link. (Note that the Visual Studio solution has not been updated for the current submodule versions.)

Requirements:

- LLVM (`clang-cl`, `llvm-rc`, `llvm-lib`, `llvm-mt`), LLD (`lld-link`), CMake 3.25 or newer and Ninja
- The MSVC CRT, ATL and Windows SDK, splatted using [xwin](https://github.com/Jake-Shadle/xwin):

  ```sh
  xwin --accept-license --arch x86,x86_64 --include-atl splat \
    --use-winsysroot-style --preserve-ms-arch-notation --output "$HOME/ipod-build/xwin"
  ```

- [GSL](https://github.com/microsoft/GSL), [WIL](https://github.com/microsoft/wil) and [range-v3](https://github.com/ericniebler/range-v3) (header-only):

  ```sh
  cd "$HOME/ipod-build/deps"
  git clone --depth 1 --branch v3.1.0 https://github.com/microsoft/GSL.git GSL-3.1.0
  git clone --depth 1 --branch v1.0.220914.1 https://github.com/microsoft/wil.git wil-1.0.220914.1
  git clone --depth 1 --branch 0.12.0 https://github.com/ericniebler/range-v3.git range-v3-0.12.0
  ```

Configure and build (from the repository root; use `-DTARGET_ARCH=x86` and a different build directory for an x86 build):

```sh
DEPS="$HOME/ipod-build/deps"
cmake -G Ninja -S . -B "$HOME/ipod-build/build-x64" \
  -DCMAKE_TOOLCHAIN_FILE=build-support/clang-cl-xwin.cmake \
  -DXWIN_DIR="$HOME/ipod-build/xwin" -DTARGET_ARCH=x64 -DCMAKE_BUILD_TYPE=Release \
  -DGSL_INCLUDE_DIR="$DEPS/GSL-3.1.0/include" \
  -DWIL_INCLUDE_DIR="$DEPS/wil-1.0.220914.1/include" \
  -DRANGE_V3_INCLUDE_DIR="$DEPS/range-v3-0.12.0/include"
cmake --build "$HOME/ipod-build/build-x64"
```

This produces `foo_dop.dll` in the build directory. The toolchain looks for LLVM and LLD in the usual Homebrew and Linux locations; set `LLVM_BIN_DIR` and `LLD_BIN_DIR` to override this. `XWIN_DIR` must not contain spaces. Add `-DIPOD_MANAGER_TRUNCATION_WARNINGS=ON` to enable 64-bit truncation warnings for `foo_dop` and `dop-sdk`.

`iTunesCrypt.dll` is only available as a 32-bit DLL, so the x64 build can't sign databases and refuses to write to devices that require signing.

To package an x64 build as a `.fb2k-component` (the DLL is placed in the archive's `x64` folder):

```sh
build-support/package.sh "$HOME/ipod-build/build-x64" foo_dop-x64.fb2k-component
```

## Running under Wine

Wine doesn't provide the USB device information (SetupAPI/CM_*) or SCSI pass-through that iPod manager normally uses to find iPods and query their properties. When running under Wine (detected using `wine_get_version` in `ntdll.dll`), iPod manager also checks each fixed or removable drive for `iPod_Control\iTunes\iTunesDB` or `iPod_Control\Device\SysInfo` (see `foo_dop/wine_support.cpp`):

- The model is identified from `ModelNumStr` in `iPod_Control\Device\SysInfo`, using the model numbers from libgpod. Only the iPod 5G and 5.5G (iPod with video) are recognised; drives with other or missing model numbers are skipped, with a message in the console.
- Device properties (such as artwork formats) are read from `iPod_Control\Device\SysInfoExtended` if it contains the device XML of the same iPod (for example, written by libgpod's `ipod-read-sysinfo-extended`). Otherwise, the device XML returned by these models on Windows is used.
- Drive letters that map to the same location are only added once.
- Eject isn't available. Instead, close foobar2000 and unmount the iPod in Linux.
- Apple Mobile Device Support (iPod touch, iPhone and iPad) isn't loaded.

When not running under Wine, none of this code is used.

## Acknowledgements

Required to build iPod manager, and contained in this repo are:

### zlib

Copyright (C) 1995-2010 Jean-loup Gailly and Mark Adler

http://zlib.net

For the licence, please see `zlib-1.2.5/zlib.h`


### SQLite

Public domain

https://www.sqlite.org
