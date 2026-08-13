class Device {
  final int id;
  final String deviceId;
  final String name;
  final String status;
  final String mode;
  final String? firmwareVersion;
  final String? ipAddress;
  final DateTime? lastSeen;
  final bool isActive;
  final bool isPaired;

  const Device({
    required this.id,
    required this.deviceId,
    required this.name,
    required this.status,
    required this.mode,
    this.firmwareVersion,
    this.ipAddress,
    this.lastSeen,
    required this.isActive,
    required this.isPaired,
  });

  factory Device.fromJson(Map<String, dynamic> json) => Device(
        id: (json['id'] as num).toInt(),
        deviceId: json['device_id'] as String? ?? '',
        name: json['name'] as String? ?? '',
        status: json['status'] as String? ?? 'offline',
        mode: json['mode'] as String? ?? '',
        firmwareVersion: json['firmware_version'] as String?,
        ipAddress: json['ip_address'] as String?,
        lastSeen: json['last_seen'] != null
            ? DateTime.tryParse(json['last_seen'] as String)
            : null,
        isActive: json['is_active'] as bool? ?? true,
        isPaired: json['is_paired'] as bool? ?? false,
      );

  bool get isOnline => status.toLowerCase() == 'online';

  String get modeLabel {
    switch (mode) {
      case 'VOICE_WITH_AI':
        return 'Voice AI';
      case 'LEARNING':
        return 'Belajar';
      case 'PRACTICE':
        return 'Latihan';
      case 'CODING_LAB':
        return 'Coding Lab';
      default:
        return mode;
    }
  }
}

class ProgressSummary {
  final int totalMaterials;
  final int completed;
  final double? averageScore;
  final Map<String, dynamic> bySubject;
  final int streak;

  const ProgressSummary({
    required this.totalMaterials,
    required this.completed,
    this.averageScore,
    required this.bySubject,
    required this.streak,
  });

  factory ProgressSummary.fromJson(Map<String, dynamic> json) => ProgressSummary(
        totalMaterials: (json['total_materials'] as num?)?.toInt() ?? 0,
        completed: (json['completed'] as num?)?.toInt() ?? 0,
        averageScore: (json['average_score'] as num?)?.toDouble(),
        bySubject: json['by_subject'] as Map<String, dynamic>? ?? {},
        streak: (json['streak'] as num?)?.toInt() ?? 0,
      );

  double get percent =>
      totalMaterials == 0 ? 0 : (completed / totalMaterials) * 100;
}