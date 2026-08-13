class ApiConfig {
  static const String baseUrl = 'http://192.168.1.14:8000/api/v1';
  static const String wsUrl = 'ws://192.168.1.14:8000/ws';

  static String get wsWithToken {
    return '$wsUrl?token=$_lastToken';
  }

  static String _lastToken = '';

  static void setToken(String token) {
    _lastToken = token;
  }
}