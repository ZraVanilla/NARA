import 'package:flutter/material.dart';
import 'package:flutter_test/flutter_test.dart';
import 'package:provider/provider.dart';

import 'package:nara_app/state/auth_state.dart';
import 'package:nara_app/theme.dart';
import 'package:nara_app/screens/login_screen.dart';

void main() {
  testWidgets('Login screen renders NARA branding', (tester) async {
    await tester.pumpWidget(
      ChangeNotifierProvider(
        create: (_) => AuthState(),
        child: MaterialApp(
          theme: NaraTheme.light(),
          home: const LoginScreen(),
        ),
      ),
    );

    expect(find.text('NARA'), findsOneWidget);
    expect(find.text('Masuk'), findsOneWidget);
    expect(find.text('Lanjutkan dengan Google'), findsOneWidget);
  });
}