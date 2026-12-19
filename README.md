# Open-i6S CleanUI

**An OpenI6S-based user-interface skin for the FlySky FS-i6S radio.**

This is a community skin, not an official OpenI6S or FlySky release. It keeps the OpenI6S feature set while restyling the monochrome 128x64 interface: a consistent dark title bar, clearer section headings, bordered setting rows, and compact graphs that stay inside their own area.

## At a glance

- **Radio:** FlySky FS-i6S (STM32F072VB)
- **Firmware base:** OpenI6S 2.3.0.3 (i6S port)
- **UI:** English, 128x64 monochrome LCD
- **Source branch:** [`openi6s-base`](https://github.com/Skanda-CODY/Open-i6S-CleanUI/tree/openi6s-base)

## What the skin changes

| Area | Change |
|---|---|
| Header and navigation | Every tabbed menu shows its page number without being covered by the title bar. Long titles are shifted so they do not overlap the page number. |
| Model and radio setup | Bordered cards with a 1-pixel inner margin and filled selection. Timer groups have closed outlines; empty trailing rows are not drawn. |
| Radio Setup / Hardware | Radio Setup uses bordered rows. Hardware keeps its **Axis**, **Pots**, and **Switches** sections, with a bordered 12-pixel row for each selectable setting, including battery range and calibration. |
| Statistics | Statistics text sits below the title bar; the throttle-trace graph is shortened so it stays clear of the text. |
| Inputs and curves | The INPUTS edit page uses a bordered graph on the right half with dotted axes and a clearly visible marker. The CURVES list and curve-edit pages use the same right-half graph area. Curve editing shows `Name:`, `Type:`, and `Count:`. |
| Outputs and logical switches | Their edit pages show the title and the channel/switch name in a readable dark header without overlapping text. |

The aim is a visual skin; the existing OpenI6S settings and control behaviour are retained. This is an ongoing project, so back up your radio and model data before flashing any new build.

## Using the firmware

Use the [`openi6s-base` branch](https://github.com/Skanda-CODY/Open-i6S-CleanUI/tree/openi6s-base). Flash the compiled firmware to a **FlySky FS-i6S with OpenI6S already installed**; do not flash an i6S image to an i6X or another radio model.

### Bootloader and backup

**Do not try to install this from stock FlySky firmware unless you have read the OpenI6S/OpenI6X installation documentation and made a full backup first.** Installing the port on an unmodified radio involves SWD and can require opening the radio. A wrong procedure or image can leave the radio unable to boot.

The radio used to develop and test this skin had its bootloader area erased during the original port, so the developer flashes with SWD only. **Do not assume the normal `.bin` bootloader update will work on that radio.** If your radio still boots OpenI6S normally, use the OpenI6S installation and update instructions that match your radio and existing bootloader.

Keep a known-good firmware image and a backup of your models/settings before changing firmware. The OpenI6S/OpenI6X documentation is the reference for flashing, recovery, and restoring a bootloader:

- [OpenI6X - flashing and upgrading](https://github.com/OpenI6X/opentx/wiki/Flashing-&-Upgrading)
- [OpenI6X - modifications](https://github.com/OpenI6X/opentx/wiki/Modifications)
- [FlySky radio manual (EdgeTX, largely applicable)](https://manual.edgetx.org/bw-radios)

### Building from source

The source is the OpenI6X/OpenTX code base with the i6S port and the CleanUI changes. The reference build was made on Windows with CMake, Ninja, GCC for the host tools, and the GNU Arm Embedded Toolchain. A Linux or WSL build can follow the upstream build guide; the exact tested configuration is below.

Prerequisites:

- CMake and Ninja
- GNU Arm Embedded Toolchain for Cortex-M0 (`arm-none-eabi-g++`)
- A host C/C++ compiler for the top-level CMake tools
- Git (with submodules if your checkout needs them)

Clone the branch:

```sh
git clone --branch openi6s-base https://github.com/Skanda-CODY/Open-i6S-CleanUI.git
cd Open-i6S-CleanUI
```

Configure and build (adjust tool names or paths for your machine as needed):

```sh
cmake -G Ninja -B build \
  -DCMAKE_POLICY_VERSION_MINIMUM=3.5 \
  -DSIMU_TARGET=OFF -DPCB=I6X -DI6S=YES \
  -DHELI=NO -DDFPLAYER=NO -DPCBI6X_INAV=YES \
  -DMULTIMODULE=NO -DCROSSFIRE=YES -DGVARS=NO -DLUA=NO -DLUA_COMPILER=NO \
  -DDISABLE_COMPANION=YES -DUSB_MSD=YES -DUSB_SERIAL=OFF \
  -DPCBI6X_ELRS=YES -DCRSF_PIN_SWD=ON -DSBUS_TRAINER=NO \
  -DFLIGHT_MODES=ON -DTIMERS=3 -DPPM_CENTER_ADJUSTABLE=ON \
  -DAUTOSOURCE=ON -DAUTOSWITCH=ON -DSTICK_DEAD_ZONE=ON \
  -DOVERRIDE_CHANNEL_FUNCTION=ON -DTRANSLATIONS=EN \
  -DDEFAULT_TEMPLATE_SETUP=21

cmake --build build --parallel
```

The firmware output is at `build/firmware.bin`. The released reference target is about **127 KB**. Build flags and tool paths differ by host; see the [OpenI6X developer wiki](https://github.com/OpenI6X/opentx/wiki/Development) for upstream guidance.

Two small Windows compatibility fixes are included in this repo: a CMake policy for CMake 4, and skipping the Unix-only post-build size script on Windows.

### Recovering or flashing over SWD

If the radio does not boot normally, the tested path on the development radio is SWD through a CMSIS-DAP probe (a Raspberry Pi Pico running `debugprobe` firmware was used):

- SWCLK, SWDIO, nRESET, and GND between probe and radio
- `interface/cmsis-dap.cfg`, transport `swd`, target `stm32f0x.cfg` in OpenOCD
- Program `firmware.bin` at `0x08000000`, verify, then reset

This is a recovery/developer route, not a first-install tutorial. Wrong wiring or firmware choices can cause damage. If the radio is not reachable over SWD, do not repeatedly retry blindly: check power, the SWD/ground connections, and the OpenI6S documentation.

## Where the skin code lives

Most of the visual work is in `radio/src/gui/128x64/`:

- `widgets.cpp` - title bar, percentage/page drawing helpers, and shared section headings
- `model_setup.cpp`, `radio_setup.cpp`, `radio_hardware.cpp` - bordered rows/sections
- `model_input_edit.cpp`, `model_curve_edit.cpp` - graph boxes and pointer rendering
- `view_statistics.cpp` - statistics layout and throttle trace
- `gui/common/stdlcd/model_curves.cpp` - curves graph
- `model_outputs.cpp`, `model_logical_switches.cpp` - edit-page headers
- `lcd.cpp` - bitmap positioning used by the skin

Use `git log --oneline --reverse 5084ef231..openi6s-base` to read the skin changes as a series of small commits.

## Credits and license

CleanUI is built on the work of others:

- **OpenI6S** - the i6S port and the base UI, from the OpenI6S / OpenI6X community
- **OpenI6X / OpenTX** - FlySky and monochrome radio firmware work and the upstream codebase
- OpenTX contributors and translators listed in the upstream project history

The upstream project is open source under the **GNU General Public License v2.0** (see [`LICENSE`](LICENSE), and original notices are retained in the tree). CleanUI retains that license and is distributed in the hope that it will be useful, without warranty. This repository is not endorsed by FlySky, OpenI6S, OpenI6X, or EdgeTX.

## Upstream documentation

The original upstream OpenI6X README is available in the git history at `5084ef231:README.md`, and its [manual](https://github.com/OpenI6X/opentx/wiki/Manual) and [build/install wiki](https://github.com/OpenI6X/opentx/wiki) describe the base firmware's features and procedures.

## Status

This is a personal development branch, not a guaranteed stable release. Issues and feedback are welcome. Before publishing or installing a build, verify the exact firmware file and radio model, and keep a recovery route available.
