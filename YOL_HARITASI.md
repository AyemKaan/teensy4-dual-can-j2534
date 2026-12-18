# Teensy 4.0 Çift Hatlı SAE J2534-1/2 Sürücü, Firmware & 3D Kutu (`v1.2.0`)

<div align="center">

![3D Kutu Önizleme ve Montaj Kesitleri](enclosure_3d/output/preview_views.png)

</div>

Bu proje; **PJRC Teensy 4.0 (`i.MXRT1062` Çift FlexCAN)** donanımını Windows 10/11 üzerinde tüm **32-bit (`x86`) ve 64-bit (`x64`) OEM ve satış sonrası diyagnostik yazılımlarla** uyumlu evrensel bir **SAE J2534-1 (`04.04`) / J2534-2 PassThru** arayüzüne dönüştüren tek dosyalık kurulum sihirbazı, yapılandırma/test aracı, Teensy firmware'i (`.ino` + `.hex`) ve desteksiz (support-free) **3D yazıcı muhafaza kutusudur**.

---

> [!WARNING]
> **DONANIM DOĞRULAMA & ÇİFT HATLI CAN KAPSAMI (`v1.2.0` / `FW=1.20.00`)**
> - **Fiziksel Teensy 4.0 Üzerinde Masaüstü Doğrulananlar:**
>   - `FW=1.20.00` (**64-MB donanım RX FIFO + `enableFIFOInterrupt()`**, sıralı tek-mailbox `MB8` TX kuyruğu ve saat sinyali kapalıyken bus kilitlenmesini önleyen **`CLOSE 0` (`busInited[2]`) koruması**).
>   - Hem **32-bit (`x86`)** hem **64-bit (`x64`)** sürücüler üzerinde 14 `PassThru*` exportu, COM dışı `pName` OEM bağlanma dizgileri (`J2534-2:...`), kanalsız `Open -> READ_VBATT -> Close` sondası, çoklu blok `ISO15765_BS > 0` çift Flow Control, `ISO15765_EXT_ADDR` genişletilmiş adresleme, hedefe özel FC + `WFT_MAX`, `29-bit` kanal kalıtımı, 128 filtre/kanal, `0x0B/0x0C/0x0D` IOCTL'leri, `HS_CAN_TERMINATION`, `Voltage=0/0xFFFFFFFF`, `IsVolvoDiagServerHost()` voltaj kilidi, `Teensy4_J2534_Config.exe --self-test` ve SHA256 çıkarma bütünlüğü.
> - **Yalnızca Çift Hatlı CAN (`HS-CAN` + `MS-CAN`):** Bu sürüm yalnızca harici **3.3V CAN transceiver (`SN65HVD230` veya `TJA1051T/3`)** kullanan çift CAN yapısını içerir (`K-Line`, `SW-CAN` ve `DoIP` desteklenmez). Gerçek araç testi her hedef marka için kurulum sonrası araç üzerinde doğrulanmalıdır.

---

## 1. Paket Bileşenleri

| Bileşen | Görevi |
| :--- | :--- |
| **`Teensy4_J2534_Setup.exe`** | Tek dosyalık UAC kurulum sihirbazı. İçine gömülü 32-bit (`x86`) / 64-bit (`x64`) statik `/MT` PassThru DLL'lerini ve ayar aracını `C:\Program Files (x86)\Teensy4_J2534\` içine kurar; 32-bit (`WOW6432Node`) ve 64-bit `HKLM\SOFTWARE\PassThruSupport.04.04\Teensy4_DualCAN_J2534`, `HKCU`, Program Ekle/Kaldır (`Uninstall.exe`) ve Başlat Menüsü kısayollarını ekler (`/S`, `/install`, `/uninstall`). |
| **`Teensy4_J2534_Config.exe`** | COM port seçimi (`AUTO` / sabit), **Harici OEM Voltaj Modu (`12.6V`)**, API `TraceLog`, Registry durumu ve tek tık **Donanım & FlexCAN1/2 Loopback Testi** (`--self-test`) aracı. |
| **`teensy4_j2534_fw.ino` + `.hex`** | Teensy 4.0 USB-Serial (`115200`) ↔ Dual FlexCAN1/2 köprü firmware'i (64-MB FIFO + sıralı TX + floating ADC testi; derlenmiş `.hex` dahil). |
| **`enclosure_3d/output/`** | Desteksiz PETG baskı için hazır `.stl` parçaları, tolerans test kuponu ve tek tabla `.3mf` dosyası. |
| **`hardware_pcb_reference/`** | Üçüncü parti topluluk PCB Gerber arşivi ve atıf belgesi. |

---

## 2. Desteklenen J2534 Özellikleri & Protokol Mimarisi

- **Protokoller:** `CAN (0x05)`, `ISO15765 (0x06)`, `CAN_PS (0x8004)`, `ISO15765_PS (0x8005)` (`10 kbps – 1 Mbps`).
- **J2534-2 Çift Hatlı Pin Anahtarlama (`CFG_J1962_PINS = 0x8001` & Bayrak `0x20000000`):**
  - **HS-CAN (Veri Yolu 1, Pin 6/14):** `0x060E`, `0x0006000E`, `0x0E06`, `0x000E0006`.
  - **MS-CAN (Veri Yolu 2, Pin 3/11):** `0x030B`, `0x0003000B`, `0x0B03`, `0x000B0003`.
- **Tam ISO 15765-2 (`ISO-TP`) Katmanı:**
  - Tek çerçeve (`SF`), çoklu çerçeve (`FF` + `START_OF_MESSAGE`, `CF`, `FC`), `ISO15765_FRAME_PAD (0x40)` ve **`ISO15765_EXT_ADDR (0x80)`** 5-baytlık genişletilmiş adresleme.
  - `ISO15765_BS > 0` için çoklu blok FC gönderimi, `ISO15765_STMIN` / `CFG_BS_TX` / `CFG_STMIN_TX` zamanlaması, hedefe özel FC eşleştirme ve `ISO15765_WFT_MAX`.
- **OEM İstemci Uyumluluğu:**
  - `PassThruOpen(pName)` içinde COM olmayan bağlantı dizgilerinde bile ayarlı `ComPort` + `VID_16C0` taramasını çalıştırır.
  - Kanal `CAN_29BIT_ID` ile açıldığında `PassThruWriteMsgs` / `PassThruStartPeriodicMsg` için 29-bit ID bayrağını otomatik kalıtır.
  - Kanal başına **128 filtre**, `0x0B/0x0C/0x0D` lookup tablosu, `CFG_HS_CAN_TERMINATION (0x8003)`, `PassThruSetProgrammingVoltage(0 / 0xFFFFFFFF)` ve periyodik donanım TX.
  - **Güvenli `READ_VBATT`:** Pin `14` boşta ise dahili pull-down testi ile `0 mV` döner. Katı OEM yazılımları için Config aracından **`12.6V` Harici OEM Voltaj Modu** açılabilir; `IsVolvoDiagServerHost()` koruması sayesinde `volvo_diag_server.exe` çağrılarında bu mod otomatik devre dışı kalır.

---

## 3. Teensy 4.0 Çift Hatlı 3.3V CAN Bağlantı Şeması & PCB Atfı

> [!CAUTION]
> **Teensy 4.0 Pinleri Yalnızca 3.3V Destekler (5V Toleranssızdır!)**
> Teensy 4.0 (`i.MXRT1062`) bacakları 5V'a dayanıklı **değildir**. Yalnızca **`SN65HVD230`** veya **`TJA1051T/3`** gibi **3.3V CAN transceiver** kullanın; 5V `MCP2551`/`TJA1050` RXD ucunu doğrudan bağlamayın.

| Hat / Sinyal | Teensy 4.0 Pini | Transceiver / Devre | OBD-II Soket Pini |
| :--- | :--- | :--- | :--- |
| **HS-CAN (500 kbps, `CAN1`)** | Pin `22` (`CTX1`) / Pin `23` (`CRX1`) | 3.3V `SN65HVD230` #1 (`TXD`/`RXD`) | Pin `6` (`CAN-H`) / Pin `14` (`CAN-L`) |
| **MS-CAN (125 kbps, `CAN2`)** | Pin `1` (`CTX2`) / Pin `0` (`CRX2`) | 3.3V `SN65HVD230` #2 (`TXD`/`RXD`) | Pin `3` (`CAN-H`) / Pin `11` (`CAN-L`) |
| **Opsiyonel `VBATT` Ölçümü** | Pin `14` (`A0`) | `100 kΩ` (Pin 16'ya) + `22 kΩ` (GND'ye) | Pin `16` (`+12V`) & Pin `4/5` (`GND`) |
| **İzole Pinler (PCB Netlist)** | Pin `2`, `3` | Firmware'de `INPUT_DISABLE` | Dahili PCB izi (OBD bağlantısı yok) |

> [!NOTE]
> **Üçüncü Parti Topluluk PCB Atfı (`hardware_pcb_reference/`)**
> [`hardware_pcb_reference/W123645ASH17_P2_CEM_Pin_Decoder_PCBWay_Community.zip`](hardware_pcb_reference/W123645ASH17_P2_CEM_Pin_Decoder_PCBWay_Community.zip) arşivindeki taşıyıcı PCB (`58.58 × 25.08 mm`) **Ayem Kaan Yildirim tarafından çizilmemiştir**. İnternetten **PCBWay Community** üzerinden alınmıştır (Gerber metadata sahibi: **Kiel Bryant**, `P2 CEM Pin Decoder` projesi; `vtl/volvo-cem-cracker` Dual-CAN yerleşimi tabanlı). Yalnızca 3D kutu ölçülerine referans olarak eklenmiştir; ayrıntılar için [`hardware_pcb_reference/ATTRIBUTION.md`](hardware_pcb_reference/ATTRIBUTION.md) dosyasına bakın.

---

## 4. 3D Yazıcı Muhafaza Kutusu (`enclosure_3d/`)

`58.58 × 25.08 mm` taşıyıcı PCB ve `21 mm` soğutuculu Teensy 4.0 için hazırlanmış, **desteksiz (support-free)** basılabilen çift kelepçeli muhafaza:

- **Dış Ölçüler:** `142.70 × 33.00 × 30.96 mm`.
- **Çift Kablo Kelepçesi:** Ön tarafta Micro-USB kablo (`Ø3.0–4.8 mm`) için `04_usb_kablo_kelepcesi.stl`, arka tarafta OBD kablosu (`Ø7.0–7.3 mm`) için `03_obd_kablo_kelepcesi.stl`.
- **Isı & Erişim:** Üst kapakta `5` adet soğutucu hava kanalı (`14 × 2.1 mm`), Teensy `PROG` butonu erişim deliği, konik PCB yerleştirme pimleri ve 4 köşe sabitleme direği.
- **Baskı Ayarları (`PETG`):** `0.6 mm` nozül (`0.62 mm` hat kalınlığı), `0.24 mm` katman yüksekliği, `3` duvar, `%15` Gyroid dolgu, **Destek: KAPALI** (~`45 g` PETG). Tam baskı öncesi [`05_tolerans_testi.stl`](enclosure_3d/output/05_tolerans_testi.stl) (~`4 g`) ile vida ve kablo toleransını test edebilirsiniz; tüm parçalar [`hepsi_tek_tabla.3mf`](enclosure_3d/output/hepsi_tek_tabla.3mf) dosyasında hazırdır.

---

## 5. OEM & Teşhis Yazılımı Uyumluluk Matrisi

Kartınızda yalnızca çift CAN transceiver (**HS-CAN Pin 6/14** + **MS-CAN Pin 3/11**) bulunduğu için `K-Line (ISO9141/ISO14230)`, GM tek telli `SW-CAN (Pin 1)` ve `DoIP/Ethernet` Registry'de kapalı (`0`) tutulur:

| Marka / Yazılım | Durum | Kapsam & Gerekli Ayarlar |
| :--- | :---: | :--- |
| **[Volvo OBD Pro (`AyemKaan/volvo-obd-pro`)](https://github.com/AyemKaan/volvo-obd-pro)** | ✅ HS+MS CAN | Eş zamanlı **P1 / P2 (2005+) / P3** HS-CAN (500k) + MS-CAN (125k) desteği ✅. |
| **Ford / Mazda (`FORScan`)** | ✅ HS+MS CAN | HS-CAN (6/14) ve MS-CAN (3/11) otomatik geçişli ✅. |
| **VW / Audi / Seat / Skoda (`ODIS`)** | ⚠️ CAN Modelleri ✅ | **2005–2019 CAN / TP2.0 / UDS** araçlar (**PassThru** seçin + Config'de `12.6V` açın). Eski K-Line (`<2004`) ve DoIP / CAN-FD (`2020+`) ❌. |
| **Toyota / Lexus (`Techstream`)** | ⚠️ CAN Modelleri ✅ | **2006+ CAN** ve `0x750` `ISO15765_EXT_ADDR` gövde modülleri ✅ (`12.6V` açın). Eski K-Line (`<2006`) ❌. |
| **BMW (`ISTA+`)** | ⚠️ D-CAN ✅ | **03/2007+ E-kasa D-CAN** (`0x6F1` `ISO15765_EXT_ADDR`) ✅. **`BMW PassThruD` (`PthrDConf.exe`)** + `EDIABAS.INI` `interface = STD:PASSTHRUD` + `12.6V` ayarı gerektirir. Eski K-Line ❌. |
| **GM / Opel (`GDS 2` / `DPS`)** | ⚠️ HS/MS-CAN ✅ | `Device Explorer`'da görünür; HS-CAN + MS-CAN ✅, tek telli **SW-CAN (Pin 1)** ❌. |
| **JLR (`SDD`) / Mercedes (`Xentry PassThru`) / Honda (`i-HDS`) / Suzuki** | ✅ / ⚠️ CAN ✅ | Standart CAN / ISO15765 modülleri (ve JLR MS-CAN) ✅; K-Line / DoIP ❌. |

---

## 6. Kurulum & Test

1. **Firmware Yükleme (`FW=1.20.00`):** [`teensy4_j2534_fw/build/teensy4_j2534_fw.ino.hex`](teensy4_j2534_fw/build/teensy4_j2534_fw.ino.hex) dosyasını Teensy Loader ile yükleyin veya [`teensy4_j2534_fw/teensy4_j2534_fw.ino`](teensy4_j2534_fw/teensy4_j2534_fw.ino) dosyasını Arduino IDE (`Teensy 4.0`, `USB Type: Serial`) üzerinden karta aktarın.
2. **Tek Tık Sistem Kurulumu:** **`Teensy4_J2534_Setup.exe`** dosyasına çift tıklayın → **UAC** onayı verin → **"Sürücüyü Kur (Yükle)"** butonuna basın.
3. **Donanım Testi & OEM Voltaj Ayarı:** **`Teensy4_J2534_Config.exe`** içinden **"Donanım & Loopback Testi"** yapın; gerekiyorsa **`Harici OEM Voltaj Modu (12.6V)`** kutusunu işaretleyip kaydedin.

---

## 7. Klasör Yapısı

```text
├── enclosure_3d/
│   └── output/
│       ├── 01_alt_govde.stl         # PCB yükselticili alt gövde & kablo yatakları
│       ├── 02_ust_kapak.stl         # Soğutucu kanallı ve PROG delikli üst kapak
│       ├── 03_obd_kablo_kelepcesi.stl
│       ├── 04_usb_kablo_kelepcesi.stl
│       ├── 05_tolerans_testi.stl    # Hızlı 4g tolerans test kuponu
│       ├── hepsi_tek_tabla.3mf      # 4 parçalık hazır baskı tablası
│       └── preview_views.png        # Çok açılı montaj & kesit görseli
├── hardware_pcb_reference/
│   ├── ATTRIBUTION.md               # Üçüncü parti PCB atıfı (Kiel Bryant / PCBWay)
│   └── W123645ASH17_P2_CEM_Pin_Decoder_PCBWay_Community.zip
├── teensy4_j2534_fw/
│   ├── build/
│   │   └── teensy4_j2534_fw.ino.hex # Hazır derlenmiş Teensy 4.0 firmware (FW=1.20.00)
│   └── teensy4_j2534_fw.ino         # Teensy 4.0 64-MB RX FIFO + Dual-FlexCAN firmware
├── LICENSE.md                       # Lisans ve kullanım koşulları
├── README.md                        # İngilizce teknik dokümantasyon
├── Teensy4_J2534_Config.exe         # Ayar ve Donanım Loopback Test Aracı
├── Teensy4_J2534_Setup.exe          # Tek dosyalık UAC Windows Kurulum Sihirbazı
└── YOL_HARITASI.md                  # Türkçe teknik dokümantasyon (bu dosya)
```
