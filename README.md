# TH Sarabun Prank Font Editor

_เครื่องมือแก้ไข Unicode-to-glyph mapping ภายในฟอนต์ TrueType/OpenType สำหรับศึกษาโครงสร้าง SFNT, `cmap`, `name` และ checksum ด้วยภาษา C11_

[![Language](https://img.shields.io/badge/language-C11-00599C?style=flat-square&logo=c)](https://en.cppreference.com/w/c/11)
[![Platform](https://img.shields.io/badge/platform-Windows-0078D4?style=flat-square&logo=windows)](https://www.microsoft.com/windows)
![UI](https://img.shields.io/badge/UI-Win32%20API-5C2D91?style=flat-square)
![Dependencies](https://img.shields.io/badge/runtime%20dependencies-none-2EA44F?style=flat-square)

---

## ✨ ภาพรวม

โปรเจกต์นี้เป็น TTF parser/editor ที่เขียนด้วยภาษา C โดยไม่ใช้ไลบรารีแก้ฟอนต์ภายนอก โปรแกรมสามารถเปิดฟอนต์ แสดงตัวอักษรใน `cmap` แก้ mapping ระหว่าง Unicode และ glyph แล้วสร้างฟอนต์ไฟล์ใหม่โดยไม่เขียนทับต้นฉบับ

ค่าเริ่มต้นสร้างฟอนต์ชื่อ `TH Sarabun Prank` และกำหนด mapping ดังนี้

| ตัวอักษรที่พิมพ์ | Source Unicode | ใช้ glyph จาก | Target Unicode |
| --- | --- | --- | --- |
| ก | `U+0E01` | ค | `U+0E04` |
| ข | `U+0E02` | ค | `U+0E04` |
| ง | `U+0E07` | ค | `U+0E04` |
| ส | `U+0E2A` | ค | `U+0E04` |

> ⚠️ **คำเตือน:** ใช้กับสำเนาฟอนต์เท่านั้น ห้ามเลือกไฟล์เดียวกันเป็นทั้ง input และ output และไม่ควรแก้ไฟล์ภายใน `C:\Windows\Fonts` โดยตรง

## 🚀 ความสามารถ

- อ่านและตรวจสอบ SFNT/TrueType table directory แบบ bounds-checked
- แสดงตัวอักษร BMP ทุกตัวที่มี mapping พร้อมค่า `U+XXXX` และ glyph ID
- เลือกตัวอักษรจากรายการแล้วกำหนด `Source Unicode → Target Unicode` ได้ใน UI
- รองรับ custom mappings สูงสุด 64 รายการต่อการสร้างหนึ่งครั้ง
- สร้าง `cmap` format 4 ใหม่โดยรักษา mapping อื่นที่มีอยู่
- เปลี่ยนชื่อ family เป็น `TH Sarabun Prank`
- เปลี่ยน PostScript name เป็น `THSarabunPrank`
- จัดตำแหน่ง SFNT tables แบบ 4-byte aligned
- คำนวณ table checksum และ `head.checkSumAdjustment` ใหม่
- นำ `DSIG` เดิมออก เนื่องจากลายเซ็นเดิมใช้กับข้อมูลที่แก้ไขแล้วไม่ได้
- ตรวจ input และ output ไม่ให้เป็นไฟล์เดียวกัน

## 🧭 ขั้นตอนการทำงาน

```mermaid
flowchart LR
    accTitle: Font Editing Workflow
    accDescr: The application validates a copied font, reads its cmap, accepts custom Unicode mappings, rebuilds affected tables, recalculates checksums, and writes a separate output font.

    select_font(["เลือกสำเนาฟอนต์"]) --> inspect_font["ตรวจ SFNT tables"]
    inspect_font --> valid_font{"ฟอนต์รองรับหรือไม่?"}
    valid_font -->|ไม่รองรับ| show_error["แสดงข้อผิดพลาด"]
    valid_font -->|รองรับ| show_cmap["แสดง cmap และ glyph ID"]
    show_cmap --> edit_mapping["แก้ Unicode mapping"]
    edit_mapping --> rebuild_font["สร้าง cmap และ name ใหม่"]
    rebuild_font --> checksum_font["คำนวณ checksum"]
    checksum_font --> save_copy(["บันทึกฟอนต์ไฟล์ใหม่"])

    classDef start_end fill:#ede9fe,stroke:#7c3aed,stroke-width:2px,color:#3b0764
    classDef process fill:#dbeafe,stroke:#2563eb,stroke-width:2px,color:#1e3a5f
    classDef decision fill:#fef9c3,stroke:#ca8a04,stroke-width:2px,color:#713f12
    classDef error fill:#fee2e2,stroke:#dc2626,stroke-width:2px,color:#7f1d1d

    class select_font,save_copy start_end
    class inspect_font,show_cmap,edit_mapping,rebuild_font,checksum_font process
    class valid_font decision
    class show_error error
```

## 🖥️ วิธีใช้งานแอป

เปิดโปรแกรมที่ [`bin/THSarabunPrankUI.exe`](bin/THSarabunPrankUI.exe) แล้วทำตามขั้นตอนต่อไปนี้

1. กด **Browse...** และเลือกสำเนาไฟล์ `.ttf`
2. กด **Inspect Font** เพื่ออ่าน table directory, `cmap` และ `name`
3. เลือกตัวอักษรจากรายการ **Characters in cmap**
4. ตรวจหรือแก้ค่า **Source Unicode** และ **Target Unicode glyph**
5. กด **Add / Update Mapping**
6. กด **Save as...** และเลือก output ที่ไม่ใช่ไฟล์ต้นฉบับ
7. กด **Create Prank Font**

ค่า Unicode ป้อนได้ทั้งสองรูปแบบ

```text
0E01
U+0E01
```

ฟอนต์ตัวอย่างที่สร้างแล้วอยู่ที่ [`fonts/output/THSarabunPrank.ttf`](fonts/output/THSarabunPrank.ttf)

## 🛠️ การ Build

### สิ่งที่ต้องมี

- Windows 10 หรือใหม่กว่า
- GCC/MinGW ที่รองรับ C11
- PowerShell สำหรับ build script

### Build แอป Win32

```powershell
cd "D:\Font prank"
.\build-gui.ps1
.\bin\THSarabunPrankUI.exe
```

หาก PowerShell ไม่อนุญาตให้รัน script ให้ build ด้วย GCC โดยตรง

```powershell
New-Item -ItemType Directory -Force ".\bin"

gcc -std=c11 -Wall -Wextra -Wpedantic -Wconversion -Werror `
  -mwindows -Iinclude src/gui.c src/editor.c src/ttf.c `
  -lcomdlg32 -lgdi32 -o bin/THSarabunPrankUI.exe
```

### Build command-line inspector

```powershell
mingw32-make
.\bin\ttf-prank.exe ".\fonts\source\THSarabunNew.ttf"
```

ผลลัพธ์ที่คาดหวังมีลักษณะดังนี้

```text
Valid SFNT: 24 tables; cmap offset=25404 length=1172
```

## 🧪 การทดสอบ

รัน unit tests ผ่าน Makefile

```powershell
mingw32-make test
```

หรือคอมไพล์โดยตรง

```powershell
gcc -std=c11 -Wall -Wextra -Wpedantic -Wconversion -Werror `
  -Iinclude tests/test_ttf.c src/ttf.c `
  -o bin/test-ttf.exe

.\bin\test-ttf.exe
```

ผลลัพธ์ที่ถูกต้อง

```text
3/3 tests passed
```

Tests ครอบคลุมการอ่าน SFNT directory ปกติ ไฟล์ที่ถูกตัดข้อมูล และ table ที่มี offset/length หลุดขอบไฟล์

## 📁 โครงสร้างโปรเจกต์

```text
.
├── bin/
│   └── THSarabunPrankUI.exe     # แอป Windows ที่คอมไพล์แล้ว
├── fonts/
│   ├── source/                   # ฟอนต์ต้นฉบับสำหรับทดลอง
│   └── output/                   # ฟอนต์ที่สร้างจาก editor
├── include/
│   ├── editor.h                  # Public font editor API
│   └── ttf.h                     # Public SFNT parser API
├── src/
│   ├── editor.c                  # cmap/name rebuild และ SFNT writer
│   ├── editor_cli.c              # Command-line editor entry point
│   ├── gui.c                     # Win32 desktop interface
│   ├── main.c                    # Command-line inspector
│   └── ttf.c                     # Bounds-checked SFNT parser
├── tests/
│   └── test_ttf.c                # Synthetic parser unit tests
├── build-gui.ps1                 # Windows GUI build script
├── Makefile                      # MinGW build/test commands
└── README.md
```

## 🔬 รายละเอียดเชิงเทคนิค

| ส่วนประกอบ | หน้าที่ |
| --- | --- |
| SFNT parser | อ่าน scaler type, table count และ table records แบบ big-endian |
| `cmap` reader | แปลง Unicode BMP เป็น glyph ID จาก format 4 |
| CMap editor | สร้าง segments ใหม่จาก mapping เดิมและรายการที่ผู้ใช้แก้ |
| `name` builder | สร้างชื่อ family, full name และ PostScript name ใหม่ |
| SFNT writer | จัด table offsets, padding และ directory records ใหม่ |
| Checksum writer | คำนวณ checksum ราย table และ `head.checkSumAdjustment` |
| Win32 UI | เลือกไฟล์ แสดง CMap แก้ mapping และสร้าง output |

โปรแกรมอ่านค่าหลายไบต์ตามลำดับ byte แบบ big-endian และตรวจทุก offset/length ก่อนเข้าถึงหน่วยความจำ ตาราง `cmap` เป็นส่วนที่กำหนดความสัมพันธ์ระหว่าง character code และ glyph ID ตามข้อกำหนด OpenType[^1]

## ⚠️ ข้อจำกัด

- CMap editor รองรับเฉพาะ Unicode BMP `U+0000–U+FFFF`
- ฟอนต์ต้องมี `cmap` format 4 ที่ใช้งานได้
- `name` table ต้องเป็น format 0
- รายการ custom mapping รองรับสูงสุด 64 รายการ
- โปรแกรมเปลี่ยน mapping เท่านั้น ไม่ได้แก้เส้น outline ภายใน `glyf`
- ควรทดสอบ output ในเครื่องเสมือนหรือบัญชี Windows แยกก่อนติดตั้งใช้งานจริง
- ตรวจสอบเงื่อนไข license ของฟอนต์ก่อนแก้ไขหรือเผยแพร่ไฟล์ที่สร้าง

## 🛡️ จุดประสงค์และการใช้งานอย่างรับผิดชอบ

โปรเจกต์นี้จัดทำเพื่อการศึกษาโครงสร้างฟอนต์ การออกแบบ HCI และความเสี่ยงจากการแสดง glyph ที่ไม่ตรงกับ Unicode จริง ไม่ควรนำฟอนต์ที่แก้ไขไปใช้เพื่อหลอกลวง ปลอมแปลงเอกสาร หรือทำให้ผู้อื่นเข้าใจข้อมูลผิด

ข้อความที่ดูเหมือนกันอาจเก็บ Unicode คนละค่า และข้อความที่เก็บ Unicode เหมือนเดิมอาจแสดงผลต่างกันเมื่อใช้ฟอนต์ที่ถูกดัดแปลง ดังนั้นระบบที่ประมวลผลข้อมูลสำคัญควรตรวจ Unicode จริง ไม่ควรตัดสินจากภาพที่แสดงบนหน้าจอเพียงอย่างเดียว

## 📚 เอกสารอ้างอิง

[^1]: Microsoft. “`cmap` — Character to Glyph Index Mapping Table.” _OpenType specification_. https://learn.microsoft.com/en-us/typography/opentype/spec/cmap
