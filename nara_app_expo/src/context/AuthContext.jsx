import React, { createContext, useContext, useEffect, useState } from 'react';
import { clearAuth, getToken, getUser, saveUser, setToken } from '../api/client';
import * as api from '../api';

const AuthContext = createContext(null);

export function AuthProvider({ children }) {
  const [user, setUser] = useState(null);
  const [loading, setLoading] = useState(true);
  const [error, setError] = useState(null);

  // Restore session on start
  useEffect(() => {
    (async () => {
      try {
        const token = await getToken();
        if (!token) {
          setUser(null);
          return;
        }
        try {
          const me = await api.me();
          setUser(me);
          await saveUser(me);
        } catch {
          // token invalid/expired
          await clearAuth();
          setUser(null);
        }
      } finally {
        setLoading(false);
      }
    })();
  }, []);

  const _applyAuth = async (result) => {
    await setToken(result.access_token);
    await saveUser(result.user);
    setUser(result.user);
    setError(null);
    return result.user;
  };

  const login = async (email, password) => {
    setError(null);
    try {
      const result = await api.login({ email, password });
      return await _applyAuth(result);
    } catch (e) {
      setError(e.message);
      throw e;
    }
  };

  const register = async (data) => {
    setError(null);
    try {
      const result = await api.register(data);
      return await _applyAuth(result);
    } catch (e) {
      setError(e.message);
      throw e;
    }
  };

  const googleLogin = async (credential) => {
    setError(null);
    try {
      const result = await api.googleLogin(credential);
      return await _applyAuth(result);
    } catch (e) {
      setError(e.message);
      throw e;
    }
  };

  const logout = async () => {
    await clearAuth();
    setUser(null);
    setError(null);
  };

  return (
    <AuthContext.Provider
      value={{ user, loading, error, login, register, googleLogin, logout }}
    >
      {children}
    </AuthContext.Provider>
  );
}

export function useAuth() {
  return useContext(AuthContext);
}