import 'package:flutter/material.dart';
import 'package:provider/provider.dart';

import '../state/auth_state.dart';
import '../theme.dart';

class ProfileScreen extends StatelessWidget {
  const ProfileScreen({super.key});

  @override
  Widget build(BuildContext context) {
    final auth = context.watch<AuthState>();
    final user = auth.user;
    return Scaffold(
      appBar: AppBar(
        title: const Text('Profil'),
        actions: [
          IconButton(
            icon: const Icon(Icons.logout),
            onPressed: () async {
              await context.read<AuthState>().logout();
            },
          ),
        ],
      ),
      body: user == null
          ? const Center(child: CircularProgressIndicator())
          : ListView(
              padding: const EdgeInsets.all(16),
              children: [
                const SizedBox(height: 12),
                CircleAvatar(
                  radius: 42,
                  backgroundColor: NaraColors.blue,
                  child: Text(
                    user.name.isNotEmpty ? user.name[0].toUpperCase() : 'N',
                    style: const TextStyle(
                      fontSize: 32,
                      fontWeight: FontWeight.w800,
                      color: NaraColors.white,
                    ),
                  ),
                ),
                const SizedBox(height: 12),
                Text(
                  user.name,
                  textAlign: TextAlign.center,
                  style: const TextStyle(
                    fontSize: 20,
                    fontWeight: FontWeight.w800,
                    color: NaraColors.black,
                  ),
                ),
                Text(
                  user.email,
                  textAlign: TextAlign.center,
                  style: const TextStyle(color: NaraColors.muted),
                ),
                const SizedBox(height: 20),
                Card(
                  child: Column(
                    children: [
                      _infoTile('Jenjang', user.educationLevel ?? '—'),
                      const Divider(height: 1),
                      _infoTile(
                        'Kelas',
                        user.grade != null ? '${user.grade}' : '—',
                      ),
                      const Divider(height: 1),
                      _infoTile('Role', user.role),
                    ],
                  ),
                ),
                const SizedBox(height: 20),
                FilledButton(
                  onPressed: () async {
                    await context.read<AuthState>().logout();
                  },
                  style: FilledButton.styleFrom(
                    backgroundColor: NaraColors.red,
                  ),
                  child: const Text('Keluar'),
                ),
              ],
            ),
    );
  }

  Widget _infoTile(String label, String value) {
    return ListTile(
      title: Text(
        label,
        style: const TextStyle(fontSize: 13, color: NaraColors.muted),
      ),
      trailing: Text(
        value,
        style: const TextStyle(
          fontWeight: FontWeight.w700,
          color: NaraColors.black,
        ),
      ),
    );
  }
}