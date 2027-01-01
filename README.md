# Teensy 4.0 Dual-CAN + K-Line SAE J2534-1/2 PassThru Suite, All-in-One PCB & 3D Enclosure (`v1.3.0`)

<div align="center">

![Teensy 4.0 Dual-CAN + K-Line J2534 Compact All-in-One PCB Enclosure & Assembly Views](enclosure_3d/all_in_one_pcb/preview_all_in_one.png)

### Universal 32-bit & 64-bit Windows SAE J2534-1 (`04.04`) / J2534-2 PassThru Driver, Dual-FlexCAN + K-Line Bridge Firmware, Unified 2-Layer Custom PCB & Two Support-Free 3D Printable PETG Enclosures
**Lead Systems Engineer:** [Ayem Kaan Yildirim — Automotive Systems & Energy Storage Engineer](https://kaanyildirim.com/)  
**Single-File UAC Setup (`x86` + `x64` Embedded `/MD` Universal CRT Drivers) · 3-Bus Self-Test Tool · Teensy 4.0 Firmware · All-in-One Custom PCB · 2 Dedicated PETG Cases**

[![Release](https://img.shields.io/badge/Release-v1.3.0%20(%20FW%201.30.00%20)-blue.svg)](https://github.com/AyemKaan/teensy4-dual-can-j2534/releases)
[![Build Windows](https://github.com/AyemKaan/teensy4-dual-can-j2534/actions/workflows/build.yml/badge.svg)](https://github.com/AyemKaan/teensy4-dual-can-j2534/actions/workflows/build.yml)
[![API](https://img.shields.io/badge/SAE%20J2534-04.04%20%2B%20J2534--2%20(x86%20%2F%20x64)-success.svg)](#2-sae-j2534-1--j2534-2-protocol-capabilities)
[![Custom PCB](https://img.shields.io/badge/Custom%20PCB-All--in--One%2058.58%C3%9725.08%20mm%20Gerbers-10b981.svg)](#3-option-a-unified-all-in-one-2-layer-custom-pcb-recommended)
[![Hardware](https://img.shields.io/badge/Hardware-PJRC%20Teensy%204.0%20(Dual%20FlexCAN%20%2B%20L9637D%20K--Line%20%2B%20VBATT)-orange.svg)](#4-option-b-modular-hand-wired-build-dual-can-carrier-pcb--1410-perfboard)
[![3D Enclosures](https://img.shields.io/badge/3D%20Enclosures-2%20Dedicated%20PETG%20Cases-0ea5e9.svg)](#5-3d-printable-dual-clamp-enclosures-two-dedicated-variants)
[![License: GPL v3](https://img.shields.io/badge/License-GPLv3-blue.svg)](LICENSE)

</div>

---

> [!WARNING]
> **BENCH-VERIFIED HARDWARE & MULTI-PROTOCOL SCOPE NOTICE (`v1.3.0` / `FW=1.30.00`)**
> - **Bench-Verified on Physical PJRC Teensy 4.0 (`i.MXRT1062` FlexCAN1 + FlexCAN2 + `Serial2` + 12-bit ADC):** USB CDC `115200` baud handshake, `PassThruReadVersion` (`FW=Teensy4.0-CAN-KLine-1.30`, `DLL=1.30.00`, `API=04.04`), all 14 undecorated `x86` & `x64` `PassThru*` exports, **HS-CAN** (`500 kbps`, Pins 6/14, `CAN_29BIT_ID` inheritance), **MS-CAN** (`125 kbps`, Pins 3/11, `0x030B` / `0x0003000B`), `ISO15765_EXT_ADDR` (`0x80`) + multi-block `ISO15765_BS > 0` FC reassembly, **K-Line (`ISO9141`, `ISO14230`, `ISO9141_PS`, `ISO14230_PS` on Pin 7 via `L9637D`)**, optional **L-Line (`Pin 15` wake-up via `2N7000` / `2N7002`)**, **`FIVE_BAUD_INIT` & `FAST_INIT`**, automatic 8-bit K-Line checksum + `ISO9141_NO_CHECKSUM` loopback, 3-bus self-test (`CAN1 + CAN2 + K-Line 0x66 checksum`), and calibrated **`READ_VBATT`** (`100 kΩ / 22 kΩ` + `10 nF` + TVS + dual Schottky clamps) with floating-pin guard & optional `12.6V` override.
> - **Out-of-Scope Physical Layers:** Modern **`CAN-FD`**, **`DoIP / Ethernet`**, GM single-wire **`SW-CAN (Pin 1)`**, and legacy US **`J1850 PWM/VPW`** are **not** supported. Always verify live vehicle compatibility and multimeter resistance checks before powering on an ECU.

---

## 1. Overview, System Architecture & Real Build Gallery

**Teensy 4.0 Dual-CAN + K-Line J2534** turns a **PJRC Teensy 4.0** (`i.MXRT1062`) into a native **32-bit and 64-bit Windows SAE J2534-1 (`04.04`) & J2534-2 PassThru** interface built with dynamic **`/MD` Universal CRT** (Windows 10/11 built-in Universal CRT + Microsoft VC++ 2015–2022 Runtime) and a custom **support-free 3D printable PETG enclosure**. Two hardware build options are provided:

- **Option A (Recommended):** A single drop-in **Unified All-in-One 2-Layer Custom PCB (`58.58 × 25.08 × 1.60 mm`)** integrating Dual 3.3V CAN, K-Line, optional L-Line, and protected `VBATT` on one board with ready-to-fab Gerbers, BOM, and Pick-and-Place CPL files.
- **Option B (DIY / Hand-Wired):** A modular **3.3V Dual-CAN carrier PCB** paired with a companion **`14 × 10` (`31 × 51 × 17 mm`) through-hole perfboard** for K-Line, L-Line, and `VBATT`.

```mermaid
flowchart LR
    APP["32-bit / 64-bit OEM & Diagnostic Apps<br/>(Volvo OBD Pro, FORScan, ODIS, Techstream, ISTA+, Xentry)"] <-->|"SAE J2534-1 / J2534-2 API<br/>Installed x86 / x64 PassThru Driver"| USB["USB CDC Bridge<br/>(115200 baud · VID_16C0)"]
    USB <-->|"64-MB CAN FIFO + Serial2 K-Line + 12-bit ADC"| MCU["PJRC Teensy 4.0<br/>(i.MXRT1062 · FW 1.30.00)"]
    MCU <-->|"CAN1: Pins 22 / 23<br/>3.3V Transceiver #1"| HS["HS-CAN Bus (500 kbps)<br/>OBD-II Pins 6 & 14"]
    MCU <-->|"CAN2: Pins 1 / 0<br/>3.3V Transceiver #2"| MS["MS-CAN Bus (125 kbps)<br/>OBD-II Pins 3 & 11"]
    MCU <-->|"Serial2: Pins 7 (RX2) / 8 (TX2)<br/>L9637D (3.3V VCC)"| KL["K-Line (ISO9141 / KWP2000)<br/>OBD-II Pin 7"]
    MCU -->|"Pin 6 (TX)<br/>2N7002 / 2N7000 Open-Drain"| LL["L-Line Wake-Up (Opt.)<br/>OBD-II Pin 15"]
    VB["OBD-II Pin 16 (+12V) & Pins 4+5 (GND)<br/>TVS · 100k/22k · 10nF · Schottky Clamps"] -->|"Pin 14 (A0) Clamped"| MCU
```

### Real Hardware & 3D-Printed PETG Build Gallery

| Complete Harness & Modules | K-Line / L-Line / VBATT Perfboard |
| :---: | :---: |
| ![Complete OBD-II harness, Dual-CAN Teensy 4.0 carrier and K-Line/VBATT perfboard](assets/photos/01_full_hardware_harness.jpg) | ![31 x 51 x 17 mm perfboard with L9637D SOIC-8 adapter, P6KE18A TVS, 510 ohm pull-up, 2N7000 and BAT43 clamps](assets/photos/02_kline_vbatt_perfboard.jpg) |
| *OBD-II cable harness, Dual-CAN Teensy 4.0 carrier PCB, and companion K-Line / VBATT board* | *`31 × 51 × 17 mm` perfboard (`L9637D`, `P6KE18A`, `510 Ω 1W`, `100k/22k 1%`, `BAT43`, `2N7000`)* |

| Teensy 4.0 Dual-CAN Carrier PCB | 3D-Printed PETG Enclosure |
| :---: | :---: |
| ![PJRC Teensy 4.0 with heatsink mounted on Dual-CAN carrier PCB](assets/photos/03_teensy4_dualcan_carrier.jpg) | ![3D-printed textured-PEI PETG enclosure with M3 screws, cooling vents and PROG access hole](assets/photos/04_printed_petg_enclosure.jpg) |
| *PJRC Teensy 4.0 with top heatsink seated on the 3.3V Dual-CAN carrier (`JST-XH` OBD exit)* | *Support-free textured-PEI PETG enclosure with M3 lid screws, heatsink vents & `PROG` hole* |

### Delivered Package Components (`v1.3.0`)
- **`Teensy4_J2534_Setup.exe` (Single-File UAC Setup):** English UI installer embedding both the 32-bit (`x86`) and 64-bit (`x64`) dynamic `/MD` Universal CRT PassThru driver DLLs plus `Teensy4_J2534_Config.exe`, installing to `C:\Program Files (x86)\Teensy4_J2534\`, registering clean 32-bit (`WOW6432Node`) & 64-bit `HKLM\SOFTWARE\PassThruSupport.04.04\Teensy4_DualCAN_J2534` and `HKCU` keys with **`ISO9141=1`, `ISO14230=1`, `ISO9141_PS=1`, `ISO14230_PS=1`**, and creating `Uninstall.exe` + Start Menu + Add/Remove Programs entries (`/S`, `/install`, `/uninstall`).
- **`Teensy4_J2534_Config.exe` (Config & 3-Bus Self-Test Utility):** English UI utility with pinned `COM` port or `AUTO` (`VID_16C0` detection), API `TraceLog` (`%LOCALAPPDATA%\Teensy4_J2534\j2534_trace.log`), one-click **CAN1 + CAN2 + K-Line (`ISO14230 10.4k` + `0x66` auto-checksum) Loopback Self-Test** (`--self-test`), and optional **External OEM Voltage Mode (`12600 mV`)**.
- **`teensy4_j2534_fw/teensy4_j2534_fw.ino` + `.hex` (`FW=1.30.00`):** Runs on Teensy 4.0 with **64-MB hardware CAN RX FIFO + `enableFIFOInterrupt()`**, ordered single-mailbox (`MB8`) TX queue (`kSwTxQueueCap = 64`) with `>35 ms` no-ACK BusOff recovery, **full `Serial2` K-Line UART + `Pin 6` L-Line driver (`KCFG`, `KTX`, `KFAST`, `K5BAUD`, `KPTX_ADD`)** servicing active CAN queues during init pulses, 16 periodic TX slots (CAN or K-Line), and calibrated `800 µs`-settled `100k/22k` `VBATT` ADC with floating-pin guard.
- **`hardware_all_in_one_pcb/`:** DRC-verified All-in-One 2-layer custom PCB Gerbers (`RS-274X` + Excellon drill `.zip`), `BOM_AllInOne_PCB.csv`, and `CPL_PickAndPlace.csv`.
- **`enclosure_3d/all_in_one_pcb/` (Compact All-in-One PCB Case):** `142.70 × 33.00 × 30.96 mm` support-free `.stl` parts, tolerance coupon, and `.3mf` plate tailored snugly to the unified custom PCB (Option A, ~`50 g` PETG).
- **`enclosure_3d/perfboard_modular/` (Extended Modular Perfboard Case):** `178.70 × 38.72 × 36.24 mm` support-free `.stl` parts, tolerance coupon, and `.3mf` plate with `8.40 mm` elevated standoffs and a `55.64 × 35.00 mm` front bay for the `31 × 51 × 17 mm` perfboard (Option B, ~`76 g` PETG).
- **`hardware_pcb_reference/`:** Third-party community Dual-CAN carrier PCB Gerber archive and attribution document.

---

## 2. SAE J2534-1 & J2534-2 Protocol Capabilities

- **Supported Protocol IDs:**
  - **CAN / ISO-TP:** `CAN (0x05)`, `ISO15765 (0x06)`, `CAN_PS (0x8004)`, `ISO15765_PS (0x8005)` (`10 kbps – 1 Mbps`).
  - **K-Line / KWP2000:** `ISO9141 (0x03)`, `ISO14230 (0x04)`, `ISO9141_PS (0x8002)`, `ISO14230_PS (0x8003)` (`1200 bps – 250 kbps`).
- **Dual-Bus J2534-2 Pin Switching (`CFG_J1962_PINS = 0x8001` & Flag `0x20000000`):**
  - **Bus 1 (HS-CAN, default 500 kbps, Pins 6/14):** accepts `0x060E`, `0x0006000E`, `0x0E06`, `0x000E0006`.
  - **Bus 2 (MS-CAN, default 125 kbps, Pins 3/11):** accepts `0x030B`, `0x0003000B`, `0x0B03`, `0x000B0003`.
  - **Bus 3 (K-Line, default 10400 bps, Pin 7):** accepts `0x07`, `0x0700`, `0x00070000`, `0x070F`, `0x0007000F`.
- **Full ISO 15765-2 (`ISO-TP`) Engine:**
  - `SF`, `FF` + `START_OF_MESSAGE`, `CF`, `FC`, `ISO15765_FRAME_PAD (0x40)`, and **5-byte Extended Addressing (`ISO15765_EXT_ADDR = 0x80`)** across TX, RX, filters, and periodic `TesterPresent` framing.
  - Automatic multi-block Flow Control when `ISO15765_BS > 0`, targeted `FLOW_CONTROL_FILTER` matching, `ISO15765_WFT_MAX (0x25)`, `CFG_BS_TX (0x22)`, and `CFG_STMIN_TX (0x23)`.
- **Full K-Line / ISO9141-2 / KWP2000 (`ISO14230`) Engine:**
  - **`FIVE_BAUD_INIT (0x04)`:** 5-baud bit-banged address wakeup with automatic 7-odd-1 parity (`0x33 → 0xB3`, `0x01 → 0x01`), optional L-Line driving (`ISO9141_K_LINE_ONLY = 0x1000` honored), `0x55` sync + `KW1/KW2` capture, `~KW2` handshake (`FIVE_BAUD_MOD`), and VAG `KW1281` first-block capture—all while keeping active CAN queues serviced.
  - **`FAST_INIT (0x05)`:** Configurable `T_iniL` (`25 ms`) / `T_WuP` (`50 ms`) low-high wake-up pulse followed immediately by `StartCommunication` TX and synchronous RX capture.
  - **Framing, Filters & Timings:** Automatic 8-bit sum checksum appending (bypassed by `ISO9141_NO_CHECKSUM = 0x200`), byte-prefix `PASS_FILTER` / `BLOCK_FILTER` matching (1–12 bytes), periodic K-Line `TesterPresent` slots, and full `GET/SET_CONFIG` support for `P1..P4`, `W0..W5`, `T_IDLE`, `T_INIL`, `T_WUP`, `PARITY` (`NONE/ODD/EVEN`), `DATA_BITS` (`7/8`), `FIVE_BAUD_MOD`, and `T1..T5_MAX`.
- **OEM Compatibility Extensions & Calibrated `READ_VBATT`:**
  - Honors `ComPort` override and `VID_16C0` discovery even when OEM callers pass non-COM strings in `PassThruOpen(pName)`.
  - Automatic `CAN_29BIT_ID` inheritance from `PassThruConnect` flags, up to **128 message filters per channel**, lookup table IOCTLs (`0x0B/0x0C/0x0D`), `CFG_HS_CAN_TERMINATION`, `CFG_CAN_MIXED_FORMAT`, and `PassThruSetProgrammingVoltage(0 / 0xFFFFFFFF)`.
  - Calibrated `READ_VBATT` (`100 kΩ / 22 kΩ` + `C1 = 10 nF` `800 µs` settling, 16-sample 12-bit average) with floating-pin pulldown guard (`0 mV` when unwired). Optional **`12600 mV` (`12.6V`) External OEM Voltage Mode** in `Teensy4_J2534_Config.exe` remains available for bench setups without a divider.

---

## 3. Option A: Unified All-in-One 2-Layer Custom PCB *(Recommended)*

This custom **`58.58 × 25.08 × 1.60 mm`** 2-layer FR-4 PCB (`R = 3.33 mm` corners, `4 × Ø3.048 mm` mounting holes) is a **100% mechanical drop-in** for the 3D-printed enclosure standoffs and integrates **every** protocol transceiver and protection circuit on one single-sided Top-SMD board—completely eliminating the separate perfboard and inter-board jumper wires.

- **Ready-to-Manufacture Archive:** [`hardware_all_in_one_pcb/Teensy4_AllInOne_J2534_Gerbers_v1.3.0.zip`](hardware_all_in_one_pcb/Teensy4_AllInOne_J2534_Gerbers_v1.3.0.zip) (`RS-274X` + Excellon `.drl` + `gerber_job.gbrjob` — upload straight to JLCPCB / PCBWay)
- **Assembly & Sourcing Files:** [`BOM_AllInOne_PCB.csv`](hardware_all_in_one_pcb/BOM_AllInOne_PCB.csv) · [`CPL_PickAndPlace.csv`](hardware_all_in_one_pcb/CPL_PickAndPlace.csv)
- **Matching Compact 3D Enclosure:** [`enclosure_3d/all_in_one_pcb/complete_build_plate_all_in_one.3mf`](enclosure_3d/all_in_one_pcb/complete_build_plate_all_in_one.3mf) (`142.70 × 33.00 × 30.96 mm`, ~`50.3 g` PETG)
- **Automated DRC Verification:** `≥ 0.20 mm` copper-to-copper clearance across all net pairs on `F.Cu` & `B.Cu`, **100% connectivity across all 40 nets (`96` pads, `27` vias, `121` traces)**, and an unbroken **`1093.1 mm²` solid `B.Cu` ground plane** (dead/orphan copper islands stripped).

### 3.1 Unified All-in-One Schematic (`v1.3.0`)

![All-in-One Teensy 4.0 Dual-CAN + K-Line + L-Line + Protected VBATT Schematic](assets/all_in_one_pcb_schematic.png)

### 3.2 2-Layer PCB Layout, Solid `B.Cu` Ground Plane & Functional Blocks

![All-in-One 2-Layer Custom PCB Layout, Bottom GND Pour and Specs](assets/all_in_one_pcb_layout.png)

### 3.3 `J1` (`2×4` `2.54 mm`) Unified OBD-II Connector Pinout

| `J1` Pin | Column (`X`) | Net Name | OBD-II J1962 Pin | Description |
| :---: | :---: | :--- | :---: | :--- |
| **`1`** | Outer (`53.34 mm`) | `CAN1_H` | **Pin `6`** | HS-CAN High (`500 kbps`) |
| **`2`** | Outer (`53.34 mm`) | `CAN1_L` | **Pin `14`** | HS-CAN Low (`500 kbps`) |
| **`3`** | Outer (`53.34 mm`) | `CAN2_H` | **Pin `3`** | MS-CAN High (`125 kbps`) |
| **`4`** | Outer (`53.34 mm`) | `CAN2_L` | **Pin `11`** | MS-CAN Low (`125 kbps`) |
| **`5`** | Inner (`50.80 mm`) | `GND` | **Pins `4 + 5`** | Common ground (bridged chassis + signal GND) |
| **`6`** | Inner (`50.80 mm`) | `K_LINE` | **Pin `7`** | ISO9141-2 / KWP2000 K-Line |
| **`7`** | Inner (`50.80 mm`) | `L_LINE` | **Pin `15`** | Optional pre-2001 L-Line wake-up |
| **`8`** | Inner (`50.80 mm`) | `P12V` | **Pin `16`** | Vehicle battery `+12V` (`VBATT`) |

### 3.4 All-in-One PCB Bill of Materials (20 SMD + 2 THT Parts)

*Exact match to [`hardware_all_in_one_pcb/BOM_AllInOne_PCB.csv`](hardware_all_in_one_pcb/BOM_AllInOne_PCB.csv):*

| Designator(s) | Qty | Value / Part | Footprint | LCSC Part # | Mount | Notes / Function |
| :--- | :---: | :--- | :--- | :---: | :---: | :--- |
| **`MOD1`** | 1 | **PJRC Teensy 4.0** | `Teensy_4.0_2x14_2.54mm` | `THT-USER` | THT | Low-profile `2×14` headers; **leave `VIN (T1)` unconnected** |
| **`J1`** | 1 | **OBD-II 8-Pin Header (`2×4`)** | `PinHeader_2x04_P2.54mm` | `C492407` | THT | Unified 8-wire OBD-II harness connector |
| **`U1`, `U2`** | 2 | **`SN65HVD230DR`** | `SOIC-8_3.9x4.9mm_P1.27mm` | `C12084` | SMD | 3.3V CAN transceivers (`U1`=HS-CAN1, `U2`=MS-CAN2) |
| **`U3`** | 1 | **`L9637D`** | `SOIC-8_3.9x4.9mm_P1.27mm` | `C52052` | SMD | ISO9141 / KWP2000 K-Line transceiver (`VCC=3.3V` ONLY) |
| **`D1`** | 1 | **`SMAJ18A`** | `SMA_DO-214AC` | `C123892` | SMD | 18V unidirectional TVS (cathode band → `+12V`) |
| **`D2`** | 1 | **`BAT54S`** | `SOT-23` | `C37703` | SMD | Dual Schottky clamp protecting Teensy `Pin 14 (A0)` |
| **`Q1`** | 1 | **`2N7002`** | `SOT-23` | `C8545` | SMD | Optional pre-2001 L-Line open-drain N-MOSFET |
| **`R1`** | 1 | **`100k 1%`** | `0805` | `C17407` | SMD | `VBATT` divider top leg (`122 / 22` ratio) |
| **`R2`, `R6`** | 2 | **`22k 1%`** | `0805` | `C17560` | SMD | `R2`: `VBATT` bottom leg · `R6`: `Q1` gate pull-down |
| **`R3`, `R4`** | 2 | **`510R 1W`** | `2512_1W` | `C284794` | SMD | `R3`: K-Line pull-up · `R4`: L-Line pull-up (`+12V`) |
| **`R5`** | 1 | **`100R 1%`** | `0805` | `C17408` | SMD | `Q1` gate series resistor |
| **`R7`, `R8`** | 2 | **`10k 1%`** | `0805` | `C17414` | SMD | `U1` / `U2` slope-control `Rs` resistors |
| **`C1`** | 1 | **`10nF 100V`** | `0805` | `C1710` | SMD | `VBATT` ADC RC noise filter |
| **`C2`, `C5`, `C6`** | 3 | **`100nF 50V`** | `0805` | `C49678` | SMD | `U3` / `U1` / `U2` `3.3V` `VCC` decoupling |
| **`C3`** | 1 | **`100nF 100V`** | `0805` | `C28233` | SMD | `U3` `VS (+12V)` decoupling |
| **`C4`** | 1 | **`2.2nF 50V`** | `0805` | `C28234` | SMD | K-Line EMI / RF suppression capacitor |

---

## 4. Option B: Modular Hand-Wired Build (Dual-CAN Carrier PCB + `14×10` Perfboard)

> [!CAUTION]
> **Teensy 4.0 GPIO Pins Are Strictly 3.3V (NOT 5V or 12V Tolerant)**
> - Never wire a 5V CAN transceiver (`MCP2551`, `TJA1050`) RXD pin directly to Teensy 4.0 (`i.MXRT1062`). Use only **3.3V CAN transceivers** (`SN65HVD230` or `TJA1051T/3`).
> - Power **`L9637D` Pin 3 (`VCC`)** strictly from Teensy **`3.3V`** (NEVER `5V / VIN`).
> - Always complete the **6-point unpowered multimeter check** in Section 4.5 before connecting `+12V` to `OBD Pin 16`!

### 4.1 PJRC Teensy 4.0 Complete Pinout & Wiring Map

![PJRC Teensy 4.0 Complete Dual-CAN + K-Line + L-Line + VBATT Pinout Diagram](assets/teensy4_pinout_wiring.png)

| Signal / Bus | Teensy 4.0 Pin | Interface / Protection Circuit | OBD-II J1962 Pin |
| :--- | :--- | :--- | :--- |
| **HS-CAN (500 kbps, `CAN1`)** | Pin `22` (`CTX1`) / Pin `23` (`CRX1`) | 3.3V `SN65HVD230` #1 (`TXD` / `RXD`) | Pin `6` (`CAN-H`) / Pin `14` (`CAN-L`) |
| **MS-CAN (125 kbps, `CAN2`)** | Pin `1` (`CTX2`) / Pin `0` (`CRX2`) | 3.3V `SN65HVD230` #2 (`TXD` / `RXD`) | Pin `3` (`CAN-H`) / Pin `11` (`CAN-L`) |
| **K-Line (`ISO9141 / KWP2000`)** | Pin `7` (`RX2`) / Pin `8` (`TX2`) | `L9637D` (`VCC = 3.3V`, `VS/LI = +12V`, `510 Ω` pull-up, `2.2 nF`) | Pin `7` (`K-Line`) |
| **L-Line Wake-Up (Optional)** | Pin `6` (`L_TX`) | `2N7000` MOSFET (`100 Ω` gate, `22 kΩ` pull-down, inverted open-drain) | Pin `15` (`L-Line`) |
| **Battery Voltage (`VBATT`)** | Pin `14` (`A0`) | `100 kΩ` / `22 kΩ` (`1%`) divider + `10 nF` + `P6KE18A` TVS + `2× BAT43` clamps | Pin `16` (`+12V`) |
| **Common Ground** | `GND` | Shared ground bus across Teensy, CAN carrier & perfboard | Pins `4 + 5` (bridged) |
| **Isolated Pins (PCB Netlist)** | Pins `2`, `3` | Forced `INPUT_DISABLE` in firmware | Internal PCB trace (no OBD link) |

### 4.2 Companion K-Line, L-Line & Protected `VBATT` Circuit Schematic

![K-Line, L-Line and Protected VBATT Companion Circuit Schematic](assets/kline_vbatt_schematic.png)

### 4.3 `L9637D` (SOIC-8) Orientation & Breakout Adapter Mapping

Different SOIC-8 → DIP-8 breakout adapters route pins differently (**straight** vs. **90°-rotated**, such as `robiz.net`). Check your adapter traces with a light or multimeter continuity test **before soldering** so **SOIC-8 Pin 1 (`RX`)** always connects to **Top-Left Square `DIP-1` (Perfboard Pad `F3`)**.

![L9637D SOIC-8 Orientation and Straight vs 90-Degree-Rotated DIP-8 Adapter Mapping](assets/l9637d_adapter_pinout.png)

### 4.4 Modular Build Master Bill of Materials (BOM)

#### Table A — Core Dual-CAN, Cabling, Enclosure & Fasteners

| Component | Qty | Specification / Notes |
| :--- | :---: | :--- |
| **PJRC Teensy 4.0** | 1 | `i.MXRT1062` microcontroller (strictly 3.3V GPIO) |
| **Stick-on Heatsink** | 1 | ~`14 × 14 mm`, height ≤ `21 mm` measured from carrier PCB (fits under vented lid) |
| **Dual-CAN Carrier PCB** | 1 | `58.58 × 25.08 × 1.57 mm` third-party Gerber archive ([`hardware_pcb_reference/`](hardware_pcb_reference/)) |
| **3.3V CAN Transceivers** | 2 | **`SN65HVD230`** (or **`TJA1051T/3`**) — **DO NOT** use 5V `MCP2551` / `TJA1050` |
| **`JST-XH` 4-Pin Connector** | 1 | Matches the carrier PCB's rear OBD-II CAN exit (`Pins 6, 14, 3, 11`) |
| **OBD-II J1962 Male Plug / Cable** | 1 | `Ø7.0–7.3 mm` jacket, 8-wire harness (`Pins 3, 4+5 bridged, 6, 7, 11, 14, 15, 16`) |
| **Micro-USB Data Cable** | 1 | `Ø3.0–4.8 mm` jacket (data-capable, not charge-only) |
| **M3 Screws** | 8 | Self-tapping or machine (`4 ×` lid corners + `2 ×` USB clamp + `2 ×` OBD clamp) |
| **PETG Filament** | ~76 g | Dry `PETG` for extended modular enclosure ([`complete_build_plate_perfboard.3mf`](enclosure_3d/perfboard_modular/complete_build_plate_perfboard.3mf)) |
| **Kapton / Electrical Tape** | — | Required insulation sheet under the soldered bottom face of the perfboard |
| **Hookup Wire** | — | Flexible `24–28 AWG` silicone/PVC leads for Teensy ↔ perfboard & OBD ↔ perfboard |

#### Table B — Companion `14 × 10` Perfboard BOM (All 15 Parts + Board)

| Ref | Part / Value / Rating | Package | Qty | Perfboard Holes | Polarity / Mounting Notes | Function |
| :--- | :--- | :--- | :---: | :--- | :--- | :--- |
| **`PCB1`** | Double-sided FR-4 Perfboard | `2.54 mm` pitch | 1 | Cols `1–14` × Rows `A–J` | Trim to `≤ 31 × 51 mm` (max `17 mm` tall) | Holds K-Line / L-Line / `VBATT` circuit |
| **`U1`** | **`L9637D`** K-Line Transceiver | `SOIC-8` → `DIP-8` | 1 | `F3..I3` & `F6..I6` | **NO DIP socket!** Solder flat; notch at `F` row (`F3=Pin 1`) | ISO9141 / KWP2000 transceiver (`3.3V VCC`) |
| **`D1`** | **`P6KE18A`** 600W 18V TVS Diode | `DO-15` THT | 1 | `D5` ↔ `D9` | **CRITICAL:** Silver band (cathode) → **`D9 (+12V)`**, anode → **`D5 (GND)`** | Clamps automotive load-dump/starter spikes |
| **`D2`** | **`BAT43`** 30V 200mA Schottky | `DO-35` THT | 1 | `D1` ↔ `D4` | **POLARIZED:** Black band (cathode) → **`D4 (+3.3V)`**, anode → **`D1 (A0)`** | Upper clamp protecting `Pin 14 (A0)` |
| **`D3`** | **`BAT43`** 30V 200mA Schottky | `DO-35` THT | 1 | `E2` ↔ `E5` | **POLARIZED:** Black band (cathode) → **`E2 (A0)`**, anode → **`E5 (GND)`** | Lower clamp against negative spikes |
| **`R1`** | **`100 kΩ` `1/4W` `±1%`** Metal Film | THT Axial | 1 | `B2` ↔ `B6` | Non-polarized (bridges over `B5` GND on top side) | `VBATT` divider upper leg (`12.6V → 2.27V`) |
| **`R2`** | **`22 kΩ` `1/4W` `±1%`** Metal Film | THT Axial | 1 | `C1` ↔ `C5` | Non-polarized (matches firmware `122 / 22` ratio) | `VBATT` divider lower leg (`14.4V → 2.60V`) |
| **`R3`** | **`510 Ω` `1W`** (or `0.5W`) Carbon/Metal | THT Axial | 1 | `A10` ↔ `G10` | Non-polarized, lay flat (bridges over `D10`) | ISO9141-2 K-Line `+12V` pull-up resistor |
| **`C1`** | **`10 nF` (`103`) `100V`** Ceramic | THT Disc | 1 | `A3` ↔ `A5` | Non-polarized, tilt flat if needed | `A0` ADC ignition-noise RC filter |
| **`C2`** | **`100 nF` (`104`) `100V`** Polyester | THT Box/Film | 1 | `H2` ↔ `J2` | Non-polarized, fold flat (`≤ 5 mm`, jumps `I2`) | `U1` Pin 3 (`VCC +3.3V`) decoupling |
| **`C3`** | **`100 nF` (`104`) `100V`** Polyester | THT Box/Film | 1 | `F7` ↔ `J7` | Non-polarized, spread leads & lay flat (jumps `H7`) | `U1` Pin 7 (`VS +12V`) decoupling |
| **`C4`** | **`2.2 nF` (`222`) `50V`** Ceramic | THT Disc | 1 | `H8` ↔ `J8` | Non-polarized, tilt flat | K-Line EMI / RF suppression capacitor |
| **`Q1`** *(opt.)* | **`2N7000`** 60V 200mA N-MOSFET | `TO-92` THT | 1 | `F13(D)` `G13(G)` `H13(S)` | Flat face RIGHT (toward Col 14), bend flat | Pre-2001 L-Line open-drain switch |
| **`R4`** *(opt.)* | **`510 Ω` `1W`** (or `0.5W`) Resistor | THT Axial | 1 | `A14` ↔ `F14` | Non-polarized, lay flat | L-Line (`OBD Pin 15`) `+12V` pull-up |
| **`R5`** *(opt.)* | **`100 Ω` `1/4W` `±1%`** Metal Film | THT Axial | 1 | `B12` ↔ `F12` | Non-polarized (jumps `D12`) | `Q1` MOSFET gate series resistor |
| **`R6`** *(opt.)* | **`22 kΩ` `1/4W` `±1%`** *(or `10 kΩ`)* | THT Axial | 1 | `G12` ↔ `J12` | Non-polarized (spare `22 kΩ` works cleanly) | `Q1` gate pull-down (keeps OFF on reset) |

### 4.5 `14 × 10` (`2.54 mm`) Perfboard Layout, Solder-Bridge Netlist & Pre-Power Safety Checks

![14x10 K-Line, L-Line and VBATT Perfboard Top Placement and Bottom Solder-Bridge Tracks](assets/perfboard_layout_14x10.png)

#### External Wire Landing Pads (Solder Direct — Do NOT Use Tall Pin Headers)

| Side | Pad | Net / Signal | Connects To |
| :--- | :---: | :--- | :--- |
| Left | **`B1`** | `NODE_A0` | Teensy 4.0 **Pin 14 (`A0`)** |
| Left | **`F1`** | `K_RX` | Teensy 4.0 **Pin 7 (`RX2`)** |
| Left | **`H1`** | `P3V3` | Teensy 4.0 **`3.3V`** *(NEVER `5V/VIN`!)* |
| Left | **`I1`** | `K_TX` | Teensy 4.0 **Pin 8 (`TX2`)** |
| Left | **`J1`** | `GND` | Teensy 4.0 **`GND`** |
| Top *(opt.)* | **`A12`** | `L_TX` | Teensy 4.0 **Pin 6** (optional L-Line) |
| Right | **`D11`** | `P12V` | OBD-II **Pin 16 (`+12V VBATT`)** |
| Right | **`H11`** | `K_LINE` | OBD-II **Pin 7 (`K-Line`)** |
| Right | **`J11`** | `GND` | OBD-II **Pins 4 + 5 (bridged `GND`)** |
| Right *(opt.)* | **`G14`** | `L_LINE` | OBD-II **Pin 15 (`L-Line`)** |

#### Bottom Solder-Bridge Track Netlist (DRC Verified — Zero Shorts)

- **`GND`:** `J1–J14` (`J1–J11` if omitting L-Line) · `A5–J5` *(Col 5 safety barrier separating `3.3V` from `+12V`!)* · `I6–J6` · `H13–J13` *(opt.)*
- **`+3.3V` (`P3V3`):** `H1–H4` · `D4–I4`
- **`+12V` (`P12V`):** `B6–B10` · `A10–B10` · `B9–F9` · `D9–D13` (`D9–D11` if omitting L-Line) · `F6–F9` · `F6–G6` · `A13–D13` *(opt.)* · `A13–A14` *(opt.)*
- **`NODE_A0`:** `A1–A3` · `A1–E1` · `B1–B2` · `E1–E2`
- **`K_LINE`:** `H6–H11` · `G10–H10`
- **`K_RX` / `K_TX`:** `F1–F3` · `I1–I3`
- **Optional L-Line:** `A12–B12` (`L_TX`) · `F12–G12` & `G12–G13` (`Q1_GATE`) · `F13–F14` & `F14–G14` (`L_LINE`)

#### Mandatory 6-Point Unpowered Multimeter Check (Before Connecting `12V` or Teensy)

| Check | Probe Points (Ohm / Continuity Mode) | Expected Reading | Purpose |
| :---: | :--- | :--- | :--- |
| **1** | `Teensy GND (J1)` ↔ `OBD Pins 4+5 (J11)` | **`0 Ω` (beep)** | Confirms common ground reference |
| **2** | `OBD Pin 16 (+12V, D11)` ↔ `A0 (B1)` | **`~100 kΩ`** (`98–102 kΩ`) | Upper divider `R1` OK, no direct `12V` path |
| **3** | `A0 (B1)` ↔ `GND (J1)` | **`~22 kΩ`** (`21–23 kΩ`) | Lower divider `R2` OK (**if `OL`, DO NOT apply `12V`!**) |
| **4** | `OBD Pin 16 (+12V, D11)` ↔ `GND (J11)` | **No short** (`> 50 kΩ`) | `D1 (P6KE18A)` TVS oriented correctly |
| **5** | `OBD Pin 16 (+12V, D11)` ↔ `+3.3V (H1)` | **No short** (`OL` / `> 100 kΩ`) | Col 5 GND barrier isolates `12V` from `3.3V` |
| **6** | `OBD Pin 16 (+12V, D11)` ↔ `K-Line (H11)` | **`~510 Ω`** | Pull-up resistor `R3` properly connected |

*Optional bench test (Teensy disconnected): apply `12.0V` to `D11/J11` and `3.3V` to `H1/J1` → confirm **`B1 (A0) = 2.16V ±0.05V`** (`2.27V` at `12.6V`), **`H11 (K-Line) ≈ 12.0V`**, and **`F1 (RX2) ≤ 3.35V`**. Then cover the entire bottom solder surface with Kapton/electrical tape before placing in the 3D-printed enclosure.*

### 4.6 Third-Party Community Carrier PCB Attribution (`hardware_pcb_reference/`)

> [!NOTE]
> The Dual-CAN carrier PCB Gerber archive ([`W123645ASH17_P2_CEM_Pin_Decoder_PCBWay_Community.zip`](hardware_pcb_reference/W123645ASH17_P2_CEM_Pin_Decoder_PCBWay_Community.zip), `58.58 × 25.08 mm`) was **NOT designed by Ayem Kaan Yildirim**. It was sourced online from **PCBWay Community** (Gerber metadata owner: **Kiel Bryant**, project `P2 CEM Pin Decoder`, derived from the `vtl/volvo-cem-cracker` Dual-CAN Teensy 4.0 layout) and is included purely as a matching hardware reference for Option B and the 3D enclosure. See [`hardware_pcb_reference/ATTRIBUTION.md`](hardware_pcb_reference/ATTRIBUTION.md).

---

## 5. 3D Printable Dual-Clamp Enclosures (Two Dedicated Variants)

Two separate, support-free PETG enclosures are provided so each hardware build option gets an exact, rattle-free fit—no wasted bulk for the custom PCB build and plenty of headroom for the hand-wired perfboard build:

| Variant | Folder / Ready `.3mf` Plate | Target Build | Outer Size (`L × W × H`) | Internal Layout | Est. Sliced PETG |
| :--- | :--- | :--- | :---: | :--- | :---: |
| **Compact — All-in-One PCB** | [`enclosure_3d/all_in_one_pcb/`](enclosure_3d/all_in_one_pcb/) · [`complete_build_plate_all_in_one.3mf`](enclosure_3d/all_in_one_pcb/complete_build_plate_all_in_one.3mf) | **Option A** (Unified Custom PCB) | **`142.70 × 33.00 × 30.96 mm`** | `3.12 mm` standoffs + `19.64 × 29.28 mm` Micro-USB plug bay | **`~50.3 g`** |
| **Extended — Modular Perfboard** | [`enclosure_3d/perfboard_modular/`](enclosure_3d/perfboard_modular/) · [`complete_build_plate_perfboard.3mf`](enclosure_3d/perfboard_modular/complete_build_plate_perfboard.3mf) | **Option B** (Dual-CAN + `14×10` Perfboard) | **`178.70 × 38.72 × 36.24 mm`** | `8.40 mm` standoffs + **`55.64 × 35.00 mm`** front bay (`31×51×17 mm` board) | **`~76.1 g`** |

| Compact All-in-One PCB Enclosure (`142.70 × 33.00 × 30.96 mm`) | Extended Modular Perfboard Enclosure (`178.70 × 38.72 × 36.24 mm`) |
| :---: | :---: |
| ![Compact All-in-One PCB Enclosure Preview](enclosure_3d/all_in_one_pcb/preview_all_in_one.png) | ![Extended Modular Perfboard Enclosure Preview](enclosure_3d/perfboard_modular/preview_perfboard.png) |
| *`18/18 [PASS]` boolean checks · `5/5` watertight STLs · snug `J1 (2×4)` fit* | *`22/22 [PASS]` boolean checks · `5/5` watertight STLs · `55.64 × 35.00 mm` bay* |

### Shared Mechanical Features (`v1.3.0`)
- **Dual Screw-Down Strain-Relief Cable Clamps:**
  - **Front Micro-USB Clamp (`04_usb_cable_clamp.stl`):** Clamps `Ø3.0–4.8 mm` USB cables (`Ø5.70 mm` non-pinching wall exit).
  - **Rear OBD Cable Clamp (`03_obd_cable_clamp.stl`):** Clamps `Ø7.0–7.3 mm` OBD-II harnesses (`Ø8.10 mm` non-pinching wall exit).
- **PCB Cradle & Thermal Design:** `0.72 mm` 45° bottom/top chamfers, `1.86–2.48 mm` solid walls, conical corner locating pins (`Ø2.55 → 1.90 mm`), front/rear axial stops, relaxed side cradle ribs, 4 lid hold-down pillars, 5 top heatsink cooling slots (`14 × 2.1 mm`), and a `Ø3.2 mm` Teensy `PROG` button access hole.
- **Tolerance Test Coupon (`05_tolerance_test_coupon.stl`):** Fast `~5.3 g` fit test covering M3 self-tapping stepped pilot holes, M3 clearance holes, PCB locating pin, and cable U-notches.

### Recommended High-Strength Print Settings (`PETG`, `0.6 mm` Hardened-Steel Nozzle)
- **Ready Build Plates (centered for `250 × 250 mm` bed, tested on Anycubic Kobra S1 Combo):**
  - Option A (All-in-One PCB): [`complete_build_plate_all_in_one.3mf`](enclosure_3d/all_in_one_pcb/complete_build_plate_all_in_one.3mf)
  - Option B (Modular Perfboard): [`complete_build_plate_perfboard.3mf`](enclosure_3d/perfboard_modular/complete_build_plate_perfboard.3mf)
- **Filament Settings:** Dry `PETG` (`55–65 °C`), `245 °C` nozzle, `78 °C` Textured PEI (`82 °C` first layer), `0.97` flow ratio, `12 mm³/s` max volumetric speed, cooling fan **off for first 4 layers**, **`15–35%`** part fan, **`0%`** Aux fan, **`50%`** internal bridge fan, `dont_slow_down_outer_wall = 1`.
- **Process Settings:** `0.24 mm` layer height, `0.62 mm` line width (Arachne), **`4` walls**, **`5` top/bottom shells (`1.2 mm`)**, **`30%` Gyroid infill**, `20%` infill/wall overlap, `60 mm/s` outer wall & top surface, `reduce_crossing_wall = 1`, **Supports: OFF**.

---

## 6. OEM & Aftermarket Software Compatibility Matrix (`v1.3.0`)

With `ISO9141=1`, `ISO14230=1`, `ISO9141_PS=1`, `ISO14230_PS=1`, `CAN=1`, `CAN_PS=1`, `ISO15765=1`, `ISO15765_PS=1`, and real `VBATT` wired, the adapter covers the vast majority of **~1998–2020** European, Asian, and US-market vehicles:

| OEM / Diagnostic Suite | Status | Notes & Coverage |
| :--- | :---: | :--- |
| **[Volvo OBD Professional (`AyemKaan/volvo-obd-pro`)](https://github.com/AyemKaan/volvo-obd-pro)** | Full | **1999–2018+** P1 / P2 / P3 (`HS-CAN 500k` + `MS-CAN 125k` + legacy `K-Line`) |
| **Ford / Mazda (`FORScan`)** | Full | **2002–2021** native dual-bus `HS-CAN` (6/14) + `MS-CAN` (3/11) switching |
| **VW / Audi / Seat / Skoda (`ODIS` PassThru)** | K-Line + CAN | **1998–2005 K-Line** (Golf 4, Passat B5, A3 8L, A4 B5/B6, etc.) **+** **2005–2019 CAN / TP2.0 / UDS** (`2020+` DoIP/CAN-FD not supported) |
| **Toyota / Lexus (`Techstream`)** | K-Line + CAN | **1998–2006 K-Line** + **2006–2022 CAN** & `0x750` `ISO15765_EXT_ADDR` |
| **BMW / MINI (`ISTA+` via `PassThruD`)** | K-Line + D-CAN | **1998–03/2007 K-Line** (E46/E39/E38/E53) **+** **03/2007–2016 D-CAN** (E90/E60 LCI/E70/E87) (`DoIP` G-series not supported) |
| **GM / Opel (`GDS 2` / `DPS`)** | HS/MS-CAN Only | Detected in `Device Explorer`; `HS/MS-CAN` supported; single-wire **`SW-CAN (Pin 1)`** not supported |
| **Mercedes (`Xentry PassThru`), Honda (`i-HDS`), Hyundai/Kia, JLR (`SDD`), Renault/PSA/Fiat** | K-Line + CAN | Standard `K-Line` + `CAN / ISO15765` ECUs (and JLR `MS-CAN`) |

---

## 7. Quick Start & Installation (`v1.3.0`)

1. **Flash Teensy 4.0 Firmware (`FW=1.30.00`):**
   - Flash the precompiled [`teensy4_j2534_fw/build/teensy4_j2534_fw.ino.hex`](teensy4_j2534_fw/build/teensy4_j2534_fw.ino.hex) via Teensy Loader, or open [`teensy4_j2534_fw/teensy4_j2534_fw.ino`](teensy4_j2534_fw/teensy4_j2534_fw.ino) in Arduino IDE (Board: `Teensy 4.0`, USB Type: `Serial`).
2. **Install the Windows System-Wide J2534 Driver (`v1.3.0`):**
   - Download and run **`Teensy4_J2534_Setup.exe`** from [GitHub Releases](https://github.com/AyemKaan/teensy4-dual-can-j2534/releases) (or extract `Teensy4_J2534_Windows_v1.3.0.zip`) → approve **UAC** → click **`"Install Driver"`**.
3. **Verify Hardware (3-Bus Self-Test):**
   - Launch **`Teensy4_J2534_Config.exe`** and click **`"Hardware & Loopback Test"`** (or run `Teensy4_J2534_Config.exe --self-test`) to verify `CAN1`, `CAN2`, `K-Line (ISO14230 10.4k + 0x66 checksum)`, and `READ_VBATT`.

> [!NOTE]
> ### SmartScreen, SHA-256, Build Provenance & VirusTotal Verification
> Because this is an independent open-source (`GNU GPL-3.0`) Windows release pending **SignPath Foundation** EV code signing, Chrome may show *"Uncommon download"* or Windows SmartScreen may show *"Windows protected your PC"*. Release binaries are compiled transparently from the public C++ source on GitHub Actions (`windows-latest` MSVC `/MD` Universal CRT) with **Build Provenance Attestations** and `SHA256SUMS.txt`. After verifying integrity below, click **More info → Run anyway** (never disable antivirus software).
> - **Verify SHA-256 checksum (PowerShell):**
>   ```powershell
>   Get-FileHash .\Teensy4_J2534_Setup.exe -Algorithm SHA256
>   Get-FileHash .\Teensy4_J2534_Config.exe -Algorithm SHA256
>   Get-FileHash .\Teensy4_J2534_Windows_v1.3.0.zip -Algorithm SHA256
>   ```
>   Compare against `SHA256SUMS.txt` or the [latest release notes](https://github.com/AyemKaan/teensy4-dual-can-j2534/releases/latest).
> - **Verify GitHub Build Provenance Attestation:**
>   ```powershell
>   gh attestation verify .\Teensy4_J2534_Windows_v1.3.0.zip --owner AyemKaan
>   gh attestation verify .\Teensy4_J2534_Setup.exe --owner AyemKaan
>   ```
> - **Check on VirusTotal:** Search any release SHA-256 at `https://www.virustotal.com/gui/search/<SHA256>` (direct links are published in every release description).

---

## 8. Repository Structure

```text
├── .github/workflows/
│   ├── build.yml                                        # CI: MSVC x86/x64 /MD build + CRT/export check
│   └── release-sign.yml                                 # Release: SignPath hook + ZIP + Attestation
├── assets/
│   ├── photos/
│   │   ├── 01_full_hardware_harness.jpg                 # Complete OBD-II harness & modules
│   │   ├── 02_kline_vbatt_perfboard.jpg                 # 31x51x17 mm K-Line / L-Line / VBATT board
│   │   ├── 03_teensy4_dualcan_carrier.jpg               # Teensy 4.0 + heatsink on Dual-CAN PCB
│   │   └── 04_printed_petg_enclosure.jpg                # 3D-printed textured-PEI PETG enclosure
│   ├── all_in_one_pcb_layout.png                        # Option A: 2-layer PCB layout & GND plane
│   ├── all_in_one_pcb_schematic.png                     # Option A: Unified All-in-One schematic
│   ├── kline_vbatt_schematic.png                        # Option B: Perfboard schematic (VBATT+K+L)
│   ├── l9637d_adapter_pinout.png                        # Option B: SOIC-8 adapter orientation guide
│   ├── perfboard_layout_14x10.png                       # Option B: 14x10 placement & solder tracks
│   └── teensy4_pinout_wiring.png                        # Option B: Teensy 4.0 complete pinout
├── enclosure_3d/
│   ├── all_in_one_pcb/                                  # Compact case for Option A (142.70x33.00x30.96 mm)
│   │   ├── 01_bottom_body.stl
│   │   ├── 02_top_lid.stl
│   │   ├── 03_obd_cable_clamp.stl
│   │   ├── 04_usb_cable_clamp.stl
│   │   ├── 05_tolerance_test_coupon.stl
│   │   ├── complete_build_plate_all_in_one.3mf          # Ready 4-part plate (~50.3 g PETG)
│   │   └── preview_all_in_one.png
│   └── perfboard_modular/                               # Extended case for Option B (178.70x38.72x36.24 mm)
│       ├── 01_bottom_body.stl
│       ├── 02_top_lid.stl
│       ├── 03_obd_cable_clamp.stl
│       ├── 04_usb_cable_clamp.stl
│       ├── 05_tolerance_test_coupon.stl
│       ├── complete_build_plate_perfboard.3mf           # Ready 4-part plate (~76.1 g PETG)
│       └── preview_perfboard.png
├── hardware_all_in_one_pcb/
│   ├── gerbers/                                         # Individual RS-274X, drill & job files
│   ├── BOM_AllInOne_PCB.csv                             # Complete 20-SMD + 2-THT BOM with LCSC #s
│   ├── CPL_PickAndPlace.csv                             # Top-side Pick & Place coordinates (20 SMD)
│   └── Teensy4_AllInOne_J2534_Gerbers_v1.3.0.zip        # Ready-to-upload JLCPCB/PCBWay archive
├── hardware_pcb_reference/
│   ├── ATTRIBUTION.md                                   # Third-party PCB credit (Kiel Bryant)
│   └── W123645ASH17_P2_CEM_Pin_Decoder_PCBWay_Community.zip
├── teensy4_j2534_fw/
│   ├── build/
│   │   └── teensy4_j2534_fw.ino.hex                     # Precompiled firmware (FW=1.30.00)
│   └── teensy4_j2534_fw.ino                             # Dual-FlexCAN + K-Line + VBATT firmware
├── driver_installer/
│   ├── setup_payload.rc                                 # Embedded x86/x64 DLL & Config resources
│   ├── teensy_j2534_config.cpp / .rc                    # Win32 Settings & 3-Bus Self-Test Tool source
│   └── teensy_j2534_setup.cpp                           # Single-file UAC Setup installer source
├── build_teensy_j2534.bat                               # Portable MSVC /MD build script (vswhere)
├── register_teensy_j2534.bat                            # Manual registry helper
├── teensy_j2534.cpp / .def / .rc                        # x86/x64 SAE J2534-1/2 PassThru DLL source
├── LICENSE                                              # GNU General Public License v3.0 (GPL-3.0)
├── NOTICE                                               # Mandatory attribution notice (GPL-3.0 Sec. 7(b))
└── README.md                                            # Complete English documentation

# Windows binaries built & published by GitHub Actions on Releases (not committed in git):
# - Teensy4_J2534_Setup.exe         (Single-file UAC Setup, /MD x86/x64 DLLs)
# - Teensy4_J2534_Config.exe        (Win32 Settings & 3-Bus Self-Test Tool)
# - Teensy4_J2534_Windows_v1.3.0.zip (EXEs + README/LICENSE/NOTICE, ZIP_DEFLATED)
# - SHA256SUMS.txt                  (SHA-256 checksums for all Windows assets)
```

---

## Engineering & Lead Developer

Engineered by **[Ayem Kaan Yildirim](https://kaanyildirim.com/)** — *Automotive Systems & Energy Storage Engineer*.  
Companion diagnostic suite: [`AyemKaan/volvo-obd-pro`](https://github.com/AyemKaan/volvo-obd-pro).  
See [LICENSE](LICENSE) (GNU GPL-3.0) for terms of use and [`hardware_pcb_reference/ATTRIBUTION.md`](hardware_pcb_reference/ATTRIBUTION.md) for third-party PCB attribution. Not affiliated with PJRC, SAE International, Bosch, Volkswagen AG, Toyota, BMW, General Motors, Ford, Mercedes-Benz, Honda, or Volvo Car Corporation.

---

## License & Mandatory Attribution (GNU GPL-3.0 Section 7(b))

- **Author:** [Kaan Yıldırım (Ayem Kaan Yildirim)](https://kaanyildirim.com/) · [GitHub](https://github.com/AyemKaan) · [Repository](https://github.com/AyemKaan/teensy4-dual-can-j2534)
- **License:** Copyright (C) 2026 [Kaan Yıldırım](https://kaanyildirim.com/) — Licensed under the **GNU General Public License v3.0 (GPL-3.0)** (`SPDX-License-Identifier: GPL-3.0-or-later`). See [LICENSE](LICENSE).
- **Mandatory Attribution Notice (GNU GPL-3.0 Section 7(b)):** Any copy, fork, redistribution, or derivative work must visibly retain **`Kaan Yıldırım`**, **`https://kaanyildirim.com/`**, and **`https://github.com/AyemKaan/teensy4-dual-can-j2534`** in source headers, documentation, exported reports, console banners, and interactive user interfaces (*Appropriate Legal Notices*). Removing attribution or closing the source terminates license rights. See [NOTICE](NOTICE).
