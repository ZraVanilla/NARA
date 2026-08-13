import 'dart:async';

import 'package:flutter/material.dart';
import 'package:web_socket_channel/web_socket_channel.dart';

import '../api/api_client.dart';
import '../api/config.dart';
import '../api/nara_api.dart';
import '../models/device.dart';
import '../theme.dart';

class DeviceScreen extends StatefulWidget {
  const DeviceScreen({super.key});

  @override
  State<DeviceScreen> createState() => _DeviceScreenState();
}

class _DeviceScreenState extends State<DeviceScreen> {
  final NaraApi _api = NaraApi();
  List<Device> _devices = [];
  bool _loading = true;
  String? _error;
  bool _sending = false;
  WebSocketChannel? _channel;
  StreamSubscription? _sub;

  static const _modes = [
    ('VOICE_WITH_AI', 'Voice AI', Icons.mic),
    ('LEARNING', 'Belajar', Icons.menu_book),
    ('PRACTICE', 'Latihan', Icons.quiz),
    ('CODING_LAB', 'Coding Lab', Icons.code),
  ];

  @override
  void initState() {
    super.initState();
    _load();
    _connectWs();
  }

  @override
  void dispose() {
    _sub?.cancel();
    _channel?.sink.close();
    super.dispose();
  }

  Future<void> _connectWs() async {
    try {
      final token = await ApiClient.instance.loadToken();
      if (token == null || token.isEmpty) return;
      final channel = WebSocketChannel.connect(
        Uri.parse('${ApiConfig.wsUrl}?token=$token'),
      );
      _channel = channel;
      _sub = channel.stream.listen(
        (data) {
          // Refresh device list on realtime events.
          _load(silent: true);
        },
        onError: (_) {},
        onDone: () {},
      );
    } catch (_) {
      // WebSocket optional; app works without it.
    }
  }

  Future<void> _load({bool silent = false}) async {
    if (!silent) {
      setState(() {
        _loading = true;
      });
    }
    try {
      final devices = await _api.getDevices();
      if (!mounted) return;
      setState(() {
        _devices = devices;
        _loading = false;
        _error = null;
      });
    } on ApiException catch (e) {
      if (!mounted) return;
      setState(() {
        _error = e.message;
        _loading = false;
      });
    }
  }

  Future<void> _setMode(Device d, String mode) async {
    setState(() => _sending = true);
    try {
      await _api.sendDeviceCommand(
        d.id,
        'set_mode',
        payload: {'mode': mode},
      );
      if (!mounted) return;
      ScaffoldMessenger.of(context).showSnackBar(
        const SnackBar(
          content: Text('Perintah mode terkirim ke device'),
          backgroundColor: NaraColors.green,
        ),
      );
      await _load(silent: true);
    } on ApiException catch (e) {
      if (!mounted) return;
      ScaffoldMessenger.of(context).showSnackBar(
        SnackBar(content: Text(e.message), backgroundColor: NaraColors.red),
      );
    } finally {
      if (mounted) setState(() => _sending = false);
    }
  }

  @override
  Widget build(BuildContext context) {
    return Scaffold(
      appBar: AppBar(title: const Text('Device')),
      body: _loading
          ? const Center(child: CircularProgressIndicator())
          : _error != null && _devices.isEmpty
              ? _errorView()
              : RefreshIndicator(
                  onRefresh: _load,
                  child: _devices.isEmpty
                      ? _emptyView()
                      : ListView(
                          padding: const EdgeInsets.all(16),
                          children: [
                            ..._devices.map((d) => _deviceCard(d)),
                          ],
                        ),
                ),
    );
  }

  Widget _emptyView() {
    return ListView(
      padding: const EdgeInsets.all(24),
      children: const [
        SizedBox(height: 60),
        Icon(Icons.memory, size: 64, color: NaraColors.muted),
        SizedBox(height: 16),
        Text(
          'Belum ada device terhubung',
          textAlign: TextAlign.center,
          style: TextStyle(
            fontSize: 18,
            fontWeight: FontWeight.w800,
            color: NaraColors.black,
          ),
        ),
        SizedBox(height: 8),
        Text(
          'Pairing device NARA melalui website untuk mulai mengontrol.',
          textAlign: TextAlign.center,
          style: TextStyle(color: NaraColors.muted),
        ),
      ],
    );
  }

  Widget _errorView() {
    return Center(
      child: Padding(
        padding: const EdgeInsets.all(24),
        child: Column(
          mainAxisSize: MainAxisSize.min,
          children: [
            const Icon(Icons.cloud_off, size: 44, color: NaraColors.muted),
            const SizedBox(height: 12),
            Text(
              _error!,
              textAlign: TextAlign.center,
              style: const TextStyle(color: NaraColors.muted),
            ),
            const SizedBox(height: 16),
            FilledButton(
              onPressed: _load,
              child: const Text('Coba Lagi'),
            ),
          ],
        ),
      ),
    );
  }

  Widget _deviceCard(Device d) {
    final online = d.isOnline;
    return Card(
      child: Padding(
        padding: const EdgeInsets.all(16),
        child: Column(
          crossAxisAlignment: CrossAxisAlignment.start,
          children: [
            Row(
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
                          fontWeight: FontWeight.w800,
                          color: NaraColors.black,
                        ),
                      ),
                      const SizedBox(height: 2),
                      Text(
                        d.deviceId,
                        style: const TextStyle(
                          fontSize: 12,
                          color: NaraColors.muted,
                        ),
                      ),
                    ],
                  ),
                ),
                Container(
                  padding:
                      const EdgeInsets.symmetric(horizontal: 10, vertical: 5),
                  decoration: BoxDecoration(
                    color: online
                        ? NaraColors.green.withValues(alpha: .12)
                        : NaraColors.muted.withValues(alpha: .12),
                    borderRadius: BorderRadius.circular(20),
                  ),
                  child: Text(
                    d.status.toUpperCase(),
                    style: TextStyle(
                      fontSize: 12,
                      fontWeight: FontWeight.w700,
                      color: online ? NaraColors.green : NaraColors.muted,
                    ),
                  ),
                ),
              ],
            ),
            const SizedBox(height: 16),
            Text(
              'Mode sekarang: ${d.modeLabel}',
              style: const TextStyle(
                fontSize: 13,
                fontWeight: FontWeight.w600,
                color: NaraColors.black,
              ),
            ),
            const SizedBox(height: 10),
            Row(
              children: _modes.map((m) {
                final active = d.mode == m.$1;
                return Expanded(
                  child: Padding(
                    padding: const EdgeInsets.only(right: 6),
                    child: InkWell(
                      onTap: _sending || !online
                          ? null
                          : () => _setMode(d, m.$1),
                      borderRadius: BorderRadius.circular(10),
                      child: Container(
                        padding: const EdgeInsets.symmetric(vertical: 12),
                        decoration: BoxDecoration(
                          color: active ? NaraColors.pink : NaraColors.white,
                          borderRadius: BorderRadius.circular(10),
                          border: Border.all(
                            color: active
                                ? NaraColors.pink
                                : NaraColors.black,
                            width: 1.2,
                          ),
                        ),
                        child: Column(
                          children: [
                            Icon(
                              m.$3,
                              size: 20,
                              color: active
                                  ? NaraColors.white
                                  : NaraColors.muted,
                            ),
                            const SizedBox(height: 4),
                            Text(
                              m.$2,
                              style: TextStyle(
                                fontSize: 10,
                                fontWeight: FontWeight.w700,
                                color: active
                                    ? NaraColors.white
                                    : NaraColors.black,
                              ),
                            ),
                          ],
                        ),
                      ),
                    ),
                  ),
                );
              }).toList(),
            ),
          ],
        ),
      ),
    );
  }
}