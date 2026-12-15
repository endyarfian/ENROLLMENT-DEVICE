# OLED Bitmap Assets

Aset bitmap OLED untuk firmware P8.8 pada ESP32-C3 SuperMini dengan layar SSD1306 128x64.

## Aset
| File | Dimensi | Penggunaan |
|---|---:|---|
| `boot_logo.h` | 128x64 | Splash screen saat perangkat mulai |
| `icon_start.h` | 32x32 | Enrollment dimulai |
| `place_finger.h` | 32x32 | Instruksi meletakkan jari |
| `remove_finger.h` | 32x32 | Instruksi mengangkat jari |
| `icon_success.h` | 32x32 | Enrollment berhasil |
| `icon_warning.h` | 32x32 | Fingerprint tidak cocok |
| `icon_failed.h` | 32x32 | Enrollment gagal |
| `p8_oled_assets.h` | Gabungan | Header konsolidasi yang digunakan P8.8 |

## Format
- Monokrom 1-bit, kompatibel dengan `Adafruit_GFX::drawBitmap()`.
- Bitmap 32x32 menggunakan 128 byte; logo 128x64 menggunakan 1024 byte.
- Data disimpan di flash menggunakan `PROGMEM`.
- `p8_oled_assets.h` menggabungkan aset dengan simbol internal yang unik agar semua bitmap dapat digunakan dalam satu translation unit tanpa benturan nama helper hasil ekspor.

## Integrasi P8.8
Header konsolidasi disertakan dari `src/data-communication/p8_main.cpp`. Area ikon status berada di koordinat (48, 2), ukuran 32x32; teks status tetap ditampilkan di bawah ikon.

Pemetaan:
- `started` → `icon_start`
- `prompt_first`, `prompt_second` → `place_finger`
- `lift_first`, `remove_second` → `remove_finger`
- `success` → `icon_success`
- `finger_not_match` → `icon_warning`
- `failed` → `icon_failed`

Logo boot ditampilkan selama 1,2 detik saat inisialisasi OLED. Perubahan ini hanya menyentuh presentasi OLED; protokol USB, komunikasi R503, alur enrollment, penyimpanan database, dan cleanup template tidak diubah.
