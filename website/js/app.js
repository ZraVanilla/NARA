/* === NARA SPA — Main Application === */
(function () {
'use strict';

// ─── STATE ───
let currentView = 'dashboard';
let convId = null;
let materialsCache = null;
let currentPractice = null;
let tutorConvId = null;
let tutorConvLevel = null;

// ─── AUTH CHECK ───
async function init() {
    showAuth();
    if (api.token) {
        try {
            await api.validateSession();
            showApp();
        } catch (error) {
            api.logout();
        }
    }
    setupGoogleLogin();
}

// ─── AUTH ───
function showAuth() {
    document.getElementById('auth-screen').style.display = 'flex';
    document.getElementById('app-screen').style.display = 'none';
}

function showApp() {
    document.getElementById('auth-screen').style.display = 'none';
    document.getElementById('app-screen').style.display = 'block';
    document.getElementById('profile-name').textContent = api.user?.name || api.user?.full_name || localStorage.getItem('nara_user_name') || 'User';
    document.getElementById('profile-email').textContent = api.user?.email || '';

    // Try to restore user from localStorage
    if (!api.user) {
        try { api.user = JSON.parse(localStorage.getItem('nara_user')); } catch(e) {}
    }
    loadDashboard();
    connectRealtime();
}

let realtimeSocket = null;
function connectRealtime() {
    if (realtimeSocket || !api.token) return;
    const apiUrl = new URL(window.NARA_API_BASE);
    const wsProtocol = apiUrl.protocol === 'https:' ? 'wss:' : 'ws:';
    realtimeSocket = new WebSocket(`${wsProtocol}//${apiUrl.host}/ws?token=${encodeURIComponent(api.token)}`);
    realtimeSocket.onmessage = event => {
        const message = JSON.parse(event.data);
        if (message.event !== 'device_status') return;
        const data = message.data || {};
        const status = document.getElementById('dash-device-status');
        const detail = document.getElementById('dash-device-detail');
        if (status) status.textContent = `${data.device_id || 'NARA'} (${data.status || 'unknown'})`;
        if (detail) detail.textContent = `Mode: ${data.mode || '--'}`;
    };
    realtimeSocket.onclose = () => { realtimeSocket = null; };
}

document.getElementById('login-form').addEventListener('submit', async e => {
    e.preventDefault();
    const errEl = document.getElementById('login-error');
    errEl.style.display = 'none';
    try {
        await api.login(document.getElementById('login-email').value, document.getElementById('login-password').value);
        showApp();
    } catch(err) { errEl.textContent = err.message; errEl.style.display = 'block'; }
});

document.getElementById('register-form').addEventListener('submit', async e => {
    e.preventDefault();
    const errEl = document.getElementById('reg-error');
    errEl.style.display = 'none';
    try {
        await api.register(
            document.getElementById('reg-name').value,
            document.getElementById('reg-email').value,
            document.getElementById('reg-password').value,
            document.getElementById('reg-level').value,
        );
        document.getElementById('show-login').click();
        document.getElementById('login-email').value = document.getElementById('reg-email').value;
        errEl.style.display = 'none';
        const loginErr = document.getElementById('login-error');
        loginErr.textContent = 'Akun berhasil dibuat. Silakan login dengan email dan password tersebut.';
        loginErr.style.display = 'block';
    } catch(err) { errEl.textContent = err.message; errEl.style.display = 'block'; }
});

async function setupGoogleLogin() {
    const btn = document.getElementById('google-login-button');
    if (!btn) return;
    try {
        const config = await api.getGoogleConfig();
        if (!config?.client_id) {
            btn.innerHTML = '<small>Login Google belum dikonfigurasi.</small>';
            return;
        }
        const init = () => {
            if (!window.google?.accounts?.id) return false;
            google.accounts.id.initialize({
                client_id: config.client_id,
                ux_mode: 'popup',
                callback: async response => {
                    const error = document.getElementById('login-error');
                    try { await api.googleLogin(response.credential); showApp(); }
                    catch (err) { error.textContent = err.message; error.style.display = 'block'; }
                },
            });
            return true;
        };
        let attempts = 0;
        const timer = setInterval(() => {
            if (init()) clearInterval(timer);
            else if (++attempts > 20) clearInterval(timer);
        }, 250);
        btn.addEventListener('click', () => {
            if (!window.google?.accounts?.id) return;
            google.accounts.id.prompt();
        });
    } catch (error) {
        btn.innerHTML = '<small>Login Google tidak tersedia.</small>';
    }
}

document.getElementById('show-register').addEventListener('click', e => {
    e.preventDefault();
    document.getElementById('login-form').style.display = 'none';
    document.getElementById('register-form').style.display = 'block';
});
document.getElementById('show-login').addEventListener('click', e => {
    e.preventDefault();
    document.getElementById('register-form').style.display = 'none';
    document.getElementById('login-form').style.display = 'block';
});
document.getElementById('btn-logout').addEventListener('click', () => { api.logout(); showAuth(); });
document.getElementById('mobile-logout-btn').addEventListener('click', () => { api.logout(); showAuth(); });
document.getElementById('mobile-profile-btn').addEventListener('click', () => navigate('profile'));

// ─── ROUTING ───
function navigate(view) {
    currentView = view;

    // Update sidebar active
    document.querySelectorAll('.nav-item').forEach(el => el.classList.remove('active'));
    const navItem = document.querySelector(`.nav-item[data-view="${view}"]`);
    if (navItem) navItem.classList.add('active');

    // Update mobile nav
    document.querySelectorAll('.mobile-nav-item').forEach(el => el.classList.remove('active'));
    const mnav = document.querySelector(`.mobile-nav-item[data-view="${view}"]`);
    if (mnav) mnav.classList.add('active');

    // Switch view
    document.querySelectorAll('.view').forEach(v => v.classList.remove('active'));
    const viewEl = document.getElementById(`view-${view}`);
    if (viewEl) viewEl.classList.add('active');

    // Load content
    switch(view) {
        case 'dashboard': loadDashboard(); break;
        case 'belajar': loadBelajar(); break;
        case 'latihan': loadLatihan(); break;
        case 'coding': loadCodingLab(); break;
        case 'tutor': loadTutor(); break;
        case 'progress': loadProgress(); break;
        case 'device': loadDevice(); break;
        case 'profile': loadProfile(); break;
    }
}

document.querySelectorAll('.nav-item[data-view]').forEach(el => {
    el.addEventListener('click', () => navigate(el.dataset.view));
});
document.querySelectorAll('.mobile-nav-item[data-view]').forEach(el => {
    el.addEventListener('click', () => navigate(el.dataset.view));
});

// ─── DASHBOARD ───
async function loadDashboard() {
    const name = api.user?.name || api.user?.full_name || 'User';
    document.getElementById('dash-greeting').textContent = `Selamat datang, ${name}!`;
    document.getElementById('profile-name').textContent = name;
    document.getElementById('profile-avatar').textContent = name[0]?.toUpperCase() || '?';

    // Quick actions
    const quickActions = document.getElementById('dash-quick-actions');
    quickActions.innerHTML = [
        { icon: 'P', label: 'Belajar Materi', color: 'var(--blue)', action: 'belajar' },
        { icon: 'Q', label: 'Kerjakan Latihan', color: 'var(--pink)', action: 'latihan' },
        { icon: 'C', label: 'Coding Lab', color: 'var(--black)', action: 'coding' },
        { icon: 'N', label: 'AI Tutor', color: 'var(--pink)', action: 'tutor' },
    ].map(a => `<div class="card" style="text-align:center;cursor:pointer;padding:24px 16px;box-shadow:var(--shadow-sm);" onclick="document.querySelector('.nav-item[data-view=\\'${a.action}\\']').click()">
        <div style="width:48px;height:48px;background:${a.color};color:var(--white);border-radius:12px;border:2px solid var(--black);display:flex;align-items:center;justify-content:center;margin:0 auto 12px;font-size:24px;font-weight:800;">${a.icon}</div>
        <div style="font-weight:700;">${a.label}</div>
    </div>`).join('');

    // Progress
    try {
        const progress = await api.getProgress();
        if (progress) {
            const pct = progress.total_materials ? (progress.completed / progress.total_materials) * 100 : 0;
            document.getElementById('dash-progress-pct').textContent = `${Math.round(pct)}%`;
            document.getElementById('dash-progress-bar').style.width = `${pct}%`;
            document.getElementById('dash-progress-sub').textContent = `${progress.completed || 0} dari ${progress.total_materials || 0} materi selesai`;
            document.getElementById('dash-level').textContent = `Mata pelajaran: ${Object.keys(progress.by_subject || {}).length}`;
        }
    } catch(e) {
        console.warn('Progress fetch failed:', e);
        document.getElementById('dash-progress-pct').textContent = '--%';
        document.getElementById('dash-progress-sub').textContent = 'Belum ada data progress';
    }

    // Device status
    try {
        const deviceResponse = await api.getDevices();
        const devices = deviceResponse?.items || deviceResponse || [];
        if (devices.length > 0) {
            const d = devices[0];
            const isOnline = d.status === 'online';
            document.getElementById('dash-device-status').innerHTML = `<span class="status-dot ${isOnline ? 'online' : 'offline'}"></span> ${d.name} (${d.status})`;
            document.getElementById('dash-device-detail').textContent = `Mode: ${d.mode || 'idle'}`;
            document.getElementById('sidebar-device-text').textContent = d.name;
            document.getElementById('sidebar-device').querySelector('.status-dot').className = `status-dot ${isOnline ? 'online' : 'offline'}`;
            if (isOnline) document.getElementById('dash-sync-btn').disabled = false;
        }
    } catch(e) {}
}

// ─── BELAJAR ───
function renderJenjangPills(userLevel) {
    const container = document.getElementById('material-pills');
    const jenjang = userLevel ? userLevel.split('-')[0] : '';
    let html;
    if (userLevel) {
        html = `<div class="pill active" data-filter="${jenjang}">${jenjang}</div>`;
    } else {
        html = ['all', 'SD', 'SMP', 'SMA', 'SMK'].map(f =>
            `<div class="pill ${f === 'all' ? 'active' : ''}" data-filter="${f}">${f === 'all' ? 'Semua' : f}</div>`
        ).join('');
    }
    container.innerHTML = html;
}

async function loadBelajar() {
    const listEl = document.getElementById('material-list');
    listEl.innerHTML = '<div class="loading-placeholder">Memuat materi...</div>';

    const userLevel = (api.user?.education_level || '').trim().toUpperCase();
    renderJenjangPills(userLevel);
    if (userLevel) {
        _levelFilter = userLevel;
    } else {
        _levelFilter = 'all';
    }

    try {
        if (!materialsCache) {
            const resp = await api.getMaterials();
            materialsCache = resp.items || resp || [];
        }
        applyMaterialFilters();
    } catch(e) {
        listEl.innerHTML = `<div class="card" style="text-align:center;padding:40px;">Gagal memuat materi. Pastikan server berjalan.</div>`;
    }
}

function renderMaterials(items) {
    const listEl = document.getElementById('material-list');
    if (!items.length) {
        listEl.innerHTML = '<div class="empty-state">Belum ada materi tersedia.</div>';
        return;
    }
    const jenjangOrder = ['SD', 'SMP', 'SMA', 'SMK'];
    const grouped = {};
    items.forEach(m => {
        const key = (m.education_level || 'SD').split('-')[0].toUpperCase();
        (grouped[key] = grouped[key] || []).push(m);
    });
    const html = jenjangOrder.filter(k => grouped[k]).map(k => `
        <div class="material-group">
            <div class="material-group-header">${k}</div>
            <div class="material-grid">${grouped[k].map(cardHTML).join('')}</div>
        </div>
    `).join('');
    listEl.innerHTML = html;
}

function cardHTML(m) {
    const badgeCls = m.difficulty === 'pemula' ? 'badge-blue' : m.difficulty === 'menengah' ? 'badge-pink' : 'badge-black';
    return `<div class="card" style="display:flex;flex-direction:column;">
        <div style="display:flex;gap:8px;margin-bottom:12px;">
            <span class="material-badge ${badgeCls}">${m.difficulty || 'pemula'}</span>
            <span class="material-badge badge-white">${m.education_level || 'SD'}</span>
        </div>
        <h3 style="margin-bottom:8px;">${m.title}</h3>
        <p style="font-size:14px;opacity:0.7;flex:1;">${m.description || m.summary || 'Tidak ada deskripsi'}</p>
        <div style="margin-top:16px;display:flex;gap:8px;">
            <button class="btn btn-primary" onclick="window._openMaterial('${m.id}')">Buka</button>
            ${m.content_url ? `<a href="${m.content_url}" target="_blank" class="btn btn-white">Download</a>` : ''}
        </div>
    </div>`;
}

let _materialPages = [];
let _materialPageIdx = 0;
let _materialId = null;

function _parseMaterialBlocks(content) {
    const blocks = [];
    const lines = String(content || '').split(/\n+/).map(l => l.trim()).filter(Boolean);
    for (const line of lines) {
        const yt = line.match(/(?:youtube\.com\/(?:watch\?v=|embed\/|shorts\/)|youtu\.be\/)([\w-]{6,})/);
        if (yt) { blocks.push({ type: 'video', url: `https://www.youtube.com/embed/${yt[1]}` }); continue; }
        if (/^https?:\/\/\S+\.(png|jpe?g|gif|webp|svg)(\?\S*)?$/i.test(line)) {
            blocks.push({ type: 'image', url: line });
            continue;
        }
        if (/^#{1,4}\s/.test(line)) {
            blocks.push({ type: 'heading', text: line.replace(/^#{1,4}\s/, '') });
            continue;
        }
        if (line.startsWith('- ')) {
            blocks.push({ type: 'list', text: line.slice(2) });
            continue;
        }
        blocks.push({ type: 'para', text: line });
    }
    return blocks;
}

window._renderMaterialPage = function() {
    const body = document.getElementById('material-modal-body');
    const idx = _materialPageIdx;
    const page = _materialPages[idx];
    if (!page) return;
    body.innerHTML = page.map(b => {
        if (b.type === 'video') return `<div style="position:relative;padding-bottom:56.25%;height:0;overflow:hidden;border-radius:12px;border:var(--border);margin-bottom:16px;"><iframe src="${escapeHtml(b.url)}" style="position:absolute;top:0;left:0;width:100%;height:100%;" frameborder="0" allowfullscreen></iframe></div>`;
        if (b.type === 'image') return `<img src="${escapeHtml(b.url)}" alt="Ilustrasi materi" style="width:100%;border-radius:12px;border:var(--border);margin-bottom:16px;">`;
        if (b.type === 'heading') return `<h4 style="margin:8px 0 12px;">${escapeHtml(b.text)}</h4>`;
        if (b.type === 'list') return `<p style="margin-bottom:8px;padding-left:20px;">&bull; ${escapeHtml(b.text)}</p>`;
        return `<p style="margin-bottom:16px;line-height:1.8;">${escapeHtml(b.text)}</p>`;
    }).join('');
    document.getElementById('material-page-ind').textContent = `${idx + 1}/${_materialPages.length}`;
    document.getElementById('material-prev-btn').disabled = idx <= 0;
    document.getElementById('material-next-btn').disabled = idx >= _materialPages.length - 1;
    body.scrollTop = 0;
};

window._materialPage = function(delta) {
    const next = _materialPageIdx + delta;
    if (next < 0 || next >= _materialPages.length) return;
    _materialPageIdx = next;
    _renderMaterialPage();
};

window._openMaterial = function(id) {
    const modal = document.getElementById('material-modal');
    const body = document.getElementById('material-modal-body');
    if (!modal) { alert('Buka materi ID: ' + id); return; }
    _materialId = id;
    modal.style.display = 'flex';
    document.getElementById('material-modal-title').textContent = 'Memuat materi...';
    document.getElementById('material-modal-meta').innerHTML = '';
    document.getElementById('material-done-btn').textContent = 'Tandai Selesai';
    body.innerHTML = '<p style="opacity:0.7;">Memuat konten materi...</p>';
    api.getMaterial(id).then(async m => {
        document.getElementById('material-modal-title').textContent = m.title;
        document.getElementById('material-modal-meta').innerHTML = `
            <span class="material-badge badge-black">${m.education_level}</span>
            <span class="material-badge badge-white">${m.subject}</span>
            <span class="material-badge badge-blue">${m.difficulty || 'pemula'}</span>`;
        const content = m.content || m.summary || 'Konten materi belum tersedia.';
        const blocks = _parseMaterialBlocks(content);
        const pagesPer = 3;
        _materialPages = [];
        for (let i = 0; i < blocks.length; i += pagesPer) _materialPages.push(blocks.slice(i, i + pagesPer));
        _materialPageIdx = 0;
        _renderMaterialPage();
        try { await api.startProgress(m.id); } catch (e) {}
    }).catch(e => {
        body.innerHTML = `<p style="color:var(--pink);">Gagal memuat materi: ${e.message}</p>`;
    });
};

document.getElementById('material-done-btn').addEventListener('click', async () => {
    if (!_materialId) return;
    const btn = document.getElementById('material-done-btn');
    btn.textContent = 'Menyimpan...';
    btn.disabled = true;
    try {
        await api.updateProgress(_materialId, { completed: true });
        btn.textContent = 'Selesai ✓';
        loadProgress();
        loadDashboard();
    } catch (e) {
        btn.textContent = 'Gagal, coba lagi';
        btn.disabled = false;
    }
});

function escapeHtml(s) {
    return String(s)
        .replace(/&/g, '&amp;').replace(/</g, '&lt;').replace(/>/g, '&gt;')
        .replace(/"/g, '&quot;').replace(/'/g, '&#39;');
}

function closeMaterialModal() {
    const modal = document.getElementById('material-modal');
    if (modal) modal.style.display = 'none';
}
window._closeMaterialModal = closeMaterialModal;

let _levelFilter = 'all';
let _subjectFilter = 'all';

function applyMaterialFilters() {
    if (!materialsCache) return;
    const q = (document.getElementById('search-materials').value || '').toLowerCase();
    let items = materialsCache.filter(m => {
        const lev = (m.education_level || '').toUpperCase();
        const matchLevel = _levelFilter === 'all'
            || (_levelFilter.includes('-') ? lev === _levelFilter : lev.startsWith(_levelFilter));
        const hay = `${m.subject || ''} ${m.description || ''} ${m.title || ''} ${m.keywords || ''}`.toLowerCase();
        const matchSubject = _subjectFilter === 'all' || hay.includes(_subjectFilter.toLowerCase());
        const matchSearch = !q || (m.title?.toLowerCase().includes(q) || (m.description || m.summary || '')?.toLowerCase().includes(q));
        return matchLevel && matchSubject && matchSearch;
    });
    renderMaterials(items);
}

// Filter + Search
document.getElementById('search-materials').addEventListener('input', applyMaterialFilters);

document.getElementById('material-pills').addEventListener('click', e => {
    if (!e.target.classList.contains('pill')) return;
    document.querySelectorAll('#material-pills .pill').forEach(p => p.classList.remove('active'));
    e.target.classList.add('active');
    _levelFilter = e.target.dataset.filter;
    applyMaterialFilters();
});

document.getElementById('subject-pills').addEventListener('click', e => {
    if (!e.target.classList.contains('pill')) return;
    document.querySelectorAll('#subject-pills .pill').forEach(p => p.classList.remove('active'));
    e.target.classList.add('active');
    _subjectFilter = e.target.dataset.filter;
    applyMaterialFilters();
});

// ─── LATIHAN ───
async function loadLatihan() {
    const container = document.getElementById('latihan-container');
    container.innerHTML = '<div class="loading-placeholder">Mempersiapkan latihan...</div>';

    try {
        const resp = await api.getQuestions({ education_level: api.user?.education_level || 'SD' });
        const questions = resp.questions || [];
        if (!questions.length) {
            container.innerHTML = '<div class="empty-state">Belum ada soal latihan tersedia.</div>';
            return;
        }
        practiceState.sessionId = resp.session_id;
        renderPractice(questions, true);
    } catch(e) {
        container.innerHTML = `<div class="card" style="text-align:center;padding:40px;">${e.message}</div>`;
    }
}

let practiceState = { questions: [], currentIdx: 0, answers: [], sessionId: null, started: false };

function renderPractice(questions, first = false) {
    if (first) practiceState = { questions, currentIdx: 0, answers: [], sessionId: practiceState.sessionId, started: true };
    const container = document.getElementById('latihan-container');
    const q = questions[practiceState.currentIdx];

    container.innerHTML = `<div class="card" style="margin-bottom:24px;">
        <h3 style="margin-bottom:16px;">Soal ${practiceState.currentIdx + 1} dari ${questions.length}</h3>
         <p style="font-size:18px;font-weight:600;margin-bottom:24px;">${q.question_text || q.question || q.text || q.title}</p>
        <div id="practice-options"></div>
        <div id="practice-feedback" style="margin-top:16px;"></div>
        <div style="display:flex;gap:8px;margin-top:24px;">
            <button class="btn btn-black" id="practice-next" disabled>Lanjut</button>
            <span style="margin-left:auto;font-weight:600;align-self:center;" id="practice-counter">1/${questions.length}</span>
        </div>
    </div>`;

    const options = Array.isArray(q.options) ? q.options : Object.values(q.options || {});
    const optsEl = document.getElementById('practice-options');
    if (q.question_type === 'true_false') {
        optsEl.innerHTML = ['true', 'false'].map((opt, i) => `<div class="option-btn" data-idx="${i}" data-answer="${opt}">${opt === 'true' ? 'Benar' : 'Salah'}</div>`).join('');
    } else if (q.question_type === 'short_answer') {
        optsEl.innerHTML = '<input type="text" id="practice-answer-input" placeholder="Tulis jawaban kamu..." style="width:100%;padding:14px 16px;border:2px solid var(--black);border-radius:8px;font-family:inherit;font-size:15px;">';
    } else if (q.question_type === 'drag_word') {
        renderDragWord(optsEl, q);
    } else {
        optsEl.innerHTML = options.map((opt, i) => `<div class="option-btn" data-idx="${i}">${opt}</div>`).join('');
    }

    const submitAnswer = (value) => {
        practiceState.answers.push({ question_id: q.id, answer: value });
        document.getElementById('practice-next').disabled = false;
    };

    if (q.question_type === 'drag_word') {
        setupDragWord(optsEl, q, submitAnswer);
    }

    // Multiple choice: submit the letter key (A/B/C/D), not the option text.
    const mcKeys = Array.isArray(q.options)
        ? options.map((_, i) => String.fromCharCode(65 + i))
        : Object.keys(q.options || {});

    optsEl.querySelectorAll('.option-btn').forEach(btn => {
        btn.addEventListener('click', () => {
            if (btn.classList.contains('selected')) return;
            optsEl.querySelectorAll('.option-btn').forEach(b => b.classList.remove('selected'));
            btn.classList.add('selected');
            const value = btn.dataset.answer
                || (q.question_type === 'multiple_choice' ? mcKeys[parseInt(btn.dataset.idx)] : options[parseInt(btn.dataset.idx)]);
            submitAnswer(value);
        });
    });

    const inputEl = document.getElementById('practice-answer-input');
    if (inputEl) {
        inputEl.addEventListener('keypress', e => { if (e.key === 'Enter') submitAnswer(inputEl.value.trim()); });
    }

    document.getElementById('practice-next').addEventListener('click', () => {
        practiceState.currentIdx++;
        if (practiceState.currentIdx >= practiceState.questions.length) {
            api.submitPractice(practiceState.sessionId, practiceState.answers).then(result => {
                const wrong = (result.answers || []).filter(a => !a.is_correct);
                const wrongHtml = wrong.length
                    ? `<div style="text-align:left;margin-top:24px;border-top:2px solid var(--black);padding-top:20px;">
                        <h3 style="margin-bottom:16px;">Pembahasan Jawaban yang Salah (${wrong.length})</h3>
                        ${wrong.map(a => {
                            const num = (result.answers || []).indexOf(a) + 1;
                            const q = (practiceState.questions || []).find(x => x.id === a.question_id);
                            const answerText = (key) => formatAnswerText(q, key);
                            const explHtml = renderExplanation(a.explanation);
                            return `
                            <div style="border:2px solid var(--black);border-radius:12px;padding:16px;margin-bottom:16px;background:var(--white);box-shadow:var(--shadow-sm);">
                                <p style="font-size:12px;font-weight:800;letter-spacing:1px;color:var(--pink);margin-bottom:6px;">SOAL ${num}</p>
                                <p style="font-weight:700;margin-bottom:10px;">${escapeHtml(a.question_text)}</p>
                                <p style="font-size:14px;margin-bottom:6px;">Jawabanmu: <span style="font-weight:700;color:var(--pink);text-decoration:line-through;">${escapeHtml(answerText(a.user_answer))}</span></p>
                                <p style="font-size:14px;margin-bottom:8px;">Jawaban benar: <span style="font-weight:700;color:var(--blue);">${escapeHtml(answerText(a.correct_answer))}</span></p>
                                ${explHtml}
                                <div data-video-slot data-qid="${a.question_id}" data-topic="${escapeHtml(a.question_text)}" style="margin-top:12px;"></div>
                            </div>`;
                        }).join('')}
                    </div>`
                    : `<p style="margin-top:24px;font-weight:700;color:var(--blue);">Semua jawaban benar! Kerja bagus! &#127881;</p>`;
                container.innerHTML = `<div class="card" style="padding:32px 24px;">
                    <div style="text-align:center;">
                        <h2 style="color:var(--blue);margin-bottom:8px;">Latihan Selesai!</h2>
                        <p style="margin-bottom:8px;">Kamu menjawab ${practiceState.answers.length} dari ${practiceState.questions.length} soal.</p>
                        <div style="display:inline-block;background:var(--black);color:var(--white);padding:16px 32px;border-radius:12px;margin:12px 0;">
                            <span style="font-size:36px;font-weight:800;">${result.total_score}</span><span style="opacity:0.7;">/${result.max_score}</span>
                            <span style="margin-left:12px;font-size:20px;font-weight:700;color:var(--pink);">(${result.percentage}%)</span>
                        </div>
                        <button class="btn btn-pink" onclick="window._restartPractice()">Ulangi</button>
                    </div>
                    ${wrongHtml}
                </div>`;
                loadPembahasanVideos();
            }).catch(err => {
                container.innerHTML = `<div class="card" style="text-align:center;padding:60px;">
                    <h2 style="color:var(--blue);margin-bottom:16px;">Latihan Selesai!</h2>
                    <p style="margin-bottom:24px;">Kamu menjawab ${practiceState.answers.length} dari ${practiceState.questions.length} soal.</p>
                    <p style="color:var(--pink);margin-bottom:16px;">${escapeHtml(err.message)}</p>
                    <button class="btn btn-pink" onclick="window._restartPractice()">Ulangi</button>
                </div>`;
            });
            return;
        }
         renderPractice(questions);
    });
}

window._restartPractice = function() { loadLatihan(); };

// Ubah kunci jawaban (huruf/true/false/kata) menjadi teks yang bisa dibaca.
function formatAnswerText(q, answer) {
    if (answer === null || answer === undefined) return '';
    const s = String(answer).trim();
    if (!s) return '';
    if (q && q.question_type === 'multiple_choice' && q.options && !Array.isArray(q.options)) {
        const key = s.toUpperCase();
        if (q.options[key]) return `${key}. ${q.options[key]}`;
        const lower = s.toLowerCase();
        const found = Object.keys(q.options).find(k => String(q.options[k]).trim().toLowerCase() === lower);
        if (found) return `${found}. ${q.options[found]}`;
    }
    if (q && q.question_type === 'true_false') {
        if (s.toLowerCase() === 'true') return 'Benar';
        if (s.toLowerCase() === 'false') return 'Salah';
    }
    if (q && q.question_type === 'drag_word') {
        return s.split('|').map(w => w.trim()).filter(Boolean).join(' → ');
    }
    return answer;
}

// Render penjelasan: escape HTML + embed video YouTube bila ada link.
function renderExplanation(text) {
    if (!text) return '';
    let html = escapeHtml(text);
    html = html.replace(/https:\/\/(?:www\.|m\.)?youtube\.com\/watch\?v=([A-Za-z0-9_-]{6,20})/g,
        '<iframe width="100%" height="220" src="https://www.youtube.com/embed/$1" frameborder="0" allowfullscreen style="border-radius:12px;border:2px solid var(--black);margin-top:12px;"></iframe>');
    html = html.replace(/https:\/\/youtu\.be\/([A-Za-z0-9_-]{6,20})/g,
        '<iframe width="100%" height="220" src="https://www.youtube.com/embed/$1" frameborder="0" allowfullscreen style="border-radius:12px;border:2px solid var(--black);margin-top:12px;"></iframe>');
    return `<p style="font-size:14px;opacity:0.9;line-height:1.7;white-space:pre-wrap;">${html}</p>`;
}

// Muat video YouTube yang relevan untuk setiap soal yang salah (diambil AI/search, bahasa Indonesia).
async function loadPembahasanVideos() {
    const slots = [...document.querySelectorAll('[data-video-slot]')];
    for (const slot of slots) {
        const topic = slot.dataset.topic || '';
        slot.innerHTML = '<p style="font-size:13px;font-weight:600;opacity:0.6;margin-bottom:8px;">&#128249; Mencari video penjelasan...</p>';
        try {
            const res = await api.searchYouTube(topic, api.user?.education_level || 'SD');
            const items = (res && res.items) || [];
            const first = items[0];
            if (!first) throw new Error('no video');
            slot.innerHTML = `
                <p style="font-size:13px;font-weight:700;margin-bottom:8px;">&#128249; Video Penjelasan</p>
                <iframe width="100%" height="220" src="${escapeHtml(first.embed_url)}" frameborder="0"
                    allowfullscreen style="border-radius:12px;border:2px solid var(--black);"></iframe>
                <p style="font-size:13px;margin-top:6px;"><a href="${escapeHtml(first.url)}" target="_blank" rel="noopener" style="color:var(--blue);font-weight:700;">${escapeHtml(first.title)}</a> <span style="opacity:0.6;">&middot; ${escapeHtml(first.channel)}</span></p>`;
        } catch(e) {
            slot.innerHTML = '';
        }
    }
}

// Drag & drop "tarik kata": susun potongan kata/kode ke urutan benar.
function shuffleArray(arr) {
    const a = arr.slice();
    for (let i = a.length - 1; i > 0; i--) {
        const j = Math.floor(Math.random() * (i + 1));
        [a[i], a[j]] = [a[j], a[i]];
    }
    return a;
}

function renderDragWord(container, q) {
    const words = (q.options && q.options.words) || [];
    const slots = words.map((w, i) => `<div class="drag-slot" data-i="${i}"></div>`).join('');
    const bank = shuffleArray(words).map((w, i) => `<div class="drag-chip" draggable="true" data-word="${escapeHtml(w)}">${escapeHtml(w)}</div>`).join('');
    container.innerHTML = `
        <p style="font-size:13px;font-weight:600;margin-bottom:12px;opacity:0.7;">Susun potongan berikut ke urutan yang benar (tarik atau klik).</p>
        <div class="drag-slots">${slots}</div>
        <div class="drag-bank">${bank}</div>`;
}

function setupDragWord(container, q, submitAnswer) {
    const slotsEl = container.querySelector('.drag-slots');
    const bankEl = container.querySelector('.drag-bank');
    const slotEls = () => [...slotsEl.querySelectorAll('.drag-slot')];
    const allFilled = () => slotEls().every(s => s.textContent);
    const chipEls = () => [...bankEl.querySelectorAll('.drag-chip')];

    const moveChipToSlot = (chip) => {
        const empty = slotEls().find(s => !s.textContent);
        if (!empty) return;
        empty.textContent = chip.dataset.word;
        empty.classList.add('filled');
        chip.remove();
        if (allFilled()) submit();
    };
    const returnToBank = (slot) => {
        const word = slot.textContent;
        slot.textContent = '';
        slot.classList.remove('filled');
        const chip = document.createElement('div');
        chip.className = 'drag-chip';
        chip.draggable = true;
        chip.dataset.word = word;
        chip.textContent = word;
        chip.addEventListener('click', () => moveChipToSlot(chip));
        chip.addEventListener('dragstart', e => { e.dataTransfer.setData('text/plain', word); chip.classList.add('dragging'); });
        chip.addEventListener('dragend', () => chip.classList.remove('dragging'));
        bankEl.appendChild(chip);
    };
    const submit = () => {
        if (!allFilled()) return;
        const ans = slotEls().map(s => s.textContent).join('|');
        submitAnswer(ans);
        slotEls().forEach(s => s.classList.add('locked'));
    };

    chipEls().forEach(chip => {
        chip.addEventListener('click', () => moveChipToSlot(chip));
        chip.addEventListener('dragstart', e => { e.dataTransfer.setData('text/plain', chip.dataset.word); chip.classList.add('dragging'); });
        chip.addEventListener('dragend', () => chip.classList.remove('dragging'));
    });
    slotEls().forEach(slot => {
        slot.addEventListener('dragover', e => e.preventDefault());
        slot.addEventListener('drop', e => {
            e.preventDefault();
            const word = e.dataTransfer.getData('text/plain');
            if (!word || slot.textContent) return;
            const chip = chipEls().find(c => c.dataset.word === word);
            slot.textContent = word;
            slot.classList.add('filled');
            if (chip) chip.remove();
            if (allFilled()) submit();
        });
        slot.addEventListener('click', () => { if (slot.textContent) returnToBank(slot); });
    });
}

// ─── CODING LAB ───
async function loadCodingLab() {
    const select = document.getElementById('coding-exercise-select');
    try {
        const resp = await api.getCodingExercises();
        const exercises = resp.items || resp || [];
        select.innerHTML = '<option value="">Pilih latihan...</option>' +
            exercises.map(e => `<option value="${e.id}">${e.title}</option>`).join('');
        window._codingExercises = exercises;
    } catch(e) {
        select.innerHTML = '<option value="">Gagal memuat...</option>';
    }
}

document.getElementById('coding-exercise-select').addEventListener('change', function() {
    const ex = (window._codingExercises || []).find(e => e.id == this.value);
    if (!ex) {
        document.getElementById('coding-question').innerHTML = '<p>Pilih latihan coding untuk memulai.</p>';
        document.getElementById('coding-editor').value = '';
        return;
    }
    document.getElementById('coding-question').innerHTML = `<p style="font-size:16px;font-weight:600;margin-bottom:12px;">${ex.description || ex.title}</p>
        ${ex.test_cases ? `<p style="font-size:13px;opacity:0.7;">Test cases: ${ex.test_cases}</p>` : ''}`;
    document.getElementById('coding-editor').value = ex.starter_code || '# Tulis kode di sini\n';
});

document.getElementById('coding-run').addEventListener('click', async () => {
    const outEl = document.getElementById('coding-output');
    const code = document.getElementById('coding-editor').value;
    const exerciseId = document.getElementById('coding-exercise-select').value;
    outEl.innerHTML = '<p style="opacity:0.5;">Menjalankan...</p>';

    try {
        const result = await api.runCoding(exerciseId || undefined, code);
        const output = result.output || result.stdout || result.error_message || '(tidak ada output)';
        outEl.innerHTML = `<p style="color:var(--blue);font-weight:600;">Output:</p><pre style="margin-top:8px;">${escapeHtml(output)}</pre>`;
        if (result.error_message) outEl.innerHTML += `<pre style="color:var(--pink);margin-top:8px;">${escapeHtml(result.error_message)}</pre>`;
        if (result.analysis) {
            document.getElementById('coding-analysis').style.display = 'block';
            document.getElementById('coding-analysis-content').textContent = result.analysis;
        }
    } catch(e) {
        outEl.innerHTML = `<p style="color:var(--pink);">Error: ${escapeHtml(e.message)}</p>`;
    }
});

document.getElementById('coding-submit').addEventListener('click', async () => {
    const code = document.getElementById('coding-editor').value;
    const exerciseId = document.getElementById('coding-exercise-select').value;
    if (!exerciseId) { alert('Pilih latihan terlebih dahulu'); return; }
    try {
        const result = await api.submitCoding(exerciseId, code);
        document.getElementById('coding-output').innerHTML = `<p style="color:var(--blue);font-weight:600;">${result.status || 'Submitted'}</p><p>Score: ${result.score || '--'}</p>`;
        if (result.analysis) {
            document.getElementById('coding-analysis').style.display = 'block';
            document.getElementById('coding-analysis-content').textContent = result.analysis;
        }
    } catch(e) {
        document.getElementById('coding-output').innerHTML = `<p style="color:var(--pink);">Error: ${e.message}</p>`;
    }
});

// ─── AI TUTOR ───
function renderTutorText(text) {
    return escapeHtml(text || '').replace(/\n/g, '<br>');
}

async function loadTutor() {
    const level = api.user?.education_level || 'SD';
    if (tutorConvId && tutorConvLevel === level) return;
    try {
        const result = await api.createConversation(level, 'informatika');
        tutorConvId = result.conversation_id;
        tutorConvLevel = level;
        const welcomeMsg = result.content || "Halo! Aku NARA Tutor. Siap membantu kamu belajar KKA!";
        document.getElementById('tutor-welcome').innerHTML = renderTutorText(welcomeMsg);
    } catch(e) {
        document.getElementById('tutor-welcome').textContent = 'Halo! Aku NARA Tutor. (Server offline — menggunakan mode lokal)';
    }
}

document.getElementById('tutor-send').addEventListener('click', sendTutorMsg);
document.getElementById('tutor-input').addEventListener('keypress', e => { if (e.key === 'Enter') sendTutorMsg(); });

async function sendTutorMsg() {
    const input = document.getElementById('tutor-input');
    const text = input.value.trim();
    if (!text) return;

    const msgsEl = document.getElementById('tutor-messages');
    msgsEl.insertAdjacentHTML('beforeend', `<div class="message user">${escapeHtml(text)}</div>`);
    input.value = '';

    if (!tutorConvId) {
        msgsEl.insertAdjacentHTML('beforeend', '<div class="message nara"><div class="spinner"></div></div>');
        try {
            const result = await api.createConversation(api.user?.education_level || 'SD', 'informatika');
            tutorConvId = result.conversation_id;
            tutorConvLevel = api.user?.education_level || 'SD';
            msgsEl.lastElementChild.remove();
            msgsEl.insertAdjacentHTML('beforeend', `<div class="message nara">${renderTutorText(result.content)}</div>`);
        } catch(e) {
            msgsEl.lastElementChild.remove();
            msgsEl.insertAdjacentHTML('beforeend', `<div class="message nara">Maaf, server AI sedang offline.</div>`);
            return;
        }
    }

    msgsEl.insertAdjacentHTML('beforeend', '<div class="message nara"><div class="spinner"></div></div>');
    try {
        const result = await api.sendMessage(tutorConvId, text);
        msgsEl.lastElementChild.remove();
        msgsEl.insertAdjacentHTML('beforeend', `<div class="message nara">${renderTutorText(result.content)}</div>`);
    } catch(e) {
        msgsEl.lastElementChild.remove();
        msgsEl.insertAdjacentHTML('beforeend', `<div class="message nara">Maaf, terjadi gangguan AI. Coba lagi nanti.</div>`);
    }
    msgsEl.scrollTop = msgsEl.scrollHeight;
}

document.getElementById('tutor-prompts').addEventListener('click', e => {
    if (!e.target.classList.contains('prompt-pill')) return;
    document.getElementById('tutor-input').value = e.target.dataset.prompt;
    sendTutorMsg();
});

// ─── PROGRESS ───
async function loadProgress() {
    try {
        const p = await api.getProgress();
        const pct = p.total_materials ? (p.completed / p.total_materials) * 100 : 0;
        document.getElementById('prog-overall-pct').textContent = `${Math.round(pct)}%`;
        document.getElementById('prog-overall-sub').textContent = `${p.completed || 0} materi selesai`;
        document.getElementById('prog-streak').textContent = p.streak || 0;

        // Subjects
        const subjects = p.subject_progress || p.subjects || {};
        const subEl = document.getElementById('prog-subjects');
        const colors = ['var(--blue)', 'var(--pink)', 'var(--black)'];
        subEl.innerHTML = Object.entries(subjects).map(([name, val], i) => {
            const pct = val?.total ? (val.completed / val.total) * 100 : 0;
            return `<div class="stat-row">
                <div class="stat-header"><span>${name}</span><span>${Math.round(pct)}%</span></div>
                <div class="stat-bar"><div class="stat-fill" style="width:${pct}%;background:${colors[i % colors.length]};"></div></div>
            </div>`;
        }).join('') || '<p>Belum ada data mata pelajaran.</p>';
    } catch(e) {
        document.getElementById('prog-overall-pct').textContent = '--%';
    }
}

// ─── DEVICE ───
async function loadDevice() {
    try {
        const deviceResponse = await api.getDevices();
        const devices = deviceResponse?.items || deviceResponse || [];
        if (devices.length > 0) {
            const d = devices[0];
            document.getElementById('device-name-display').textContent = d.name;
            document.getElementById('device-status-text').textContent = d.status || 'Offline';
            document.getElementById('device-mode-text').textContent = d.mode || '--';
        }
    } catch(e) {}
}

document.getElementById('pair-btn').addEventListener('click', async () => {
    const code = document.getElementById('pair-code').value;
    const resEl = document.getElementById('pair-result');
    if (!code) { resEl.textContent = 'Masukkan kode pairing'; return; }
    try {
        const deviceResponse = await api.getDevices();
        const devices = deviceResponse?.items || deviceResponse || [];
        const d = devices[0];
        if (!d) throw new Error('Daftarkan device di server terlebih dahulu');
        await api.pairDevice(d.id, code);
        resEl.innerHTML = '<span style="color:var(--blue);">Pairing berhasil!</span>';
        loadDevice();
    } catch(e) {
        resEl.innerHTML = `<span style="color:var(--pink);">Gagal: ${e.message}</span>`;
    }
});

document.getElementById('device-sync-btn').addEventListener('click', syncDevice);
document.getElementById('dash-sync-btn').addEventListener('click', syncDevice);

async function syncDevice() {
    try {
        const deviceResponse = await api.getDevices();
        const devices = deviceResponse?.items || deviceResponse || [];
        if (devices.length > 0) {
            const d = devices[0];
            await api.sendDeviceCommand(d.id, 'get_status');
        }
        alert('Sync berhasil');
    } catch(e) { alert('Sync gagal: ' + e.message); }
}

// ─── PROFILE ───
async function loadProfile() {
    try {
        const p = await api.getProfile();
        document.getElementById('profile-name').textContent = p.name || p.full_name || 'User';
        document.getElementById('profile-email').textContent = p.email;
        document.getElementById('profile-avatar').textContent = (p.name || p.full_name || 'U')[0].toUpperCase();
        document.getElementById('profile-details').innerHTML = `
            <div class="profile-detail-row"><span>Nama</span><strong>${p.name || p.full_name}</strong></div>
            <div class="profile-detail-row"><span>Email</span><strong>${p.email}</strong></div>
            <div class="profile-detail-row"><span>Jenjang</span><strong>${p.education_level || '--'}</strong></div>
        `;
    } catch(e) {}
}

document.getElementById('profile-edit-btn').addEventListener('click', () => {
    const sel = document.getElementById('level-select');
    const cur = api.user?.education_level || '';
    if (cur) sel.value = cur;
    document.getElementById('level-result').textContent = '';
    document.getElementById('level-modal').style.display = 'flex';
});

document.getElementById('level-save-btn').addEventListener('click', async () => {
    const sel = document.getElementById('level-select');
    const resEl = document.getElementById('level-result');
    if (!sel.value) { resEl.innerHTML = '<span style="color:var(--pink);">Pilih jenjang terlebih dahulu.</span>'; return; }
    try {
        const user = await api.updateProfile({ education_level: sel.value });
        api.user = user;
        resEl.innerHTML = '<span style="color:var(--blue);">Jenjang berhasil diubah!</span>';
        loadProfile();
        const dashLevel = document.getElementById('dash-level');
        if (dashLevel) dashLevel.textContent = `Jenjang: ${user.education_level || '--'}`;
        setTimeout(() => { document.getElementById('level-modal').style.display = 'none'; }, 800);
    } catch (e) {
        resEl.innerHTML = `<span style="color:var(--pink);">Gagal: ${e.message}</span>`;
    }
});

// ─── START ───
init();

})();
