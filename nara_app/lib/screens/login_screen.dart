import 'package:flutter/material.dart';
import 'package:google_sign_in/google_sign_in.dart';
import 'package:provider/provider.dart';

import '../state/auth_state.dart';
import '../theme.dart';

class LoginScreen extends StatefulWidget {
  const LoginScreen({super.key});

  @override
  State<LoginScreen> createState() => _LoginScreenState();
}

class _LoginScreenState extends State<LoginScreen> {
  final _email = TextEditingController();
  final _password = TextEditingController();
  final _name = TextEditingController();
  String? _educationLevel;
  bool _isRegister = false;
  bool _obscure = true;

  static const _levels = ['SD', 'SMP', 'SMA'];

  @override
  void dispose() {
    _email.dispose();
    _password.dispose();
    _name.dispose();
    super.dispose();
  }

  Future<void> _submit() async {
    final auth = context.read<AuthState>();
    FocusScope.of(context).unfocus();
    bool ok;
    if (_isRegister) {
      ok = await auth.register(
        name: _name.text.trim(),
        email: _email.text.trim(),
        password: _password.text,
        educationLevel: _educationLevel,
      );
    } else {
      ok = await auth.login(_email.text.trim(), _password.text);
    }
    if (!ok && auth.error != null && mounted) {
      ScaffoldMessenger.of(context).showSnackBar(
        SnackBar(content: Text(auth.error!), backgroundColor: NaraColors.red),
      );
    }
  }

  Future<void> _googleLogin() async {
    final auth = context.read<AuthState>();
    try {
      final account = await GoogleSignIn.instance.authenticate();
      final credential = account.authentication.idToken;
      if (credential == null) {
        if (mounted) {
          ScaffoldMessenger.of(context).showSnackBar(
            const SnackBar(
              content: Text('Gagal mendapatkan ID token Google.'),
              backgroundColor: NaraColors.red,
            ),
          );
        }
        return;
      }
      final ok = await auth.googleLogin(credential);
      if (!ok && auth.error != null && mounted) {
        ScaffoldMessenger.of(context).showSnackBar(
          SnackBar(content: Text(auth.error!), backgroundColor: NaraColors.red),
        );
      }
    } catch (e) {
      if (mounted) {
        ScaffoldMessenger.of(context).showSnackBar(
          SnackBar(
            content: Text('Login Google gagal: $e'),
            backgroundColor: NaraColors.red,
          ),
        );
      }
    }
  }

  @override
  Widget build(BuildContext context) {
    final auth = context.watch<AuthState>();
    return Scaffold(
      backgroundColor: NaraColors.blue,
      body: SafeArea(
        child: Center(
          child: SingleChildScrollView(
            padding: const EdgeInsets.all(24),
            child: Container(
              width: 420,
              padding: const EdgeInsets.all(24),
              decoration: BoxDecoration(
                color: NaraColors.white,
                borderRadius: BorderRadius.circular(16),
                border: Border.all(color: NaraColors.black, width: 2),
                boxShadow: const [
                  BoxShadow(
                    color: NaraColors.black,
                    offset: Offset(6, 6),
                    blurRadius: 0,
                  ),
                ],
              ),
              child: Column(
                mainAxisSize: MainAxisSize.min,
                crossAxisAlignment: CrossAxisAlignment.stretch,
                children: [
                  Row(
                    mainAxisAlignment: MainAxisAlignment.center,
                    children: [
                      Container(
                        width: 18,
                        height: 18,
                        decoration: BoxDecoration(
                          color: NaraColors.pink,
                          shape: BoxShape.circle,
                          border:
                              Border.all(color: NaraColors.black, width: 2),
                        ),
                      ),
                      const SizedBox(width: 10),
                      const Text(
                        'NARA',
                        style: TextStyle(
                          fontSize: 26,
                          fontWeight: FontWeight.w900,
                          color: NaraColors.black,
                        ),
                      ),
                    ],
                  ),
                  const SizedBox(height: 8),
                  Text(
                    _isRegister
                        ? 'Buat akun untuk mulai belajar'
                        : 'Masuk untuk melanjutkan belajar',
                    textAlign: TextAlign.center,
                    style: const TextStyle(
                      color: NaraColors.muted,
                      fontSize: 14,
                    ),
                  ),
                  const SizedBox(height: 20),
                  if (_isRegister) ...[
                    TextField(
                      controller: _name,
                      decoration: const InputDecoration(
                        labelText: 'Nama Lengkap',
                        prefixIcon: Icon(Icons.person_outline),
                      ),
                    ),
                    const SizedBox(height: 12),
                    DropdownButtonFormField<String>(
                      initialValue: _educationLevel,
                      decoration: const InputDecoration(
                        labelText: 'Jenjang Pendidikan',
                        prefixIcon: Icon(Icons.school_outlined),
                      ),
                      items: _levels
                          .map((l) => DropdownMenuItem(
                                value: l,
                                child: Text(l),
                              ))
                          .toList(),
                      onChanged: (v) => setState(() => _educationLevel = v),
                    ),
                    const SizedBox(height: 12),
                  ],
                  TextField(
                    controller: _email,
                    keyboardType: TextInputType.emailAddress,
                    decoration: const InputDecoration(
                      labelText: 'Email',
                      prefixIcon: Icon(Icons.mail_outline),
                    ),
                  ),
                  const SizedBox(height: 12),
                  TextField(
                    controller: _password,
                    obscureText: _obscure,
                    decoration: InputDecoration(
                      labelText: 'Password',
                      prefixIcon: const Icon(Icons.lock_outline),
                      suffixIcon: IconButton(
                        icon: Icon(_obscure
                            ? Icons.visibility_off
                            : Icons.visibility),
                        onPressed: () =>
                            setState(() => _obscure = !_obscure),
                      ),
                    ),
                    onSubmitted: (_) => _submit(),
                  ),
                  const SizedBox(height: 20),
                  FilledButton(
                    onPressed: auth.loading ? null : _submit,
                    child: auth.loading
                        ? const SizedBox(
                            width: 22,
                            height: 22,
                            child: CircularProgressIndicator(
                              strokeWidth: 2.5,
                              color: NaraColors.white,
                            ),
                          )
                        : Text(_isRegister ? 'Daftar' : 'Masuk'),
                  ),
                  const SizedBox(height: 12),
                  OutlinedButton.icon(
                    onPressed: auth.loading ? null : _googleLogin,
                    style: OutlinedButton.styleFrom(
                      minimumSize: const Size.fromHeight(48),
                      foregroundColor: NaraColors.black,
                      side: const BorderSide(color: NaraColors.black, width: 1.2),
                      shape: RoundedRectangleBorder(
                        borderRadius: BorderRadius.circular(12),
                      ),
                      textStyle: const TextStyle(fontWeight: FontWeight.w600),
                    ),
                    icon: const Icon(Icons.g_mobiledata, size: 28),
                    label: const Text('Lanjutkan dengan Google'),
                  ),
                  const SizedBox(height: 14),
                  TextButton(
                    onPressed: auth.loading
                        ? null
                        : () => setState(() => _isRegister = !_isRegister),
                    child: Text(
                      _isRegister
                          ? 'Sudah punya akun? Masuk'
                          : 'Belum punya akun? Daftar',
                      style: const TextStyle(color: NaraColors.blue),
                    ),
                  ),
                ],
              ),
            ),
          ),
        ),
      ),
    );
  }
}