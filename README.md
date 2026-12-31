# Nether Water

Mod native LeviLauncher (Android) supaya air dari water bucket bisa ditaruh di Nether tanpa menguap.

> **Status: eksperimen.** Patch byte `0x178` belum dikonfirmasi berhasil di dalam game.

## Kebutuhan

| Item | Keterangan |
|---|---|
| Game | Minecraft Bedrock **26.70**, arm64 |
| Launcher | LeviLauncher Android |
| Mode | **Single player** saja |

Versi game lain tidak didukung. Mod mengecek byte awal fungsi yang di-hook, dan tidak memasang hook kalau tidak cocok.

## Cara pasang

1. Ambil paket mod dari hasil build GitHub Actions.
2. Impor lewat menu mod di LeviLauncher.
3. Tutup game sepenuhnya, lalu buka lagi.
4. Masuk world, pergi ke Nether, coba taruh air.

Cadangkan world sebelum mencoba.

## Cara pakai

Modul bernama **Nether Water (eksperimen)** di mod menu, aktif secara default. Setelah menyalakan atau mematikan, keluar lalu masuk lagi ke world.

## Arti pesan di layar

| Pesan | Arti |
|---|---|
| `hook siap, masuk world lalu ke Nether` | Hook terpasang |
| `flag 0x178 awal = 1, coba taruh air` | Flag ditemukan bernilai 1 dan diubah ke 0 |
| `flag 0x178 awal = 0, coba taruh air` | Tidak ada yang diubah, dugaan offset kemungkinan salah |
| `versi game tidak cocok (butuh 26.70)` | Versi game berbeda |
| `objek tidak cocok, tidak diubah` | Objek yang dibuat bukan NetherDimension yang diharapkan |
| `nilai flag tidak sesuai, tidak diubah` | Byte `0x176`/`0x177` tidak sesuai harapan |
| `libminecraftpe.so tidak ditemukan` | Library game belum atau tidak termuat |
| `hook gagal` | Preloader tidak bisa memasang hook |

## Cara kerja

1. Mod meng-hook constructor `NetherDimension`.
2. Setelah constructor asli selesai, mod memeriksa vtable dan flag objeknya.
3. Byte `object+0x178` diubah dari 1 ke 0.

## Catatan teknis (26.70 arm64, alamat RVA)

| Alamat / offset | Keterangan | Status |
|---|---|---|
| `0x7ff8320` | Constructor NetherDimension | Hook sudah terbukti jalan |
| `0x139efc18` | Vtable utama NetherDimension | Dipakai untuk validasi objek |
| `0x1008f4ac` | Fungsi yang memakai partikel uap bucket | Dari analisis disassembly |
| `0x1049f5d0` | Membaca byte `+0x178` sebelum jalur uap | Dari analisis disassembly |
| `+0x178` | Diduga penanda "air menguap" | **Belum diuji** |
| `+0x177` | Sudah dicoba diubah ke 0 | Air tetap menguap |

## Struktur repo

```
.github/workflows/build.yml   Build otomatis
src/NetherWaterMod.cpp        Kode mod
src/GameOffsets.hpp           Alamat dan offset game
CMakeLists.txt                Konfigurasi build
manifest.json                 Info mod
```

## Build

Build dilakukan di GitHub Actions, tidak perlu PC. Commit dan push perubahan, lalu buka tab **Actions** untuk melihat hasilnya.

Hook memakai Preloader API dari [LiteLDev/preloader-android](https://github.com/LiteLDev/preloader-android), commit `cc08b40a31471d3e2dedb267f5f17b28da2b0604`.

## Batasan

- Belum diuji di multiplayer, Realms, atau server, dan tidak ditujukan untuk itu.
- Flag yang diubah mungkin memengaruhi hal lain, misalnya aliran lava di Nether. Belum diperiksa.
- Update game hampir pasti mengubah alamat, jadi offset harus dicari ulang.
