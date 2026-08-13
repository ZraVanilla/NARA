import 'package:flutter/material.dart';

class NaraColors {
  static const blue = Color(0xFF4D7CFE);
  static const pink = Color(0xFFFF6B9D);
  static const black = Color(0xFF111111);
  static const muted = Color(0xFF787878);
  static const white = Color(0xFFFFFFFF);
  static const bg = Color(0xFFF5F7FA);
  static const green = Color(0xFF22C55E);
  static const red = Color(0xFFEF4444);
  static const amber = Color(0xFFF59E0B);
}

class NaraTheme {
  static ThemeData light() {
    final scheme = ColorScheme.fromSeed(
      seedColor: NaraColors.blue,
      primary: NaraColors.blue,
      secondary: NaraColors.pink,
    );
    return ThemeData(
      useMaterial3: true,
      colorScheme: scheme,
      scaffoldBackgroundColor: NaraColors.bg,
      appBarTheme: const AppBarTheme(
        backgroundColor: NaraColors.blue,
        foregroundColor: NaraColors.white,
        elevation: 0,
        centerTitle: true,
        titleTextStyle: TextStyle(
          color: NaraColors.white,
          fontSize: 18,
          fontWeight: FontWeight.w800,
        ),
      ),
      filledButtonTheme: FilledButtonThemeData(
        style: FilledButton.styleFrom(
          backgroundColor: NaraColors.blue,
          foregroundColor: NaraColors.white,
          minimumSize: const Size.fromHeight(48),
          shape: RoundedRectangleBorder(
            borderRadius: BorderRadius.circular(12),
            side: const BorderSide(color: NaraColors.black, width: 1.5),
          ),
          textStyle: const TextStyle(fontWeight: FontWeight.w700, fontSize: 15),
        ),
      ),
      cardTheme: CardThemeData(
        elevation: 0,
        color: NaraColors.white,
        shape: RoundedRectangleBorder(
          borderRadius: BorderRadius.circular(14),
          side: const BorderSide(color: NaraColors.black, width: 1.2),
        ),
      ),
      inputDecorationTheme: InputDecorationTheme(
        filled: true,
        fillColor: NaraColors.white,
        contentPadding:
            const EdgeInsets.symmetric(horizontal: 16, vertical: 14),
        border: OutlineInputBorder(
          borderRadius: BorderRadius.circular(12),
          borderSide: const BorderSide(color: NaraColors.black, width: 1.2),
        ),
        enabledBorder: OutlineInputBorder(
          borderRadius: BorderRadius.circular(12),
          borderSide: const BorderSide(color: NaraColors.black, width: 1.2),
        ),
        focusedBorder: OutlineInputBorder(
          borderRadius: BorderRadius.circular(12),
          borderSide: const BorderSide(color: NaraColors.blue, width: 2),
        ),
      ),
    );
  }
}