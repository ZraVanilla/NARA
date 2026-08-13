import 'dart:async';

import 'package:flutter/foundation.dart';

import '../api/api_client.dart';
import '../api/nara_api.dart';
import '../models/user.dart';

class AuthState extends ChangeNotifier {
  final NaraApi _api = NaraApi();
  AppUser? user;
  bool loading = false;
  String? error;

  Future<void> restoreSession() async {
    loading = true;
    notifyListeners();
    try {
      final token = await ApiClient.instance.loadToken();
      if (token == null || token.isEmpty) {
        user = null;
        return;
      }
      final me = await _api.me();
      user = me;
    } catch (_) {
      // Token expired / invalid → clear.
      await ApiClient.instance.clearAuth();
      user = null;
    } finally {
      loading = false;
      notifyListeners();
    }
  }

  Future<bool> login(String email, String password) async {
    loading = true;
    error = null;
    notifyListeners();
    try {
      final result = await _api.login(email: email, password: password);
      await ApiClient.instance.saveAuth(result);
      user = result.user;
      return true;
    } on ApiException catch (e) {
      error = e.message;
      return false;
    } finally {
      loading = false;
      notifyListeners();
    }
  }

  Future<bool> register({
    required String name,
    required String email,
    required String password,
    String? educationLevel,
  }) async {
    loading = true;
    error = null;
    notifyListeners();
    try {
      final result = await _api.register(
        name: name,
        email: email,
        password: password,
        educationLevel: educationLevel,
      );
      await ApiClient.instance.saveAuth(result);
      user = result.user;
      return true;
    } on ApiException catch (e) {
      error = e.message;
      return false;
    } finally {
      loading = false;
      notifyListeners();
    }
  }

  Future<bool> googleLogin(String credential) async {
    loading = true;
    error = null;
    notifyListeners();
    try {
      final result = await _api.googleLogin(credential);
      await ApiClient.instance.saveAuth(result);
      user = result.user;
      return true;
    } on ApiException catch (e) {
      error = e.message;
      return false;
    } finally {
      loading = false;
      notifyListeners();
    }
  }

  Future<void> logout() async {
    await ApiClient.instance.clearAuth();
    user = null;
    notifyListeners();
  }
}