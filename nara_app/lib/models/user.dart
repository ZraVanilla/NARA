class AppUser {
  final int id;
  final String name;
  final String email;
  final String role;
  final String? educationLevel;
  final int? grade;
  final bool isActive;

  const AppUser({
    required this.id,
    required this.name,
    required this.email,
    required this.role,
    this.educationLevel,
    this.grade,
    required this.isActive,
  });

  factory AppUser.fromJson(Map<String, dynamic> json) => AppUser(
        id: (json['id'] as num).toInt(),
        name: json['name'] as String? ?? '',
        email: json['email'] as String? ?? '',
        role: json['role'] as String? ?? 'STUDENT',
        educationLevel: json['education_level'] as String?,
        grade: json['grade'] as int?,
        isActive: json['is_active'] as bool? ?? true,
      );

  Map<String, dynamic> toJson() => {
        'id': id,
        'name': name,
        'email': email,
        'role': role,
        'education_level': educationLevel,
        'grade': grade,
        'is_active': isActive,
      };
}

class AuthResult {
  final String accessToken;
  final AppUser user;

  const AuthResult({required this.accessToken, required this.user});

  factory AuthResult.fromJson(Map<String, dynamic> json) => AuthResult(
        accessToken: json['access_token'] as String? ?? '',
        user: AppUser.fromJson(json['user'] as Map<String, dynamic>? ?? {}),
      );
}