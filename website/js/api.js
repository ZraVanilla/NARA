/* === NARA API Client ===
   Talks to FastAPI backend via fetch. Handles JWT auth.
*/
// Set window.NARA_API_BASE before loading this file for a public tunnel.
const API_BASE = window.NARA_API_BASE || 'http://192.168.1.14:8000/api/v1';
window.NARA_API_BASE = API_BASE;

const api = {
    _token: null,
    _user: null,

    get token() { return this._token || localStorage.getItem('nara_token'); },
    set token(t) { this._token = t; if (t) localStorage.setItem('nara_token', t); else localStorage.removeItem('nara_token'); },

    get user() { return this._user; },
    set user(u) { this._user = u; if (u) localStorage.setItem('nara_user', JSON.stringify(u)); else localStorage.removeItem('nara_user'); },

    async _fetch(method, path, body = null) {
        const headers = { 'Content-Type': 'application/json' };
        if (this.token) headers['Authorization'] = `Bearer ${this.token}`;

        const opts = { method, headers };
        if (body) opts.body = JSON.stringify(body);

        let resp;
        try {
            resp = await fetch(`${API_BASE}${path}`, opts);
        } catch (error) {
            throw new Error('Server tidak dapat dihubungi. Pastikan API aktif dan URL/CORS sudah benar.');
        }
        if (resp.status === 401) { this.token = null; this.user = null; return null; }

        const contentType = resp.headers.get('content-type') || '';
        if (contentType.includes('application/json')) {
            const data = await resp.json();
            if (!resp.ok) throw new Error(data.detail || `HTTP ${resp.status}`);
            return data;
        }
        if (!resp.ok) throw new Error(`HTTP ${resp.status}`);
        return resp;
    },

    /* ── Auth ── */
    async login(email, password) {
        const data = await this._fetch('POST', '/auth/login', { email, password });
        if (data) {
            this.token = data.access_token;
            if (data.user) this.user = data.user;
        }
        if (!data?.access_token || !data?.user) throw new Error('Login gagal: response server tidak valid.');
        return data;
    },

    async register(name, email, password, education_level) {
        const data = await this._fetch('POST', '/auth/register', { name, email, password, education_level });
        return data;
    },

    async validateSession() {
        const user = await this._fetch('GET', '/auth/me');
        if (!user) throw new Error('Sesi tidak valid.');
        this.user = user;
        return user;
    },

    async getGoogleConfig() { return this._fetch('GET', '/auth/google/config'); },
    async googleLogin(credential) {
        const data = await this._fetch('POST', '/auth/google', { credential });
        if (!data?.access_token || !data?.user) throw new Error('Login Google gagal.');
        this.token = data.access_token;
        this.user = data.user;
        return data;
    },

    logout() { this.token = null; this.user = null; },

    /* ── Materials ── */
    async getMaterials(params = {}) {
        const qs = new URLSearchParams(params).toString();
        return this._fetch('GET', `/materials${qs ? '?' + qs : ''}`);
    },
    async getMaterial(id) {
        return this._fetch('GET', `/materials/${id}`);
    },

    /* ── Progress ── */
    async getProgress() { return this._fetch('GET', '/progress/summary'); },
    async startProgress(material_id) { return this._fetch('POST', '/progress/start', { material_id }); },
    async updateProgress(material_id, data) { return this._fetch('PATCH', `/progress/${material_id}`, data); },

    /* ── Practice ── */
    async getQuestions(params = {}) {
        const data = { ...params, question_count: params.question_count || 10 };
        return this._fetch('POST', '/practice/sessions', data);
    },
    async startPractice(material_id, question_count = 10) {
        return this._fetch('POST', '/practice/sessions', { material_id, question_count });
    },
    async submitPractice(session_id, answers) {
        return this._fetch('POST', `/practice/sessions/${session_id}/submit`, answers);
    },
    async checkAnswer(question_id, answer) {
        return this._fetch('POST', `/practice/questions/${question_id}/check`, { answer });
    },

    /* ── Coding Lab ── */
    async getCodingExercises() { return this._fetch('GET', '/coding-lab/exercises'); },
    async submitCoding(exercise_id, code) {
        return this._fetch('POST', `/coding-lab/exercises/${exercise_id}/submit`, { code });
    },
    async runCoding(exercise_id, code) {
        return this.submitCoding(exercise_id, code);
    },

    /* ── AI Tutor ── */
    async createConversation(education_level, subject) {
        return this._fetch('POST', '/ai/tutor/conversations', { education_level, subject });
    },
    async getConversations() { return this._fetch('GET', '/ai/tutor/conversations'); },
    async sendMessage(conv_id, content) {
        return this._fetch('POST', `/ai/tutor/conversations/${conv_id}/messages`, { content });
    },
    async searchYouTube(q, level = 'SD') {
        return this._fetch('GET', `/ai/youtube/search?q=${encodeURIComponent(q)}&level=${encodeURIComponent(level)}`);
    },

    /* ── Devices ── */
    async getDevices() { return this._fetch('GET', '/devices'); },
    async pairDevice(device_id, pairing_code) {
        return this._fetch('POST', `/devices/${device_id}/pair/confirm`, { pairing_code });
    },
    async sendDeviceCommand(device_id, command, payload = null) {
        return this._fetch('POST', `/devices/${device_id}/commands`, { command, payload });
    },

    /* ── Users ── */
    async getProfile() { return this._fetch('GET', '/auth/me'); },
    async updateProfile(data) { return this._fetch('PATCH', '/auth/me', data); },
};
