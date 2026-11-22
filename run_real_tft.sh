#!/usr/bin/env bash
# Runner untuk NARA TFT Native LVGL Simulator (Real Pixel Display 4.0" ILI9488 480x320)
cd "$(dirname "$0")/nara-tft-sim/build"

echo "Memulai NARA TFT Simulator dalam resolusi 480x320 (ILI9488 4.0-Inch)..."
./nara_tft_sim 480
