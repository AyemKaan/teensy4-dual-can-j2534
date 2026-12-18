# Teensy 4.0 Dual-CAN SAE J2534-1/2 PassThru Suite & 3D Enclosure (`v1.2.0`)

<div align="center">

![Teensy 4.0 Dual-CAN J2534 3D Enclosure & Assembly Views](enclosure_3d/output/preview_views.png)

### Universal 32-bit & 64-bit Windows SAE J2534-1 (`04.04`) / J2534-2 PassThru Driver, Dual-FlexCAN Bridge Firmware & Support-Free 3D Printable Enclosure
**Lead Systems Engineer:** [Ayem Kaan Yildirim — Automotive Systems & Energy Storage Engineer](https://kaanyildirim.com/)  
**Single-File UAC Setup (`x86` + `x64` Embedded `/MT` Drivers) · Config & Self-Test Tool · Teensy 4.0 Firmware · PETG Dual-Clamp Case**

[![Release](https://img.shields.io/badge/Release-v1.2.0%20(%20FW%201.20.00%20)-blue.svg)](https://github.com/AyemKaan/teensy4-dual-can-j2534/releases)
[![API](https://img.shields.io/badge/SAE%20J2534-04.04%20%2B%20J2534--2%20(x86%20%2F%20x64)-success.svg)](#-2-sae-j2534-1--j2534-2-protocol-capabilities)
[![Hardware](https://img.shields.io/badge/Hardware-PJRC%20Teensy%204.0%20(Dual%20FlexCAN)-orange.svg)](#-3-hardware-wiring-33v-transceivers--third-party-pcb-credit)
[![3D Enclosure](https://img.shields.io/badge/3D%20Enclosure-Support--Free%20PETG%20STL%20%2F%203MF-0ea5e9.svg)](#-4-3d-printable-dual-clamp-enclosure-enclosure_3d)
[![License](https://img.shields.io/badge/License-Proprietary-red.svg)](LICENSE.md)
[![Language](https://img.shields.io/badge/Documentation-English%20(Default)%20%7C%20T%C3%BCrk%C3%A7e-blueviolet.svg)](#turkce)

</div>

---

> [!WARNING]
> **BENCH-VERIFIED HARDWARE & DUAL-CAN SCOPE NOTICE**
> - **Bench-Verified on Physical PJRC Teensy 4.0 (`i.MXRT1062` FlexCAN1 + FlexCAN2):** USB CDC `115200` baud handshake (including non-COM `pName` OEM connect strings and channel-less `PassThruOpen -> READ_VBATT -> PassThruClose` probe sequences), `PassThruReadVersion` (`FW=Teensy4.0-FlexCAN-1.20`, `DLL=1.20.00`, `API=04.04`), all 14 undecorated x86 & x64 `PassThru*` exports, 29-bit HS-CAN (`CAN_29BIT_ID` inheritance) loopback, MS-CAN Pin 3/11 switching (`CAN_PS` / `ISO15765_PS` supporting both `0x030B` and `0x0003000B`), `ISO15765_EXT_ADDR` (`0x80`) extended addressing loopback, multi-block `ISO15765_BS > 0` dual-FC reassembly, targeted FC matching + `ISO15765_WFT_MAX`, `0x0B/0x0C/0x0D` lookup table IOCTLs, `HS_CAN_TERMINATION`, `PassThruSetProgrammingVoltage(0 / 0xFFFFFFFF)`, `Teensy4_J2534_Config.exe --self-test`, SHA256 payload extraction integrity, and floating-guarded `READ_VBATT` with `IsVolvoDiagServerHost()` safety bypass.
> - **Dual-CAN Only Hardware Scope:** This release covers **Dual-CAN (`HS-CAN` + `MS-CAN`)** interfaces using external **3.3V CAN transceivers (`SN65HVD230` or `TJA1051T/3`)**. Legacy `K-Line (ISO9141/ISO14230)`, single-wire `SW-CAN`, and `DoIP/Ethernet` are **not** supported (`ISO9141=0`, `ISO14230=0`). Live OEM vehicle testing should be verified per target vehicle after installation.

---

## 1. Overview & System Architecture

**Teensy 4.0 Dual-CAN J2534** turns a **PJRC Teensy 4.0** (`i.MXRT1062` Dual FlexCAN + dual 3.3V CAN transceivers) into a native **32-bit and 64-bit Windows SAE J2534-1 (`04.04`) & J2534-2 PassThru** interface with **zero VC++ Redistributable dependencies**, complete with a custom-engineered **support-free 3D printable PETG enclosure**.

```mermaid
flowchart LR
    APP["32-bit / 64-bit OEM & Diagnostic Apps<br/>(Volvo OBD Pro, FORScan, ODIS, Techstream, ISTA+)"] <-->|"SAE J2534-1 / J2534-2 API<br/>Installed x86 / x64 PassThru Driver"| USB["USB CDC Bridge<br/>(115200 baud · VID_16C0)"]
    USB <-->|"64-MB HW RX FIFO + MB8 TX Queue"| MCU["PJRC Teensy 4.0<br/>(i.MXRT1062 · FW 1.20.00)"]
    MCU <-->|"CAN1: Pins 22 / 23<br/>3.3V Transceiver #1"| HS["HS-CAN Bus (500 kbps)<br/>OBD-II Pins 6 & 14"]
    MCU <-->|"CAN2: Pins 1 / 0<br/>3.3V Transceiver #2"| MS["MS-CAN Bus (125 kbps)<br/>OBD-II Pins 3 & 11"]
```

### Delivered Package Components (`v1.2.0`)
- **`Teensy4_J2534_Setup.exe` (Single-File UAC Setup):** Embeds both the 32-bit (`x86`) and 64-bit (`x64`) static `/MT` PassThru driver DLLs plus `Teensy4_J2534_Config.exe`, installs to `C:\Program Files (x86)\Teensy4_J2534\`, registers clean 32-bit (`WOW6432Node`) & 64-bit `HKLM\SOFTWARE\PassThruSupport.04.04\Teensy4_DualCAN_J2534` and `HKCU` keys, and creates `Uninstall.exe` + Start Menu + Add/Remove Programs entries (`/S`, `/install`, `/uninstall`).
- **`Teensy4_J2534_Config.exe` (Config & Self-Test Utility):** Pinned `COM` port or `AUTO` (`VID_16C0` detection), API `TraceLog` (`%LOCALAPPDATA%\Teensy4_J2534\j2534_trace.log`), one-click **Hardware & FlexCAN1/2 Loopback Self-Test** (`--self-test`), and optional **External OEM Voltage Mode (`12600 mV`)**.
- **`teensy4_j2534_fw/teensy4_j2534_fw.ino` + `.hex` (`FW=1.20.00`):** Runs on Teensy 4.0 with **64-MB hardware RX FIFO + `enableFIFOInterrupt()`**, ordered single-mailbox (`MB8`) TX queue (`kSwTxQueueCap = 64`) with `>35 ms` no-ACK BusOff recovery, 16 firmware-timed periodic TX slots, internal pulldown floating-pin check on Pin `14` (`A0`), and the `busInited[2]` guard preventing unclocked `FLEXCAN1`/`FLEXCAN2` register access during `CLOSE 0`.
- **`enclosure_3d/output/` (3D Printable Dual-Clamp Case):** Support-free `.stl` parts, tolerance test coupon, and combined 4-part `.3mf` print plate engineered for the `58.58 × 25.08 mm` carrier PCB and Teensy 4.0 with heatsink.
- **`hardware_pcb_reference/`:** Third-party community carrier PCB Gerber archive and attribution document.

---

## 2. SAE J2534-1 & J2534-2 Protocol Capabilities

- **Supported Protocol IDs:** `CAN (0x05)`, `ISO15765 (0x06)`, `CAN_PS (0x8004)`, `ISO15765_PS (0x8005)` (`10 kbps – 1 Mbps`).
- **Dual-Bus J2534-2 Pin Switching (`CFG_J1962_PINS = 0x8001` & Flag `0x20000000`):**
  - **Bus 1 (HS-CAN, default 500 kbps, Pins 6/14):** accepts `0x060E`, `0x0006000E`, `0x0E06`, `0x000E0006`.
  - **Bus 2 (MS-CAN, default 125 kbps, Pins 3/11):** accepts `0x030B`, `0x0003000B`, `0x0B03`, `0x000B0003`.
- **Full ISO 15765-2 (`ISO-TP`) Engine:**
  - Single Frame (`SF`), First Frame (`FF` + `START_OF_MESSAGE`), Consecutive Frames (`CF`), Flow Control (`FC`), `ISO15765_FRAME_PAD (0x40)`, and **5-byte Extended Addressing (`ISO15765_EXT_ADDR = 0x80`)** across TX, RX, filters, and periodic `TesterPresent` framing.
  - Emits automatic multi-block Flow Control frames when `ISO15765_BS > 0` (`STmin` honored), performs targeted `FLOW_CONTROL_FILTER` matching, and enforces `ISO15765_WFT_MAX (0x25)` alongside `CFG_BS_TX (0x22)` / `CFG_STMIN_TX (0x23)`.
- **OEM Compatibility Extensions:**
  - Honors `ComPort` override and `VID_16C0` discovery even when OEM callers pass non-COM connection strings in `PassThruOpen(pName)`.
  - Automatic `CAN_29BIT_ID` inheritance from `PassThruConnect` channel flags in `PassThruWriteMsgs` and `PassThruStartPeriodicMsg` when per-frame `TxFlags` omits it.
  - Up to **128 message filters per channel** (`PASS_FILTER`, `BLOCK_FILTER`, `FLOW_CONTROL_FILTER`).
  - Handles `CLEAR_FUNCT_MSG_LOOKUP_TABLE (0x0B)`, `ADD_TO_FUNCT_MSG_LOOKUP_TABLE (0x0C)`, `DELETE_FROM_FUNCT_MSG_LOOKUP_TABLE (0x0D)`, `CFG_HS_CAN_TERMINATION (0x8003)`, `CFG_CAN_MIXED_FORMAT (0x8000)`, `CLEAR_RX_BUFFER`, `CLEAR_TX_BUFFER`, `CLEAR_MSG_FILTERS`, `CLEAR_PERIODIC_MSGS`, and `PassThruSetProgrammingVoltage(0 / 0xFFFFFFFF)`.
- **Floating-Guarded `READ_VBATT` & External OEM Voltage Mode:**
  - If Pin `14` (`A0`) has no voltage divider, Teensy's pulldown guard detects the floating pin and returns `0 mV`.
  - Enabling **`12600 mV` (`12.6V`) External OEM Voltage Mode** in `Teensy4_J2534_Config.exe` helps strict OEM tools proceed without `0V` blocking when no divider is wired, while `IsVolvoDiagServerHost()` automatically bypasses the override whenever `volvo_diag_server.exe` queries `READ_VBATT`.

---

## 3. Hardware Wiring, 3.3V Transceivers & Third-Party PCB Credit

> [!CAUTION]
> **Teensy 4.0 GPIO Pins Are Strictly 3.3V (NOT 5V Tolerant)**
> Never wire a 5V CAN transceiver (`MCP2551`, `TJA1050`) RXD pin directly to Teensy 4.0 (`i.MXRT1062`). Use only **3.3V CAN transceivers** such as **`SN65HVD230`** or **`TJA1051T/3`**.

| Signal / Bus | Teensy 4.0 Pin | Transceiver / Circuit | OBD-II J1962 Pin |
| :--- | :--- | :--- | :--- |
| **HS-CAN (500 kbps, `CAN1`)** | Pin `22` (`CTX1`) / Pin `23` (`CRX1`) | 3.3V `SN65HVD230` #1 (`TXD` / `RXD`) | Pin `6` (`CAN-H`) / Pin `14` (`CAN-L`) |
| **MS-CAN (125 kbps, `CAN2`)** | Pin `1` (`CTX2`) / Pin `0` (`CRX2`) | 3.3V `SN65HVD230` #2 (`TXD` / `RXD`) | Pin `3` (`CAN-H`) / Pin `11` (`CAN-L`) |
| **Optional `VBATT` Sense** | Pin `14` (`A0`) | `100 kΩ` (to Pin 16) + `22 kΩ` (to GND) | Pin `16` (`+12V`) & Pins `4/5` (`GND`) |
| **Isolated Pins (PCB Netlist)** | Pins `2`, `3` | Forced `INPUT_DISABLE` in firmware | Internal PCB trace (no OBD link) |

> [!NOTE]
> **Third-Party Community Carrier PCB Attribution (`hardware_pcb_reference/`)**
> The carrier PCB Gerber archive ([`W123645ASH17_P2_CEM_Pin_Decoder_PCBWay_Community.zip`](hardware_pcb_reference/W123645ASH17_P2_CEM_Pin_Decoder_PCBWay_Community.zip), `58.58 × 25.08 mm`) was **NOT designed by Ayem Kaan Yildirim**. It was sourced online from **PCBWay Community** (Gerber metadata owner: **Kiel Bryant**, project `P2 CEM Pin Decoder`, derived from the `vtl/volvo-cem-cracker` Dual-CAN Teensy 4.0 layout) and is included purely as a matching hardware reference for the 3D enclosure. See [`hardware_pcb_reference/ATTRIBUTION.md`](hardware_pcb_reference/ATTRIBUTION.md).

---

## 4. 3D Printable Dual-Clamp Enclosure (`enclosure_3d/`)

Custom-engineered, ready-to-slice `.stl` and `.3mf` enclosure files designed specifically around the `58.58 × 25.08 × 1.57 mm` carrier PCB and a Teensy 4.0 fitted with a `21 mm` top heatsink.

### Key Mechanical Features
- **Outer Shell:** `142.70 × 33.00 × 30.96 mm` (`0.72 mm` 45° chamfers, `1.86–2.48 mm` solid walls, zero supports required).
- **Dual "Üçlü-Priz" Strain-Relief Cable Clamps:**
  - **Front Micro-USB Clamp (`04_usb_kablo_kelepcesi.stl`):** Clamps `Ø3.0–4.8 mm` USB cables inside a dedicated `22 mm` plug bay (`Ø5.70 mm` non-pinching wall exit).
  - **Rear OBD Cable Clamp (`03_obd_kablo_kelepcesi.stl`):** Clamps `Ø7.0–7.3 mm` OBD-II harnesses (`Ø8.10 mm` non-pinching wall exit) ahead of the 4-pin `JST-XH` header.
- **PCB Cradle & Thermal Design:** Conical corner locating pins (`Ø2.55 → 1.90 mm`), front/rear axial stops, relaxed side cradle ribs, 4 lid hold-down pillars, 5 top heatsink cooling slots (`14 × 2.1 mm`), and a `Ø3.2 mm` Teensy `PROG` button access hole.
- **Tolerance Test Coupon (`05_tolerans_testi.stl`):** ~`4 g` (~6-minute) fit test covering M3 self-tapping stepped pilot holes, M3 clearance holes, PCB locating pin, and cable U-notches before printing the full plate.

### Recommended Print Settings & BOM (`PETG`, `0.6 mm` Nozzle)
- **Ready Build Plate:** [`enclosure_3d/output/hepsi_tek_tabla.3mf`](enclosure_3d/output/hepsi_tek_tabla.3mf) (centered for a `250 × 250 mm` bed; ~`45 g` PETG total)
- **Slicer Settings:** `PETG`, `0.6 mm` nozzle (`0.62 mm` line width), `0.24 mm` layer height, `3` walls, `15%` Gyroid infill, **Supports: OFF**.
- **Fasteners:** `8 × M3` self-tapping or machine screws (`4` corner lid screws + `2` USB clamp screws + `2` OBD clamp screws).

---

## 5. OEM & Aftermarket Software Compatibility Matrix

Because the Dual-CAN hardware provides physical transceivers for **HS-CAN (Pins 6/14)** and **MS-CAN (Pins 3/11)** only, K-Line (`ISO9141`/`ISO14230`), Single-Wire GM GMLAN (`Pin 1`), DoIP/Ethernet, and CAN-FD are disabled in Registry (`ISO9141=0`, `ISO14230=0`).

| OEM / Diagnostic Suite | Status | Notes & Required Setup |
| :--- | :---: | :--- |
| **[Volvo OBD Professional (`AyemKaan/volvo-obd-pro`)](https://github.com/AyemKaan/volvo-obd-pro)** | ✅ HS+MS CAN | Native simultaneous dual-bus **P1 / P2 (2005+) / P3** HS-CAN (500k) + MS-CAN (125k) via J2534-2 `CAN_PS` ✅. |
| **Ford / Mazda (`FORScan`)** | ✅ HS+MS CAN | Native dual-bus pin switching (`0x0003000B`) switches between HS-CAN (6/14) and MS-CAN (3/11) ✅. |
| **VW / Audi / Seat / Skoda (`ODIS`)** | ⚠️ CAN Models ✅ | **2005–2019 CAN / TP2.0 / UDS** models (choose **PassThru** in ODIS setup + enable `12.6V` in Config GUI). K-Line (`<2004`) and DoIP / CAN-FD (`2020+`) ❌. |
| **Toyota / Lexus (`Techstream`)** | ⚠️ CAN Models ✅ | **2006+ CAN** ECUs and `0x750` `ISO15765_EXT_ADDR` body modules ✅ (enable `12.6V` in Config GUI). Legacy K-Line (`<2006`) ❌. |
| **BMW (`ISTA+`)** | ⚠️ D-CAN ✅ | **03/2007+ E-series D-CAN** (`0x6F1` `ISO15765_EXT_ADDR`) ✅. Requires **`BMW PassThruD` (`PthrDConf.exe`)** + `EDIABAS.INI` `interface = STD:PASSTHRUD` + `12.6V` toggle. K-Line ❌. |
| **GM / Opel (`GDS 2` / `DPS`)** | ⚠️ HS/MS-CAN ✅ | Detected in `Device Explorer`; supports HS/MS-CAN ✅; single-wire **SW-CAN (Pin 1)** ❌. |
| **JLR (`SDD`), Mercedes (`Xentry PassThru`), Honda (`i-HDS`), Suzuki** | ✅ / ⚠️ CAN ✅ | Standard CAN / ISO15765 ECUs (and JLR MS-CAN) ✅; K-Line / DoIP models ❌. |

---

## 6. Quick Start & Installation

1. **Flash Teensy 4.0 Firmware (`FW=1.20.00`):**
   - Flash the precompiled [`teensy4_j2534_fw/build/teensy4_j2534_fw.ino.hex`](teensy4_j2534_fw/build/teensy4_j2534_fw.ino.hex) via Teensy Loader, or open [`teensy4_j2534_fw/teensy4_j2534_fw.ino`](teensy4_j2534_fw/teensy4_j2534_fw.ino) in Arduino IDE (Board: `Teensy 4.0`, USB Type: `Serial`).
2. **Install the Windows System-Wide J2534 Driver (`v1.2.0`):**
   - Download and run **`Teensy4_J2534_Setup.exe`** from [GitHub Releases](https://github.com/AyemKaan/teensy4-dual-can-j2534/releases) (or the repo root) → approve **UAC** → click **"Sürücüyü Kur (Yükle)"**.
3. **Configure & Verify Hardware:**
   - Launch **`Teensy4_J2534_Config.exe`**, click **"Donanım & Loopback Testi"** (or run `Teensy4_J2534_Config.exe --self-test`), and optionally enable **`12.6V` External OEM Voltage Mode** if testing strict OEM suites without a Pin 14 resistor divider.

---

## 7. Repository Structure

```text
├── enclosure_3d/
│   └── output/
│       ├── 01_alt_govde.stl         # Bottom body with PCB standoffs & cable saddles
│       ├── 02_ust_kapak.stl         # Top lid with heatsink vents, prog hole & pillars
│       ├── 03_obd_kablo_kelepcesi.stl
│       ├── 04_usb_kablo_kelepcesi.stl
│       ├── 05_tolerans_testi.stl    # Fast 4g fit/tolerance test coupon
│       ├── hepsi_tek_tabla.3mf      # Combined 4-part print plate (250×250 mm bed)
│       └── preview_views.png        # Multi-view assembly & cross-section render
├── hardware_pcb_reference/
│   ├── ATTRIBUTION.md               # Third-party PCB author credit (Kiel Bryant / PCBWay)
│   └── W123645ASH17_P2_CEM_Pin_Decoder_PCBWay_Community.zip
├── teensy4_j2534_fw/
│   ├── build/
│   │   └── teensy4_j2534_fw.ino.hex # Precompiled Teensy 4.0 firmware (FW=1.20.00)
│   └── teensy4_j2534_fw.ino         # 64-MB RX FIFO + Dual-FlexCAN USB bridge firmware
├── LICENSE.md                       # Software, firmware & enclosure license (+ PCB exclusion)
├── README.md                        # Documentation (English + Türkçe)
├── Teensy4_J2534_Config.exe         # Win32 Settings & Self-Test Utility
└── Teensy4_J2534_Setup.exe          # Single-file UAC Setup (embeds x86/x64 DLLs & Config)
```

---

<a id="turkce"></a>

<details>
<summary><strong>🇹🇷 Türkçe Özet, Kurulum &amp; 3D Kutu Kılavuzu (Açmak için tıklayın)</strong></summary>

### Genel Bakış (`v1.2.0` / `FW=1.20.00`)
Bu paket; **PJRC Teensy 4.0 (`i.MXRT1062` Çift FlexCAN)** donanımını Windows 10/11 üzerinde tüm **32-bit (`x86`) ve 64-bit (`x64`) OEM ve satış sonrası diyagnostik yazılımlarla** uyumlu evrensel bir **SAE J2534-1 (`04.04`) / J2534-2 PassThru** arayüzüne dönüştüren tek dosyalık kurulum sihirbazı, yapılandırma/test aracı, firmware ve **desteksiz 3D yazıcı muhafaza kutusunu** içerir.

- **Sadece Çift Hatlı CAN (`HS-CAN` + `MS-CAN`):** `HS-CAN` (Pin 6/14, 500 kbps) ve `MS-CAN` (Pin 3/11, 125 kbps) desteklenir (`K-Line`, `SW-CAN` ve `DoIP` desteklenmez).
- **3.3V Uyarısı:** Teensy 4.0 pinleri **5V toleranssızdır**; yalnızca **`SN65HVD230`** veya **`TJA1051T/3`** gibi **3.3V CAN transceiver** kullanın.
- **Üçüncü Parti PCB Atfı (`hardware_pcb_reference/`):** Taşıyıcı PCB arşivi (`58.58 × 25.08 mm`) Ayem Kaan Yildirim tarafından çizilmemiştir; **Kiel Bryant / PCBWay Community (`P2 CEM Pin Decoder`)** kaynaklı olup yalnızca 3D kutu ölçülerine referans olarak eklenmiştir.

### 3 Adımda Kurulum &amp; Test
1. **Firmware Yükleme:** [`teensy4_j2534_fw/build/teensy4_j2534_fw.ino.hex`](teensy4_j2534_fw/build/teensy4_j2534_fw.ino.hex) dosyasını Teensy Loader ile karta yazın (veya [`teensy4_j2534_fw.ino`](teensy4_j2534_fw/teensy4_j2534_fw.ino) dosyasını Arduino IDE üzerinden `Teensy 4.0` / `USB Type: Serial` seçerek yükleyin).
2. **Sürücü Kurulumu:** **`Teensy4_J2534_Setup.exe`** dosyasını çalıştırın → **UAC** onayı verin → **"Sürücüyü Kur (Yükle)"** butonuna tıklayın (32-bit ve 64-bit sürücüleri otomatik kaydeder).
3. **Donanım Testi &amp; Voltaj Ayarı:** **`Teensy4_J2534_Config.exe`** içinden **"Donanım &amp; Loopback Testi"** ile CAN1/CAN2 haberleşmesini doğrulayın. Pin `14` (`A0`) üzerinde donanımsal voltaj bölücü yoksa ODIS/ISTA+/Techstream gibi yazılımlar için **`Harici OEM Voltaj Modu (12.6V)`** kutusunu açabilirsiniz (`volvo_diag_server.exe` çağrılarında gerçek voltaj okunmaya devam eder).

### 3D Yazıcı Muhafaza Kutusu (`enclosure_3d/output/`)
- **Ölçüler:** `142.70 × 33.00 × 30.96 mm` (desteksiz baskı, ön Micro-USB + arka OBD kablo kelepçeli, `5` soğutucu kanallı, `PROG` buton delikli).
- **Önerilen PETG Baskı Ayarları:** `0.6 mm` nozül (`0.62 mm` hat kalınlığı), `0.24 mm` katman, `3` duvar, `%15` Gyroid dolgu, **Destek: KAPALI** (~`45 g` PETG). Önce [`05_tolerans_testi.stl`](enclosure_3d/output/05_tolerans_testi.stl) (~`4 g`) basıp M3 vida ve kablo geçişlerini kontrol etmeniz önerilir; 4 parçalık hazır tabla [`hepsi_tek_tabla.3mf`](enclosure_3d/output/hepsi_tek_tabla.3mf) dosyasındadır.

</details>

---

## Engineering & Lead Developer

Engineered by **[Ayem Kaan Yildirim](https://kaanyildirim.com/)** — *Automotive Systems & Energy Storage Engineer*.  
Companion diagnostic suite: [`AyemKaan/volvo-obd-pro`](https://github.com/AyemKaan/volvo-obd-pro).  
See [LICENSE.md](LICENSE.md) for terms of use and [`hardware_pcb_reference/ATTRIBUTION.md`](hardware_pcb_reference/ATTRIBUTION.md) for third-party PCB attribution. Not affiliated with PJRC, SAE International, Bosch, Volkswagen AG, Toyota, BMW, General Motors, Ford, or Volvo Car Corporation.
