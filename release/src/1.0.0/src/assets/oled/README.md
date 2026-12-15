# OLED Bitmap Assets

Folder ini disediakan untuk bitmap ikon OLED 32x32 pixel pada ESP32-C3.

## Format bitmap

- Dimensi: 32 x 32 pixel.
- Warna: monochrome 1-bit.
- Ukuran bitmap mentah: 128 byte per ikon.
- Penyimpanan: array `const uint8_t` dengan atribut `PROGMEM`.
- Header C++: satu file `.h` per ikon.

## Nama file yang direncanakan

| File | Penggunaan |
|---|---|
| `icon_star.h` | Enrollment started |
| `icon_fingerprint.h` | Place/remove finger |
| `icon_success.h` | Enrollment success |
| `icon_warning.h` | Finger not match |
| `icon_failed.h` | Enrollment failed |

## Integrasi

Ikon akan dipanggil dari `drawEnrollmentScreen()` di:

`src/data-communication/p8_main.cpp`

Contoh pemanggilan Adafruit SSD1306 / GFX:

```cpp
oled.drawBitmap(48, 2, icon_success, 32, 32, SSD1306_WHITE);
```

Koordinat dan ukuran tampilan tetap 32x32. File header ikon belum dibuat; tambahkan bitmap final ke folder ini saat aset siap.

**Catatan:** Penambahan folder ini hanya menyiapkan lokasi aset. Belum ada perubahan pada firmware atau tampilan OLED.
