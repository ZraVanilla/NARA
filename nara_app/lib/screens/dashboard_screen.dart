import 'package:flutter/material.dart';
import 'package:provider/provider.dart';

import '../api/api_client.dart';
import '../api/nara_api.dart';
import '../models/device.dart';
import '../models/user.dart';
import '../state/auth_state.dart';
import '../theme.dart';
import 'profile_screen.dart';

class DashboardScreen extends StatefulWidget {
  const DashboardScreen({super.key});

  @override
  State<DashboardScreen> createState() => _DashboardScreenState();
}

class _DashboardScreenState extends State<DashboardScreen> {
  final NaraApi _api = NaraApi();
  ProgressSummary? _progress;
  List<Device> _devices = [];
  bool _loading = true;
  String? _error;

  @override
  void initState() {
    super.initState();
    _load();
  }

  Future<void> _load() async {
    setState(() {
      _loading = true;
      _error = null;
    });
    try {
      final results = await Future.wait([
        _api.getProgressSummary(),
        _api.getDevices(),
      ]);
      if (!mounted) return;
      setState(() {
        _progress = results[0] as ProgressSummary;
        _devices = results[1] as List<Device>;
        _loading = false;
      });
    } on ApiException catch (e) {
      if (!mounted) return;
      setState(() {
        _error = e.message;
        _loading = false;
      });
    }
  }

  @override
  Widget build(BuildContext context) {
    final user = context.watch<AuthState>().user ?? const AppUser(
      id: 0,
      name: '',
      email: '',
      role: '',
      isActive: true,
    );
    return Scaffold(
      appBar: AppBar(
        title: const Text('NARA'),
        actions: [
          IconButton(
            icon: const Icon(Icons.person_outline),
            tooltip: 'Profil',
            onPressed: () => Navigator.push(
              context,
              MaterialPageRoute(builder: (_) => const ProfileScreen()),
            ),
          ),
        ],
      ),
      body: RefreshIndicator(
        onRefresh: _load,
        child: ListView(
          padding: const EdgeInsets.all(16),
          children: [
          Text(
            'Selamat datang, ${user.name}!',
            style: const TextStyle(
              fontSize: 22,
              fontWeight: FontWeight.w800,
              color: NaraColors.black,
            ),
          ),
          const SizedBox(height: 4),
          const Text(
            'Lanjutkan perjalanan belajarmu hari ini',
            style: TextStyle(color: NaraColors.muted),
          ),
          const SizedBox(height: 20),
          _buildProgressCard(),
          const SizedBox(height: 16),
          _buildDeviceCard(),
          ],
        ),
      ),
    );
  }

  Widget _buildProgressCard() {
    if (_loading) {
      return const Card(
        child: Padding(
          padding: EdgeInsets.all(24),
          child: Center(child: CircularProgressIndicator()),
        ),
      );
    }
    if (_error != null) {
      return Card(
        child: Padding(
          padding: const EdgeInsets.all(20),
          child: Column(
            children: [
              const Icon(Icons.cloud_off, size: 40, color: NaraColors.muted),
              const SizedBox(height: 8),
              Text(
                _error!,
                textAlign: TextAlign.center,
                style: const TextStyle(color: NaraColors.muted),
              ),
              const SizedBox(height: 12),
              FilledButton(
                onPressed: _load,
                style: FilledButton.styleFrom(
                  minimumSize: const Size(0, 40),
                  padding: const EdgeInsets.symmetric(horizontal: 24),
                ),
                child: const Text('Coba Lagi'),
              ),
            ],
          ),
        ),
      );
    }
    final p = _progress!;
    return Card(
      child: Padding(
        padding: const EdgeInsets.all(20),
        child: Column(
          crossAxisAlignment: CrossAxisAlignment.start,
          children: [
            Row(
              children: [
                const Icon(Icons.insights, color: NaraColors.blue),
                const SizedBox(width: 8),
                const Text(
                  'Progress Belajar',
                  style: TextStyle(
                    fontSize: 16,
                    fontWeight: FontWeight.w700,
                    color: NaraColors.black,
                  ),
                ),
                const Spacer(),
                Text(
                  '${p.completed}/${p.totalMaterials} materi',
                  style: const TextStyle(
                    fontSize: 13,
                    color: NaraColors.muted,
                  ),
                ),
              ],
            ),
            const SizedBox(height: 16),
            LinearProgressIndicator(
              value: p.percent / 100,
              minHeight: 10,
              borderRadius: BorderRadius.circular(6),
              backgroundColor: const Color(0xFFE8ECF5),
              valueColor: const AlwaysStoppedAnimation(NaraColors.blue),
            ),
            const SizedBox(height: 16),
            Row(
              mainAxisAlignment: MainAxisAlignment.spaceAround,
              children: [
                _statItem(
                  Icons.local_fire_department,
                  '${p.streak}',
                  'Streak',
                ),
                _statItem(
                  Icons.emoji_events_outlined,
                  p.averageScore != null
                      ? '${p.averageScore!.toStringAsFixed(1)}%'
                      : '—',
                  'Rata-rata',
                ),
              ],
            ),
          ],
        ),
      ),
    );
  }

  Widget _statItem(IconData icon, String value, String label) {
    return Column(
      children: [
        Icon(icon, color: NaraColors.pink),
        const SizedBox(height: 4),
        Text(
          value,
          style: const TextStyle(
            fontSize: 18,
            fontWeight: FontWeight.w800,
            color: NaraColors.black,
          ),
        ),
        Text(
          label,
          style: const TextStyle(fontSize: 12, color: NaraColors.muted),
        ),
      ],
    );
  }

  Widget _buildDeviceCard() {
    if (_devices.isEmpty) {
      return const Card(
        child: Padding(
          padding: EdgeInsets.all(20),
          child: Row(
            children: [
              Icon(Icons.memory, color: NaraColors.muted),
              SizedBox(width: 12),
              Expanded(
                child: Column(
                  crossAxisAlignment: CrossAxisAlignment.start,
                  children: [
                    Text(
                      'Belum ada device terhubung',
                      style: TextStyle(
                        fontWeight: FontWeight.w700,
                        color: NaraColors.black,
                      ),
                    ),
                    SizedBox(height: 4),
                    Text(
                      'Pairing device NARA melalui web untuk memulai.',
                      style: TextStyle(
                        color: NaraColors.muted,
                        fontSize: 13,
                      ),
                    ),
                  ],
                ),
              ),
            ],
          ),
        ),
      );
    }
    final d = _devices.first;
    final online = d.isOnline;
    return Card(
      child: Padding(
        padding: const EdgeInsets.all(20),
        child: Row(
          children: [
            Container(
              width: 46,
              height: 46,
              decoration: BoxDecoration(
                color: online ? NaraColors.green : NaraColors.muted,
                shape: BoxShape.circle,
              ),
              child: const Icon(Icons.memory, color: NaraColors.white),
            ),
            const SizedBox(width: 14),
            Expanded(
              child: Column(
                crossAxisAlignment: CrossAxisAlignment.start,
                children: [
                  Text(
                    d.name,
                    style: const TextStyle(
                      fontWeight: FontWeight.w700,
                      color: NaraColors.black,
                    ),
                  ),
                  const SizedBox(height: 2),
                  Text(
                    '${d.status.toUpperCase()} • ${d.modeLabel}',
                    style: const TextStyle(
                      fontSize: 13,
                      color: NaraColors.muted,
                    ),
                  ),
                ],
              ),
            ),
          ],
        ),
      ),
    );
  }
}