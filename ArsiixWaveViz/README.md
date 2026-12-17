# Arsiix Wave Viz

Plugin **VST3 FX** untuk FL Studio: visualizer waveform/spektrum ala *Wave Candy*, tetapi
**bereaksi pada irama & ketukan lagu secara realtime** dan jauh lebih bisa dikustomisasi.
Audio dilewatkan apa adanya (analyzer murni, tidak mengubah suara).

## Fitur
- **10 mode visual**, bisa ditumpuk **2 layer** (A + B dengan mix): Waveform, Mirror Wave, Spectrum Bars,
  Circular Wave, Radial Bars, Lissajous/Goniometer, Particles, Waterfall, Tunnel Rings, Spectrogram.
- **Deteksi ketukan realtime** (spectral flux + threshold adaptif) + estimasi **BPM**.
  Sumber ketukan: *Audio Detect*, *Host Tempo Grid* (ikut tempo/playhead FL Studio), atau *Both*.
- Reaksi ketukan: pulse zoom, shake, flash warna, rotasi kick, ledakan partikel, cincin tunnel, denyut background.
- **20 preset bawaan** + **10 tema** + **Random** + simpan/muat preset sendiri (`.awvpreset`).
- Kustomisasi luas (±40 parameter, semua bisa diotomasi / disimpan di project):
  channel (Mix/L/R/Stereo), gain, smoothing, rentang frekuensi & skala log/linear, window waktu 256-4096,
  jumlah bar, gap, peak caps, simetri 1-8 (kaleidoskop), mirror, rotasi, trail/persistence, glow, fill,
  tebal garis, 5 mode warna (Gradient/Solid/Amplitude/Beat Flash/Rainbow), color cycle,
  background (Solid/Gradient/Perspective Grid/Starfield), vignette, HUD (BPM + dB).
- Ukuran jendela bebas diubah; **klik dua kali** visualizer (atau tombol `UI`) untuk menyembunyikan panel -> layar penuh.

Daftar preset/tema: [docs/PRESETS.md](docs/PRESETS.md)

## Build
Butuh CMake >= 3.22, compiler C++17, Git (JUCE 8.0.6 diunduh otomatis lewat CMake).

**Windows** (Visual Studio 2022, Desktop C++): jalankan `scripts\build_windows.bat`, lalu
`scripts\install_windows.bat` (Administrator). Di FL Studio: *Options > Manage plugins > Find installed plugins*,
cari **Arsiix Wave Viz**, pasang sebagai efek (mixer insert).

**macOS/Linux**: `./scripts/build.sh`

**Tanpa PC (GitHub Actions)**: push repo ini ke GitHub, buka tab *Actions* -> workflow *Build VST3* ->
unduh artifact `ArsiixWaveViz-Windows-VST3`. Buat tag `v1.0.0` untuk otomatis membuat Release.

## Struktur
```
Source/PluginProcessor.*  ring buffer audio (lock-free), info playhead host, state
Source/Analyzer.h         FFT 2048, 128 band, deteksi ketukan, BPM
Source/Visualizer.*       engine render 60 fps (10 mode, 2 layer, partikel, efek ketukan)
Source/PluginEditor.*     UI: preset, tema, 4 tab kontrol (Layers/Beat/Look/Motion)
Source/Presets.cpp        20 preset      Source/Themes.h  10 tema      Source/Params.h  semua parameter
```

## Lisensi
JUCE dipakai di bawah AGPLv3 atau lisensi komersial JUCE. Jika plugin didistribusikan, ikuti syarat lisensi JUCE.
