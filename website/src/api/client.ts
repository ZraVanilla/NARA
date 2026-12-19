import type {
  BookCatalogItem,
  ConversationDetail,
  ConversationListItem,
  Device,
  DeviceCommandResponse,
  DeviceListResponse,
  ExerciseItem,
  FirmwareInfo,
  LeaderboardEntry,
  MaterialDetail,
  MaterialListResponse,
  MaterialStudyKit,
  PersonalAccessToken,
  PersonalAccessTokenCreated,
  PracticeSessionListItem,
  PracticeSessionResult,
  PracticeSessionStartResponse,
  ProgressItem,
  ProgressSummary,
  SubmissionOut,
  SystemHealth,
  TokenPairResponse,
  TutorResponse,
  User,
  VoiceOption,
  YouTubeVideo,
} from '../types/nara';

const ACCESS_TOKEN_KEY = 'nara_access_token';
const REFRESH_TOKEN_KEY = 'nara_refresh_token';
const API_BASE_KEY = 'nara_api_base';

declare global {
  interface Window {
    NARA_API_BASE?: string;
    google?: {
      accounts?: {
        id?: {
          initialize: (cfg: {
            client_id: string;
            callback: (resp: { credential: string }) => void;
          }) => void;
          renderButton: (el: HTMLElement, opts: Record<string, unknown>) => void;
        };
      };
    };
  }
}

export function getApiBase(): string {
  const override = localStorage.getItem(API_BASE_KEY) || window.NARA_API_BASE;
  if (override) return override.replace(/\/+$/, '');
  // On Vite dev server, use relative paths so vite proxy handles /api and /ws cleanly
  if (window.location.port === '5173' || window.location.port === '5174') {
    return '';
  }
  return window.location.origin;
}

export function setApiBase(url: string): void {
  const cleaned = url.trim().replace(/\/+$/, '');
  if (!cleaned) {
    localStorage.removeItem(API_BASE_KEY);
  } else {
    localStorage.setItem(API_BASE_KEY, cleaned);
  }
}

export function getAccessToken(): string | null {
  return localStorage.getItem(ACCESS_TOKEN_KEY);
}

export function setTokens(accessToken: string, refreshToken?: string): void {
  localStorage.setItem(ACCESS_TOKEN_KEY, accessToken);
  if (refreshToken) {
    localStorage.setItem(REFRESH_TOKEN_KEY, refreshToken);
  }
}

export function clearTokens(): void {
  localStorage.removeItem(ACCESS_TOKEN_KEY);
  localStorage.removeItem(REFRESH_TOKEN_KEY);
}

export class ApiError extends Error {
  status: number;
  detail: string;
  constructor(status: number, detail: string) {
    super(detail);
    this.status = status;
    this.detail = detail;
  }
}

async function tryRefreshToken(): Promise<boolean> {
  const refresh = localStorage.getItem(REFRESH_TOKEN_KEY);
  if (!refresh) return false;
  try {
    const res = await fetch(`${getApiBase()}/api/v1/auth/refresh`, {
      method: 'POST',
      headers: { 'Content-Type': 'application/json' },
      body: JSON.stringify({ refresh_token: refresh }),
    });
    if (!res.ok) return false;
    const data = (await res.json()) as TokenPairResponse;
    if (data.access_token) {
      setTokens(data.access_token, data.refresh_token);
      return true;
    }
    return false;
  } catch {
    return false;
  }
}

async function apiFetch<T>(
  path: string,
  options: RequestInit = {},
  retryOn401 = true,
  responseType: 'json' | 'blob' = 'json',
): Promise<T> {
  const token = getAccessToken();
  const headers = new Headers(options.headers || {});
  if (!(options.body instanceof FormData) && !headers.has('Content-Type') && options.body) {
    headers.set('Content-Type', 'application/json');
  }
  if (token && !headers.has('Authorization')) {
    headers.set('Authorization', `Bearer ${token}`);
  }

  let res: Response;
  try {
    res = await fetch(`${getApiBase()}${path}`, {
      ...options,
      headers,
    });
  } catch {
    throw new ApiError(
      0,
      'Server NARA tidak dapat dihubungi. Pastikan server aktif atau cek pengaturan URL API.',
    );
  }

  if (res.status === 401 && retryOn401 && localStorage.getItem(REFRESH_TOKEN_KEY)) {
    const refreshed = await tryRefreshToken();
    if (refreshed) {
      return apiFetch<T>(path, options, false, responseType);
    }
  }

  if (res.status === 204) {
    return undefined as T;
  }

  if (res.ok && responseType === 'blob') return await res.blob() as T;

  const contentType = res.headers.get('content-type') || '';
  const payload = contentType.includes('application/json')
    ? await res.json().catch(() => null)
    : await res.text().catch(() => '');

  if (!res.ok) {
    const detail =
      (payload && typeof payload === 'object' && 'detail' in payload
        ? typeof (payload as { detail: unknown }).detail === 'string'
          ? (payload as { detail: string }).detail
          : JSON.stringify((payload as { detail: unknown }).detail)
        : typeof payload === 'string' && payload
          ? payload
          : `Request gagal (${res.status})`);
    throw new ApiError(res.status, detail);
  }

  return payload as T;
}

export const naraApi = {
  // --- Auth ---
  async getGoogleConfig(): Promise<{ client_id: string }> {
    return apiFetch('/api/v1/auth/google/config', {}, false);
  },

  async register(body: {
    name: string;
    email: string;
    password: string;
    education_level: string;
    grade?: number | null;
  }): Promise<TokenPairResponse> {
    return apiFetch('/api/v1/auth/register', {
      method: 'POST',
      body: JSON.stringify(body),
    }, false);
  },

  async login(email: string, password: string): Promise<TokenPairResponse> {
    const res = await apiFetch<TokenPairResponse>(
      '/api/v1/auth/login',
      {
        method: 'POST',
        body: JSON.stringify({ email, password }),
      },
      false,
    );
    if (!res.access_token) {
      throw new ApiError(500, 'Token akses tidak ditemukan dari server.');
    }
    setTokens(res.access_token, res.refresh_token);
    return res;
  },

  async googleLogin(credential: string): Promise<TokenPairResponse> {
    const res = await apiFetch<TokenPairResponse>(
      '/api/v1/auth/google',
      {
        method: 'POST',
        body: JSON.stringify({ credential }),
      },
      false,
    );
    if (res.access_token) {
      setTokens(res.access_token, res.refresh_token);
    }
    return res;
  },

  async logout(): Promise<void> {
    try {
      await apiFetch('/api/v1/auth/logout', { method: 'POST' }, false);
    } finally {
      clearTokens();
    }
  },

  async getMe(): Promise<User> {
    return apiFetch('/api/v1/auth/me');
  },

  async updateMe(body: {
    name?: string;
    education_level?: string;
    grade?: number | null;
  }): Promise<User> {
    return apiFetch('/api/v1/auth/me', {
      method: 'PATCH',
      body: JSON.stringify(body),
    });
  },

  // --- Personal Access Tokens ---
  async listTokens(): Promise<PersonalAccessToken[]> {
    return apiFetch('/api/v1/auth/tokens');
  },

  async createToken(name: string): Promise<PersonalAccessTokenCreated> {
    return apiFetch('/api/v1/auth/tokens', {
      method: 'POST',
      body: JSON.stringify({ name }),
    });
  },

  async revokeToken(id: number): Promise<void> {
    return apiFetch(`/api/v1/auth/tokens/${id}`, { method: 'DELETE' });
  },

  // --- Progress ---
  async getProgressSummary(): Promise<ProgressSummary> {
    return apiFetch('/api/v1/progress/summary');
  },

  async getProgressList(): Promise<{ total: number; items: ProgressItem[] }> {
    return apiFetch('/api/v1/progress');
  },

  async startProgress(materialId: number): Promise<ProgressItem> {
    return apiFetch('/api/v1/progress/start', {
      method: 'POST',
      body: JSON.stringify({ material_id: materialId }),
    });
  },

  async updateProgress(
    materialId: number,
    body: { completed?: boolean; score?: number },
  ): Promise<ProgressItem> {
    return apiFetch(`/api/v1/progress/${materialId}`, {
      method: 'PATCH',
      body: JSON.stringify(body),
    });
  },

  // --- Materials ---
  async getMaterials(params?: {
    education_level?: string;
    subject?: string;
    search?: string;
    page?: number;
    page_size?: number;
  }): Promise<MaterialListResponse> {
    const qs = new URLSearchParams();
    if (params?.education_level) qs.set('education_level', params.education_level);
    if (params?.subject) qs.set('subject', params.subject);
    if (params?.search) qs.set('search', params.search);
    if (params?.page) qs.set('page', String(params.page));
    qs.set('page_size', String(params?.page_size ?? 50));
    const q = qs.toString();
    return apiFetch(`/api/v1/materials${q ? `?${q}` : ''}`);
  },

  async getMaterial(id: number): Promise<MaterialDetail> {
    return apiFetch(`/api/v1/materials/${id}`);
  },

  async getMaterialStudyKit(id: number): Promise<MaterialStudyKit> {
    return apiFetch(`/api/v1/materials/${id}/study-kit`);
  },

  async getBooks(signal?: AbortSignal): Promise<{ books: BookCatalogItem[] }> {
    return apiFetch('/api/v1/books', { signal });
  },

  async getBook(id: string, signal?: AbortSignal): Promise<{ page_count: number }> {
    return apiFetch(`/api/v1/books/${encodeURIComponent(id)}`, { signal });
  },

  async getBookPage(id: string, page: number, signal?: AbortSignal, cover = false): Promise<Blob> {
    const path = `/api/v1/books/${encodeURIComponent(id)}/pages/${page}`;
    return apiFetch<Blob>(cover ? `${path}?cover=true` : path, { signal }, true, 'blob');
  },

  // --- Devices ---
  async listDevices(): Promise<DeviceListResponse> {
    return apiFetch('/api/v1/devices');
  },

  async linkDeviceByCode(code: string): Promise<{ message?: string; device?: Device }> {
    return apiFetch('/api/v1/devices/code/link', {
      method: 'POST',
      body: JSON.stringify({ code: code.replace(/\s+/g, '') }),
    });
  },

  async sendDeviceCommand(
    deviceIdentifier: string,
    command: string,
    payload?: Record<string, unknown>,
  ): Promise<DeviceCommandResponse> {
    return apiFetch(`/api/v1/devices/${encodeURIComponent(deviceIdentifier)}/commands`, {
      method: 'POST',
      body: JSON.stringify({ command, payload: payload ?? {} }),
    });
  },

  async triggerCompanionReact(body: {
    event_type: string;
    detail?: string;
    topic?: string;
    combo?: number;
    text?: string;
    force?: boolean;
  }): Promise<{ sent_devices: number; spoken_text: string }> {
    return apiFetch('/api/v1/devices/companion/react', {
      method: 'POST',
      body: JSON.stringify(body),
    });
  },

  // --- Practice ---
  async startPracticeSession(body: {
    education_level?: string;
    subject?: string;
    material_id?: number;
    question_count?: number;
    difficulty?: string;
  }): Promise<PracticeSessionStartResponse> {
    return apiFetch('/api/v1/practice/sessions', {
      method: 'POST',
      body: JSON.stringify(body),
    });
  },

  async submitPracticeSession(
    sessionId: number,
    answers: { question_id: number; answer: string }[],
  ): Promise<PracticeSessionResult> {
    return apiFetch(`/api/v1/practice/sessions/${sessionId}/submit`, {
      method: 'POST',
      body: JSON.stringify(answers),
    });
  },

  async listPracticeSessions(): Promise<{ total: number; items: PracticeSessionListItem[] }> {
    return apiFetch('/api/v1/practice/sessions');
  },

  // --- Coding Lab ---
  async listExercises(params?: {
    education_level?: string;
    subject?: string;
  }): Promise<{ total: number; items: ExerciseItem[] }> {
    const qs = new URLSearchParams();
    if (params?.education_level) qs.set('education_level', params.education_level);
    if (params?.subject) qs.set('subject', params.subject);
    const q = qs.toString();
    return apiFetch(`/api/v1/coding-lab/exercises${q ? `?${q}` : ''}`);
  },

  async submitExerciseCode(exerciseId: number, code: string): Promise<SubmissionOut> {
    return apiFetch(`/api/v1/coding-lab/exercises/${exerciseId}/submit`, {
      method: 'POST',
      body: JSON.stringify({ code }),
    });
  },

  // --- AI Tutor, Voice, Vision & YouTube ---
  async listConversations(): Promise<{ total: number; items: ConversationListItem[] }> {
    return apiFetch('/api/v1/ai/tutor/conversations');
  },

  async getConversation(convId: number): Promise<ConversationDetail> {
    return apiFetch(`/api/v1/ai/tutor/conversations/${convId}`);
  },

  async createConversation(body: {
    education_level: string;
    subject: string;
    title?: string;
  }): Promise<TutorResponse> {
    return apiFetch('/api/v1/ai/tutor/conversations', {
      method: 'POST',
      body: JSON.stringify(body),
    });
  },

  async sendTutorMessage(convId: number, content: string): Promise<TutorResponse> {
    return apiFetch(`/api/v1/ai/tutor/conversations/${convId}/messages`, {
      method: 'POST',
      body: JSON.stringify({ content }),
    });
  },

  async searchYouTube(q: string, level?: string): Promise<YouTubeVideo[]> {
    const qs = new URLSearchParams({ q });
    if (level) qs.set('level', level);
    const res = await apiFetch<{ videos?: YouTubeVideo[]; items?: YouTubeVideo[] } | YouTubeVideo[]>(
      `/api/v1/ai/youtube/search?${qs.toString()}`,
    );
    if (Array.isArray(res)) return res;
    return res.videos || res.items || [];
  },

  async listVoices(): Promise<VoiceOption[]> {
    const res = await apiFetch<{ voices?: VoiceOption[] } | VoiceOption[]>('/api/v1/ai/voices');
    if (Array.isArray(res)) return res;
    return res.voices || [];
  },

  async textToSpeech(text: string, voice = 'kore'): Promise<Blob> {
    const token = getAccessToken();
    const res = await fetch(`${getApiBase()}/api/v1/ai/tts`, {
      method: 'POST',
      headers: {
        'Content-Type': 'application/json',
        ...(token ? { Authorization: `Bearer ${token}` } : {}),
      },
      body: JSON.stringify({ text, voice }),
    });
    if (!res.ok) {
      throw new ApiError(res.status, 'Gagal membuat audio TTS');
    }
    return res.blob();
  },

  async analyzeVision(body: {
    image: string;
    prompt: string;
    education_level?: string;
    subject?: string;
  }): Promise<{ reply: string }> {
    return apiFetch('/api/v1/ai/vision', {
      method: 'POST',
      body: JSON.stringify(body),
    });
  },

  // --- Gamification, OTA & System Health ---
  async getLeaderboard(limit = 5): Promise<LeaderboardEntry[]> {
    return apiFetch(`/api/v1/progress/leaderboard?limit=${limit}`);
  },

  async getLatestFirmware(): Promise<FirmwareInfo> {
    return apiFetch('/api/v1/devices/firmware/latest');
  },

  async triggerDeviceOta(deviceId: string): Promise<DeviceCommandResponse> {
    return apiFetch(`/api/v1/devices/${encodeURIComponent(deviceId)}/ota`, {
      method: 'POST',
    });
  },

  async getSystemHealth(): Promise<SystemHealth> {
    return apiFetch('/api/v1/admin/health');
  },
};

export function connectNaraWebSocket(
  onMessage: (event: { event?: string; [key: string]: unknown }) => void,
): WebSocket | null {
  const token = getAccessToken();
  if (!token) return null;
  const base = getApiBase();
  let wsUrl: string;
  if (!base) {
    const proto = window.location.protocol === 'https:' ? 'wss:' : 'ws:';
    wsUrl = `${proto}//${window.location.host}/ws?token=${encodeURIComponent(token)}`;
  } else {
    wsUrl = `${base.replace(/^http/i, 'ws')}/ws?token=${encodeURIComponent(token)}`;
  }
  try {
    const ws = new WebSocket(wsUrl);
    ws.onmessage = (ev) => {
      try {
        const parsed = JSON.parse(ev.data);
        onMessage(parsed);
      } catch {
        // ignore non-json pong
      }
    };
    return ws;
  } catch {
    return null;
  }
}
