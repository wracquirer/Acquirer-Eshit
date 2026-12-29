# Acquirer Eshit

ESP32-S3 N16R8 PDF e-book reader for a 240x320 ST7789 TFT, XPT2046 touch and microSD.

## Current approach

PDF files are converted on a computer into numbered JPEG page images. This keeps Bengali and English text rendering faithful to the original PDF, while the ESP32 firmware focuses on browsing pages from the SD card.

## Hardware

- ESP32-S3 N16R8
- ST7789 240x320 TFT
- XPT2046 resistive touch
- microSD card (TFT module's built-in slot)

### GPIO mapping

| Signal | GPIO |
|---|---:|
| SPI SCK | 12 |
| SPI MOSI | 11 |
| SPI MISO | 13 |
| TFT CS | 14 |
| TFT DC | 8 |
| TFT RST | 6 |
| TFT backlight | 15 |
| Touch CS | 10 |
| Touch IRQ | 5 |
| SD CS | 9 |

## Prepare a PDF book

Install Python dependencies:

```bash
python -m pip install pymupdf pillow
```

Convert a PDF to JPEG pages:

```bash
python tools/pdf_to_jpg.py book.pdf --output BOOKS/MyBook --width 960 --height 1280
```

Copy the generated `BOOKS` directory to the root of a FAT32 microSD card. The firmware reads numbered JPEG files from `/BOOKS/<book-name>/`.

## Build with GitHub Actions

Open the **Actions** tab and run **Build ESP32 Firmware**, or push a commit. The workflow builds with PlatformIO and uploads the firmware `.bin` as an artifact.

## Build locally

```bash
python -m pip install platformio
pio run
```

## Controls

- Tap the left side of the screen: previous page.
- Tap the right side: next page.
- Tap the center: show/hide the on-screen controls.
- LEFT/RIGHT/SELECT/BACK physical buttons are supported when connected.

> Initial release target: reliable page browsing and GitHub Actions builds. Zoom/pan and a touch book browser will be added after the first hardware test.