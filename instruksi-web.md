# PROMPT — BUILD COMPLETE NARA ECOSYSTEM

I already have the frontend HTML design for a project called:

# NARA

(Nalar, Algoritma, Rekayasa & Artificial Intelligence)

NARA is an educational ecosystem for:

**KKA (Koding dan Kecerdasan Artifisial)**

The system consists of:

1. Website
2. Server / Backend
3. Database
4. AI Services
5. ESP32-S3 IoT Device

Please design the complete system architecture, folder structure, database schema, APIs, synchronization system, and IoT communication flow.

The goal is to build a real production-ready educational platform.

---

# 1. TECHNOLOGY STACK

Recommend and implement a modern stack.

Example:

Frontend:

* HTML
* CSS
* JavaScript
* TailwindCSS

Backend:

* Node.js
* Express.js

Database:

* PostgreSQL

Cache:

* Redis

Real-time:

* WebSocket

Container:

* Docker

IoT Communication:

* MQTT

Authentication:

* JWT

AI:

* OpenAI API / Local AI

Storage:

* Local storage / MinIO

Deployment:

* Docker Compose

Explain why each technology is used.

---

# 2. WEBSITE PAGES

Design all pages required.

Example:

Public:

* Landing Page
* About NARA
* Features
* Documentation

Authentication:

* Login
* Register
* Forgot Password

User:

* Dashboard
* Belajar
* Detail Materi
* Reader Materi
* Latihan
* Hasil Latihan
* AI Tutor
* Coding Lab
* Progress
* Profile
* Device Management
* Device Pairing
* Notification
* Settings

Admin:

* Dashboard Admin
* User Management
* Material Management
* Question Management
* AI Management
* Device Management
* Analytics

Teacher (Optional):

* Student Monitoring
* Material Upload
* Question Creation

Explain the purpose of each page.

---

# 3. DATABASE DESIGN

Create a complete database schema.

Tables:

Users

* id
* name
* email
* password
* role
* education_level
* grade
* created_at

Devices

* id
* user_id
* device_name
* firmware_version
* status
* last_online

Materials

* id
* title
* category
* level
* content
* duration

Questions

* id
* material_id
* type
* difficulty
* answer

Practice Results

* id
* user_id
* score

Coding Projects

* id
* user_id
* code
* language

AI Conversations

* id
* user_id
* message

Notifications

* id
* user_id
* title

Device Logs

* id
* device_id
* event

Create ERD relationships.

Explain One-to-Many and Many-to-Many relationships.

---

# 4. SERVER ARCHITECTURE

Create folder structure.

Example:

server/

* src/

  * api/
  * routes/
  * controllers/
  * services/
  * middleware/
  * database/
  * websocket/
  * mqtt/
  * ai/
  * materials/
  * coding/
  * auth/
  * notifications/

Explain the purpose of every folder.

---

# 5. API DESIGN

Create REST API endpoints.

Examples:

Auth:

POST /api/login
POST /api/register

Materials:

GET /api/materials
GET /api/materials/:id

Practice:

GET /api/questions
POST /api/submit-answer

Coding Lab:

POST /api/code/run
POST /api/code/analyze

AI:

POST /api/ai/chat

Device:

POST /api/device/pair
POST /api/device/sync

Progress:

GET /api/progress

Admin:

POST /api/materials/create

Explain request and response examples.

---

# 6. IOT CONNECTION

Hardware:

* ESP32-S3
* ILI9341
* INMP441
* MAX98357
* 3 Buttons

Explain:

How ESP32 connects to server.

Recommend:

MQTT

Example:

ESP32
↓
WiFi
↓
MQTT Broker
↓
Server
↓
Database

Topics:

nara/device/device001/status

nara/device/device001/material

nara/device/device001/question

nara/device/device001/audio

nara/device/device001/mode

nara/device/device001/progress

Explain:

Publish

Subscribe

QoS

Retain

Last Will.

---

# 7. DEVICE PAIRING

Design device pairing.

Example:

Website generates:

PAIR-93821

User enters code on NARA.

Server:

Website
↓
Server
↓
ESP32
↓
Linked

Explain secure pairing.

---

# 8. REAL-TIME SYSTEM

Implement:

WebSocket

Example:

Student opens website.

NARA changes mode.

Website updates instantly.

Example:

ESP32
↓
MQTT
↓
Server
↓
WebSocket
↓
Browser

---

# 9. LEARNING FLOW

Example:

User
↓
Website
↓
Open Material
↓
Server
↓
Database
↓
Website

Open on NARA
↓
Server
↓
MQTT
↓
ESP32

---

# 10. PRACTICE FLOW

User
↓
Website
↓
Question
↓
Answer
↓
Server
↓
AI Evaluation
↓
Database
↓
Progress

---

# 11. CODING LAB FLOW

User
↓
Write Code
↓
Server
↓
Sandbox
↓
AI Analysis
↓
Result
↓
Website

Optional:

Ask NARA
↓
Server
↓
ESP32 Speaker

---

# 12. SERVER DEPLOYMENT

Docker Compose:

Services:

* frontend
* backend
* postgres
* redis
* mqtt
* nginx

Explain docker-compose structure.

---

# 13. SECURITY

Implement:

* JWT
* Password hashing
* HTTPS
* Rate limit
* Device authentication
* API key
* MQTT authentication

---

# 14. RECOMMENDATION SYSTEM

Recommend materials based on:

* grade
* mistakes
* coding activity
* practice score

---

# 15. FINAL OUTPUT

Generate:

* complete architecture
* folder structure
* database ERD
* API list
* MQTT topics
* Docker structure
* WebSocket structure
* deployment plan
* future scalability

This system should be suitable for:

SD 5–6
SMP 7–9
SMA/SMK 10–12

and should feel like a professional Indonesian educational platform.


# 16. CONTOH CODING DARI HALAMAN

<!DOCTYPE html>
<html lang="id">
<head>
    <meta charset="UTF-8">
    <meta name="viewport" content="width=device-width, initial-scale=1.0">
    <title>NARA - Koding dan Kecerdasan Artifisial</title>
    <link rel="preconnect" href="https://fonts.googleapis.com">
    <link rel="preconnect" href="https://fonts.gstatic.com" crossorigin>
    <link href="https://fonts.googleapis.com/css2?family=Plus+Jakarta+Sans:wght@400;500;600;700;800&family=JetBrains+Mono:wght@400;500;700&display=swap" rel="stylesheet">
    <style>
        /* --- DESIGN SYSTEM & RESET --- */
        :root {
            --blue: #4D7CFE;
            --pink: #FF6B9D;
            --black: #111111;
            --white: #FFFFFF;
            --border: 2px solid var(--black);
            --border-light: 1px solid rgba(17, 17, 17, 0.1);
            --shadow: 4px 4px 0px var(--black);
            --shadow-sm: 2px 2px 0px var(--black);
        }

        * {
            box-sizing: border-box;
            margin: 0;
            padding: 0;
        }

        body {
            font-family: 'Plus Jakarta Sans', sans-serif;
            background-color: var(--white);
            color: var(--black);
            line-height: 1.5;
            -webkit-font-smoothing: antialiased;
        }

        /* --- LAYOUT --- */
        .app-container {
            display: flex;
            min-height: 100vh;
        }

        .sidebar {
            width: 260px;
            background: var(--white);
            border-right: var(--border);
            padding: 24px 16px;
            display: flex;
            flex-direction: column;
            position: fixed;
            height: 100vh;
            z-index: 100;
        }

        .main-content {
            margin-left: 260px;
            flex: 1;
            padding: 32px 40px;
            padding-bottom: 100px; /* Space for mobile nav */
        }

        /* --- TYPOGRAPHY --- */
        h1, h2, h3, h4 {
            font-weight: 800;
            line-height: 1.2;
        }
        
        .logo {
            font-size: 28px;
            font-weight: 800;
            letter-spacing: -1px;
            display: flex;
            align-items: center;
            gap: 8px;
            padding: 0 12px 24px;
            border-bottom: var(--border-light);
            margin-bottom: 24px;
        }
        
        .logo-dot {
            width: 12px;
            height: 12px;
            background: var(--pink);
            border-radius: 50%;
            border: 2px solid var(--black);
        }

        /* --- NAVIGATION --- */
        .nav-section {
            margin-bottom: 24px;
        }

        .nav-title {
            font-size: 11px;
            text-transform: uppercase;
            letter-spacing: 1px;
            color: rgba(17, 17, 17, 0.5);
            padding: 0 12px;
            margin-bottom: 8px;
            font-weight: 700;
        }

        .nav-item {
            display: flex;
            align-items: center;
            gap: 12px;
            padding: 12px;
            border-radius: 8px;
            cursor: pointer;
            font-weight: 600;
            margin-bottom: 4px;
            transition: all 0.2s ease;
            border: 2px solid transparent;
        }

        .nav-item:hover {
            background: rgba(77, 124, 254, 0.05);
        }

        .nav-item.active {
            background: var(--blue);
            color: var(--white);
            border: 2px solid var(--black);
            box-shadow: var(--shadow-sm);
        }

        .nav-item.ai-active {
            background: var(--pink);
            color: var(--white);
            border: 2px solid var(--black);
            box-shadow: var(--shadow-sm);
        }

        /* --- BUTTONS --- */
        .btn {
            padding: 12px 24px;
            border-radius: 8px;
            font-weight: 700;
            border: var(--border);
            cursor: pointer;
            transition: all 0.1s ease;
            display: inline-flex;
            align-items: center;
            gap: 8px;
            font-family: inherit;
            font-size: 14px;
        }

        .btn-primary { background: var(--blue); color: var(--white); box-shadow: var(--shadow-sm); }
        .btn-pink { background: var(--pink); color: var(--white); box-shadow: var(--shadow-sm); }
        .btn-black { background: var(--black); color: var(--white); box-shadow: var(--shadow-sm); }
        .btn-white { background: var(--white); color: var(--black); }
        
        .btn-primary:hover, .btn-pink:hover, .btn-black:hover {
            transform: translate(-2px, -2px);
            box-shadow: 4px 4px 0px var(--black);
        }

        .btn:active {
            transform: translate(0, 0);
            box-shadow: none;
        }

        /* --- CARDS --- */
        .card {
            background: var(--white);
            border: var(--border);
            border-radius: 16px;
            padding: 24px;
            box-shadow: var(--shadow);
            transition: all 0.2s ease;
        }

        .card:hover {
            transform: translate(-2px, -2px);
            box-shadow: 6px 6px 0px var(--black);
        }

        /* --- DASHBOARD --- */
        .grid-2 { display: grid; grid-template-columns: 2fr 1fr; gap: 24px; }
        .grid-3 { display: grid; grid-template-columns: repeat(3, 1fr); gap: 24px; }
        .grid-4 { display: grid; grid-template-columns: repeat(4, 1fr); gap: 16px; }

        .header-welcome {
            margin-bottom: 32px;
        }
        
        .header-welcome h1 { font-size: 32px; margin-bottom: 4px; }
        .header-welcome p { color: rgba(17, 17, 17, 0.6); font-weight: 500; }

        .progress-card {
            background: var(--blue);
            color: var(--white);
        }
        .progress-card .progress-bar { background: rgba(255,255,255,0.3); height: 12px; border-radius: 6px; margin: 12px 0; border: 2px solid var(--black); overflow: hidden;}
        .progress-card .progress-fill { background: var(--white); height: 100%; width: 72%; border-right: 2px solid var(--black);}

        .device-card {
            background: var(--black);
            color: var(--white);
            display: flex;
            flex-direction: column;
            justify-content: space-between;
        }

        .status-dot {
            width: 10px; height: 10px; background: var(--blue); border-radius: 50%; display: inline-block; margin-right: 8px;
            border: 1px solid var(--white);
        }

        /* --- BELAJAR --- */
        .pills { display: flex; gap: 12px; margin-bottom: 24px; flex-wrap: wrap; }
        .pill {
            padding: 8px 16px; border: var(--border); border-radius: 20px; font-weight: 600; cursor: pointer; background: var(--white);
        }
        .pill.active { background: var(--black); color: var(--white); }

        .material-grid { display: grid; grid-template-columns: repeat(auto-fill, minmax(300px, 1fr)); gap: 24px; }
        
        .material-badge {
            display: inline-block; padding: 4px 8px; border-radius: 4px; font-size: 11px; font-weight: 700; border: 1px solid var(--black); margin-bottom: 8px;
        }
        .badge-blue { background: var(--blue); color: var(--white); }
        .badge-pink { background: var(--pink); color: var(--white); }
        .badge-white { background: var(--white); color: var(--black); }

        /* --- LATIHAN --- */
        .latihan-container { max-width: 800px; margin: 0 auto; }
        .option-btn {
            display: block; width: 100%; text-align: left; margin-bottom: 12px; padding: 16px; border: var(--border); border-radius: 8px; background: var(--white); cursor: pointer; font-weight: 600; transition: 0.2s;
        }
        .option-btn:hover { background: rgba(77, 124, 254, 0.1); }
        .option-btn.selected { background: var(--blue); color: var(--white); border-color: var(--black); }
        .option-btn.correct { background: var(--blue); color: var(--white); }
        .option-btn.incorrect { background: var(--pink); color: var(--white); }

        /* --- CODING LAB --- */
        .coding-layout { display: grid; grid-template-columns: 1fr 1fr; gap: 24px; height: calc(100vh - 200px); }
        .code-editor {
            background: var(--black); color: var(--white); border-radius: 12px; padding: 20px; font-family: 'JetBrains Mono', monospace; font-size: 14px; overflow: auto; border: var(--border);
        }
        .code-line { display: flex; gap: 16px; }
        .line-num { color: var(--pink); width: 20px; text-align: right; user-select: none;}
        
        .preview-frame {
            background: var(--white); border: var(--border); border-radius: 12px; padding: 20px; overflow: auto;
        }

        .ai-analysis {
            background: var(--pink); color: var(--white); border-radius: 12px; padding: 20px; margin-top: 24px; border: var(--border);
        }

        /* --- AI TUTOR --- */
        .chat-container { display: flex; flex-direction: column; height: calc(100vh - 200px); max-width: 800px; margin: 0 auto; }
        .chat-messages { flex: 1; overflow-y: auto; padding-bottom: 20px; }
        .message { max-width: 70%; padding: 16px; border-radius: 12px; margin-bottom: 16px; border: var(--border); }
        .message.nara { background: var(--pink); color: var(--white); border-bottom-left-radius: 2px; }
        .message.user { background: var(--blue); color: var(--white); margin-left: auto; border-bottom-right-radius: 2px; }
        .chat-input { display: flex; gap: 12px; padding: 16px; border: var(--border); border-radius: 12px; background: var(--white); }
        .chat-input input { flex: 1; border: none; outline: none; font-family: inherit; font-size: 16px; }

        /* --- PROGRESS --- */
        .stat-row { margin-bottom: 16px; }
        .stat-header { display: flex; justify-content: space-between; margin-bottom: 8px; font-weight: 600; }
        .stat-bar { height: 16px; background: var(--white); border: var(--border); border-radius: 8px; overflow: hidden; }
        .stat-fill { height: 100%; border-right: var(--border); }

        /* --- NARA SPEAKING OVERLAY --- */
        .nara-speaking {
            position: fixed; bottom: 24px; right: 24px; background: var(--pink); color: var(--white); padding: 16px 24px; border-radius: 12px; border: var(--border); box-shadow: var(--shadow); display: none; align-items: center; gap: 12px; z-index: 1000;
        }
        .nara-speaking.active { display: flex; }
        .pulse { width: 12px; height: 12px; background: var(--white); border-radius: 50%; animation: pulse 1s infinite; }
        @keyframes pulse { 0% { opacity: 1; transform: scale(1); } 50% { opacity: 0.5; transform: scale(1.5); } 100% { opacity: 1; transform: scale(1); } }

        /* --- MOBILE NAV --- */
        .mobile-nav { display: none; position: fixed; bottom: 0; left: 0; width: 100%; background: var(--white); border-top: var(--border); z-index: 100; padding: 10px; justify-content: space-around; }
        .mobile-nav-item { display: flex; flex-direction: column; align-items: center; gap: 4px; font-size: 12px; font-weight: 700; cursor: pointer; padding: 8px; border-radius: 8px; }
        .mobile-nav-item.active { color: var(--blue); }
        
        /* --- VIEWS --- */
        .view { display: none; }
        .view.active { display: block; animation: fadeIn 0.3s ease; }
        @keyframes fadeIn { from { opacity: 0; transform: translateY(10px); } to { opacity: 1; transform: translateY(0); } }

        /* --- RESPONSIVE --- */
        @media (max-width: 1024px) {
            .grid-2, .grid-3, .grid-4 { grid-template-columns: 1fr; }
            .coding-layout { grid-template-columns: 1fr; height: auto; }
        }

        @media (max-width: 768px) {
            .sidebar { display: none; }
            .main-content { margin-left: 0; padding: 20px; }
            .mobile-nav { display: flex; }
        }
    </style>
</head>
<body>

<div class="app-container">
    <!-- SIDEBAR -->
    <aside class="sidebar">
        <div class="logo">
            <div class="logo-dot"></div>
            NARA
        </div>
        
        <div class="nav-section">
            <div class="nav-item active" onclick="switchView('dashboard')">
                <span>🏠</span> Dashboard
            </div>
        </div>

        <div class="nav-section">
            <div class="nav-title">Pembelajaran</div>
            <div class="nav-item" onclick="switchView('belajar')"><span>📚</span> Belajar</div>
            <div class="nav-item" onclick="switchView('latihan')"><span>🧠</span> Latihan</div>
            <div class="nav-item" onclick="switchView('coding')"><span>💻</span> Coding Lab</div>
            <div class="nav-item" onclick="switchView('tutor')"><span>🩷</span> AI Tutor</div>
            <div class="nav-item" onclick="switchView('progress')"><span>📊</span> Progress</div>
        </div>

        <div class="nav-section">
            <div class="nav-title">Sistem</div>
            <div class="nav-item" onclick="switchView('device')"><span>⚙️</span> NARA Device</div>
            <div class="nav-item" onclick="switchView('profile')"><span>👤</span> Profile</div>
        </div>
        
        <div style="margin-top: auto; padding: 16px; border: 2px dashed var(--black); border-radius: 12px; text-align: center;">
            <div style="font-weight: 700; margin-bottom: 4px;">NARA Connected</div>
            <div style="font-size: 12px; opacity: 0.7;">NARA-001 • Mode: Belajar</div>
        </div>
    </aside>

    <!-- MAIN CONTENT -->
    <main class="main-content">
        
        <!-- DASHBOARD -->
        <div id="dashboard" class="view active">
            <div class="header-welcome">
                <h1>Good morning, Alex 👋</h1>
                <p>SMP • Kelas 8</p>
            </div>

            <div class="grid-2" style="margin-bottom: 32px;">
                <div class="card progress-card">
                    <h3 style="opacity: 0.9; font-weight: 600;">YOUR LEARNING PROGRESS</h3>
                    <div style="font-size: 48px; font-weight: 800; margin: 10px 0;">72%</div>
                    <div class="progress-bar">
                        <div class="progress-fill"></div>
                    </div>
                    <p style="margin-top: 12px; opacity: 0.9;">24 lessons completed</p>
                </div>
                <div class="card device-card">
                    <div>
                        <h3 style="margin-bottom: 12px;">NARA Device</h3>
                        <p style="margin-bottom: 8px;"><span class="status-dot"></span> Connected</p>
                        <p style="font-size: 14px; opacity: 0.8;">ID: NARA-001<br>Mode: Belajar<br>Last Sync: Just now</p>
                    </div>
                    <button class="btn btn-pink" style="margin-top: 16px; width: 100%;" onclick="triggerSync()">Sync Now</button>
                </div>
            </div>

            <h2 style="margin-bottom: 16px;">Quick Actions</h2>
            <div class="grid-4" style="margin-bottom: 32px;">
                <div class="card" style="cursor: pointer;" onclick="switchView('belajar')">
                    <div style="font-size: 24px; margin-bottom: 8px;">📚</div>
                    <h4>Belajar</h4>
                    <p style="font-size: 12px; opacity: 0.6;">Explore materials</p>
                </div>
                <div class="card" style="cursor: pointer;" onclick="switchView('latihan')">
                    <div style="font-size: 24px; margin-bottom: 8px;">🧠</div>
                    <h4>Latihan</h4>
                    <p style="font-size: 12px; opacity: 0.6;">Test your skills</p>
                </div>
                <div class="card" style="cursor: pointer;" onclick="switchView('coding')">
                    <div style="font-size: 24px; margin-bottom: 8px;">💻</div>
                    <h4>Coding Lab</h4>
                    <p style="font-size: 12px; opacity: 0.6;">Write & analyze</p>
                </div>
                <div class="card" style="cursor: pointer; background: var(--pink); color: var(--white);" onclick="switchView('tutor')">
                    <div style="font-size: 24px; margin-bottom: 8px;">🩷</div>
                    <h4>AI Tutor</h4>
                    <p style="font-size: 12px; opacity: 0.8;">Ask NARA anything</p>
                </div>
            </div>

            <div class="grid-2">
                <div>
                    <h2 style="margin-bottom: 16px;">Continue Learning</h2>
                    <div class="card">
                        <span class="material-badge badge-blue">Algoritma</span>
                        <h3 style="margin-bottom: 8px;">Algoritma Dasar</h3>
                        <p style="font-size: 14px; opacity: 0.7; margin-bottom: 16px;">Memahami konsep dasar algoritma dan cara berpikir komputasional.</p>
                        <div style="display: flex; justify-content: space-between; font-size: 12px; margin-bottom: 8px; font-weight: 600;">
                            <span>Progress 70%</span>
                            <span>15 min</span>
                        </div>
                        <div class="stat-bar" style="margin-bottom: 16px;"><div class="stat-fill" style="width: 70%; background: var(--blue);"></div></div>
                        <div style="display: flex; gap: 8px;">
                            <button class="btn btn-black" style="flex: 1;">Continue</button>
                            <button class="btn btn-pink" onclick="askNara('Membuka materi Algoritma Dasar di perangkat fisik')">Open on NARA</button>
                        </div>
                    </div>
                </div>
                <div>
                    <h2 style="margin-bottom: 16px;">Recommended</h2>
                    <div class="card" style="background: var(--black); color: var(--white);">
                        <h3 style="margin-bottom: 8px;">🎯 Next Steps</h3>
                        <p style="font-size: 14px; opacity: 0.8; margin-bottom: 16px;">You seem to need more practice with conditional statements.</p>
                        <div style="display: flex; flex-direction: column; gap: 8px;">
                            <div style="padding: 8px; border: 1px solid var(--white); border-radius: 6px; cursor: pointer;">Review Conditional Logic</div>
                            <div style="padding: 8px; border: 1px solid var(--white); border-radius: 6px; cursor: pointer;">HTML Dasar</div>
                            <div style="padding: 8px; border: 1px solid var(--white); border-radius: 6px; cursor: pointer;">Algoritma Percabangan</div>
                        </div>
                    </div>
                </div>
            </div>
        </div>

        <!-- BELAJAR -->
        <div id="belajar" class="view">
            <div class="header-welcome">
                <h1>Belajar</h1>
                <p>Jelajahi materi KKA berdasarkan level pendidikanmu</p>
            </div>

            <div style="margin-bottom: 24px; position: relative;">
                <input type="text" placeholder="Search materials..." style="width: 100%; padding: 16px 20px; border: var(--border); border-radius: 12px; font-family: inherit; font-size: 16px; outline: none;" onfocus="this.style.borderColor='var(--blue)'" onblur="this.style.borderColor='var(--black)'">
            </div>

            <div class="pills">
                <div class="pill active">Semua</div>
                <div class="pill">Algoritma</div>
                <div class="pill">Pemrograman</div>
                <div class="pill">Web</div>
                <div class="pill">Kecerdasan Artifisial</div>
            </div>

            <div class="material-grid">
                <div class="card">
                    <span class="material-badge badge-blue">Algoritma</span>
                    <h3>Algoritma Dasar</h3>
                    <p style="font-size: 14px; opacity: 0.7; margin: 8px 0 16px;">Memahami konsep dasar algoritma.</p>
                    <div style="display: flex; justify-content: space-between; font-size: 12px; margin-bottom: 8px; font-weight: 600;">
                        <span>SMP • Kelas 8</span>
                        <span>15 min</span>
                    </div>
                    <div class="stat-bar" style="margin-bottom: 16px;"><div class="stat-fill" style="width: 70%; background: var(--blue);"></div></div>
                    <button class="btn btn-black" style="width: 100%;">Continue Learning</button>
                </div>
                <div class="card">
                    <span class="material-badge badge-pink">AI</span>
                    <h3>Pengenalan AI</h3>
                    <p style="font-size: 14px; opacity: 0.7; margin: 8px 0 16px;">Apa itu kecerdasan buatan?</p>
                    <div style="display: flex; justify-content: space-between; font-size: 12px; margin-bottom: 8px; font-weight: 600;">
                        <span>SMP • Kelas 8</span>
                        <span>20 min</span>
                    </div>
                    <div class="stat-bar" style="margin-bottom: 16px;"><div class="stat-fill" style="width: 0%;"></div></div>
                    <button class="btn btn-primary" style="width: 100%;">Start Lesson</button>
                </div>
                <div class="card">
                    <span class="material-badge badge-white">Web</span>
                    <h3>HTML Dasar</h3>
                    <p style="font-size: 14px; opacity: 0.7; margin: 8px 0 16px;">Struktur dasar halaman web.</p>
                    <div style="display: flex; justify-content: space-between; font-size: 12px; margin-bottom: 8px; font-weight: 600;">
                        <span>SMP • Kelas 8</span>
                        <span>25 min</span>
                    </div>
                    <div class="stat-bar" style="margin-bottom: 16px;"><div class="stat-fill" style="width: 100%; background: var(--black);"></div></div>
                    <button class="btn btn-white" style="width: 100%; border: 2px solid var(--black);">Review</button>
                </div>
            </div>
        </div>

        <!-- LATIHAN -->
        <div id="latihan" class="view">
            <div class="header-welcome">
                <h1>Latihan KKA</h1>
                <p>Algoritma Dasar • Question 3 / 10</p>
            </div>

            <div class="latihan-container">
                <div class="card">
                    <div style="display: flex; justify-content: space-between; margin-bottom: 24px;">
                        <span class="material-badge badge-blue">Multiple Choice</span>
                        <span style="font-size: 12px; font-weight: 600;">Difficulty: Medium</span>
                    </div>
                    
                    <h2 style="margin-bottom: 24px;">Apa tujuan utama dari sebuah algoritma?</h2>
                    
                    <div class="option-btn" onclick="selectOption(this, false)">Membuat komputer lebih cepat</div>
                    <div class="option-btn" onclick="selectOption(this, true)">Menentukan langkah penyelesaian masalah</div>
                    <div class="option-btn" onclick="selectOption(this, false)">Menghapus program yang tidak terpakai</div>
                    <div class="option-btn" onclick="selectOption(this, false)">Menyimpan file di dalam database</div>

                    <div id="feedback-box" style="margin-top: 24px; display: none;">
                        <div class="card" style="background: var(--blue); color: var(--white); border-color: var(--black); box-shadow: none;">
                            <h3 style="margin-bottom: 8px;">✓ Correct!</h3>
                            <p style="font-size: 14px; opacity: 0.9;">Jawabanmu benar. Algoritma adalah langkah-langkah sistematis untuk menyelesaikan masalah.</p>
                            <div style="margin-top: 16px; display: flex; gap: 8px;">
                                <button class="btn btn-pink">Next Question</button>
                                <button class="btn btn-black" onclick="askNara('Menjelaskan jawaban yang benar')">Ask NARA to Explain</button>
                            </div>
                        </div>
                    </div>
                </div>

                <div class="card" style="margin-top: 24px; border-style: dashed;">
                    <h3 style="margin-bottom: 12px;">🤖 AI Practice Generator</h3>
                    <p style="font-size: 14px; opacity: 0.7; margin-bottom: 16px;">Buat soal latihan baru yang disesuaikan dengan level dan kelemahanmu.</p>
                    <div style="display: flex; gap: 12px; flex-wrap: wrap;">
                        <select style="padding: 8px; border: var(--border); border-radius: 8px; font-family: inherit;"><option>Material: Algoritma</option></select>
                        <select style="padding: 8px; border: var(--border); border-radius: 8px; font-family: inherit;"><option>Difficulty: Medium</option></select>
                        <button class="btn btn-pink" onclick="generateAI()">Generate with AI</button>
                    </div>
                </div>
            </div>
        </div>

        <!-- CODING LAB -->
        <div id="coding" class="view">
            <div class="header-welcome" style="display: flex; justify-content: space-between; align-items: center;">
                <div>
                    <h1>Coding Lab</h1>
                    <p>Tulis kode, dapatkan analisis dari AI</p>
                </div>
                <div style="padding: 8px 16px; border: var(--border); border-radius: 20px; font-weight: 600; background: var(--white);"><span class="status-dot"></span> NARA Connected</div>
            </div>

            <div class="coding-layout">
                <div>
                    <h3 style="margin-bottom: 12px;">Code Editor</h3>
                    <div class="code-editor">
                        <div class="code-line"><span class="line-num">1</span> <span><span style="color: var(--pink);">&lt;!DOCTYPE html&gt;</span></span></div>
                        <div class="code-line"><span class="line-num">2</span> <span><span style="color: var(--blue);">&lt;html&gt;</span></span></div>
                        <div class="code-line"><span class="line-num">3</span> <span>&nbsp;&nbsp;<span style="color: var(--blue);">&lt;body&gt;</span></span></div>
                        <div class="code-line"><span class="line-num">4</span> <span>&nbsp;&nbsp;&nbsp;&nbsp;<span style="color: var(--blue);">&lt;h1&gt;</span>Hello World<span style="color: var(--blue);">&lt;/h1&gt;</span></span></div>
                        <div class="code-line"><span class="line-num">5</span> <span>&nbsp;&nbsp;&nbsp;&nbsp;<span style="color: var(--blue);">&lt;script&gt;</span></span></div>
                        <div class="code-line"><span class="line-num">6</span> <span>&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;<span style="color: var(--pink);">let</span> name = prompt(<span style="color: #8be9fd;">"What is your name?"</span>);</span></div>
                        <div class="code-line"><span class="line-num">7</span> <span>&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;console.log(name);</span></div>
                        <div class="code-line"><span class="line-num">8</span> <span>&nbsp;&nbsp;&nbsp;&nbsp;<span style="color: var(--blue);">&lt;/script&gt;</span></span></div>
                        <div class="code-line"><span class="line-num">9</span> <span>&nbsp;&nbsp;<span style="color: var(--blue);">&lt;/body&gt;</span></span></div>
                        <div class="code-line"><span class="line-num">10</span> <span><span style="color: var(--blue);">&lt;/html&gt;</span></span></div>
                    </div>
                </div>
                <div>
                    <h3 style="margin-bottom: 12px;">Live Preview</h3>
                    <div class="preview-frame">
                        <h1 style="font-size: 24px; margin-bottom: 16px;">Hello World</h1>
                        <div style="width: 100%; height: 100px; border: 2px dashed var(--black); border-radius: 8px; display: flex; align-items: center; justify-content: center; color: rgba(0,0,0,0.5);">Prompt dialog will appear here</div>
                    </div>
                </div>
            </div>

            <div class="ai-analysis">
                <div style="display: flex; justify-content: space-between; align-items: center; margin-bottom: 12px;">
                    <h3>🩷 AI Code Analysis</h3>
                    <button class="btn btn-black" onclick="askNara('Menjelaskan penggunaan prompt di Javascript')">Ask NARA</button>
                </div>
                <div style="background: var(--white); color: var(--black); padding: 16px; border-radius: 8px; margin-bottom: 16px; border: 2px solid var(--black);">
                    <p style="font-weight: 700; margin-bottom: 4px;">⚠ 1 Suggestion</p>
                    <p style="font-size: 14px;">Line 6: You are using <code style="background: var(--black); color: var(--white); padding: 2px 6px; border-radius: 4px;">prompt()</code> which stops the page execution. Consider using HTML input for better user experience.</p>
                </div>
                <p style="font-size: 14px; opacity: 0.9;">NARA menyarankan untuk belajar lebih banyak tentang DOM Manipulation.</p>
                <div style="margin-top: 16px; display: flex; gap: 8px;">
                    <button class="btn btn-black">Run Code</button>
                    <button class="btn btn-white" style="color: var(--black);">Show Example</button>
                    <button class="btn btn-white" style="color: var(--black);">Submit</button>
                </div>
            </div>
        </div>

        <!-- AI TUTOR -->
        <div id="tutor" class="view">
            <div class="header-welcome">
                <h1>🩷 NARA Tutor</h1>
                <p>Your personal AI learning companion</p>
            </div>

            <div class="chat-container">
                <div class="chat-messages">
                    <div class="message nara">
                        Hi Alex! I'm NARA. I see you are learning about Algoritma Dasar. <br><br>What would you like to learn today?
                    </div>
                    
                    <div style="display: flex; flex-wrap: wrap; gap: 8px; margin: 16px 0;">
                        <div class="pill" style="background: var(--pink); color: var(--white); border-color: var(--black);" onclick="quickPrompt('Explain more simply')">Explain more simply</div>
                        <div class="pill" style="background: var(--pink); color: var(--white); border-color: var(--black);" onclick="quickPrompt('Give an example')">Give an example</div>
                        <div class="pill" style="background: var(--pink); color: var(--white); border-color: var(--black);" onclick="quickPrompt('Give an analogy')">Give an analogy</div>
                        <div class="pill" style="background: var(--pink); color: var(--white); border-color: var(--black);" onclick="quickPrompt('Practice question')">Give me a practice question</div>
                    </div>

                    <div class="message user">
                        Berikan analogi tentang algoritma
                    </div>
                    <div class="message nara">
                        Tentu! Bayangkan kamu ingin membuat nasi goreng. <br><br>Algoritma adalah resepnya. Ada langkah-langkah berurutan: 1. Nyalakan kompor, 2. Tuang minyak, 3. Masukkan bumbu, dll. <br><br>Jika urutannya salah, hasilnya tidak enak. Sama seperti kode!
                    </div>
                </div>

                <div class="chat-input">
                    <input type="text" placeholder="Type your message..." id="chat-input-field">
                    <button class="btn btn-pink" onclick="sendMessage()">Send</button>
                    <button class="btn btn-black" onclick="askNara('Membaca jawaban dari AI Tutor')">Read on NARA</button>
                </div>
            </div>
        </div>

        <!-- PROGRESS -->
        <div id="progress" class="view">
            <div class="header-welcome">
                <h1>Learning Progress</h1>
                <p>Track your KKA journey</p>
            </div>

            <div class="grid-2" style="margin-bottom: 32px;">
                <div class="card">
                    <h2 style="margin-bottom: 8px;">Overall Progress</h2>
                    <div style="font-size: 48px; font-weight: 800; color: var(--blue);">72%</div>
                    <p>You are doing great! Keep going.</p>
                </div>
                <div class="card" style="background: var(--pink); color: var(--white);">
                    <h2 style="margin-bottom: 8px;">🔥 Learning Streak</h2>
                    <div style="font-size: 48px; font-weight: 800;">12 Days</div>
                    <p>Don't break the chain!</p>
                </div>
            </div>

            <div class="card">
                <h2 style="margin-bottom: 24px;">Subject Mastery</h2>
                
                <div class="stat-row">
                    <div class="stat-header"><span>Algoritma</span> <span>82%</span></div>
                    <div class="stat-bar"><div class="stat-fill" style="width: 82%; background: var(--blue);"></div></div>
                </div>
                <div class="stat-row">
                    <div class="stat-header"><span>Pemrograman</span> <span>65%</span></div>
                    <div class="stat-bar"><div class="stat-fill" style="width: 65%; background: var(--pink);"></div></div>
                </div>
                <div class="stat-row">
                    <div class="stat-header"><span>HTML</span> <span>91%</span></div>
                    <div class="stat-bar"><div class="stat-fill" style="width: 91%; background: var(--black);"></div></div>
                </div>
                <div class="stat-row" style="margin-bottom: 0;">
                    <div class="stat-header"><span>Artificial Intelligence</span> <span>43%</span></div>
                    <div class="stat-bar"><div class="stat-fill" style="width: 43%; background: var(--blue);"></div></div>
                </div>
            </div>
        </div>

        <!-- DEVICE -->
        <div id="device" class="view">
            <div class="header-welcome">
                <h1>NARA Device</h1>
                <p>Manage your physical learning companion</p>
            </div>

            <div class="grid-2">
                <div class="card" style="text-align: center; background: var(--black); color: var(--white);">
                    <div style="width: 120px; height: 120px; background: var(--pink); border-radius: 50%; margin: 0 auto 24px; border: 4px solid var(--white); display: flex; align-items: center; justify-content: center; font-size: 48px;">🩷</div>
                    <h2>NARA-001</h2>
                    <p style="opacity: 0.8; margin-bottom: 24px;">ESP32-S3 WROOM</p>
                    
                    <div style="text-align: left; background: var(--white); color: var(--black); padding: 16px; border-radius: 8px; border: 2px solid var(--white);">
                        <p style="margin-bottom: 8px;"><strong>Status:</strong> 🟢 Connected</p>
                        <p style="margin-bottom: 8px;"><strong>Firmware:</strong> v1.0.0</p>
                        <p style="margin-bottom: 8px;"><strong>Wi-Fi:</strong> Connected (50 Mbps)</p>
                        <p><strong>Current Mode:</strong> Belajar</p>
                    </div>
                </div>
                
                <div>
                    <div class="card" style="margin-bottom: 24px;">
                        <h3>Quick Actions</h3>
                        <div style="display: flex; flex-direction: column; gap: 12px; margin-top: 16px;">
                            <button class="btn btn-primary" onclick="triggerSync()">Sync Now</button>
                            <button class="btn btn-pink" onclick="askNara('Halo NARA, bisakah kamu mendengarku?')">Test Voice</button>
                            <button class="btn btn-black">Reboot Device</button>
                        </div>
                    </div>
                    <div class="card">
                        <h3>Settings</h3>
                        <div style="margin-top: 16px;">
                            <div style="display: flex; justify-content: space-between; padding: 12px 0; border-bottom: 1px solid rgba(0,0,0,0.1);">
                                <span>Device Name</span>
                                <strong>NARA-001</strong>
                            </div>
                            <div style="display: flex; justify-content: space-between; padding: 12px 0; border-bottom: 1px solid rgba(0,0,0,0.1);">
                                <span>Volume</span>
                                <strong>80%</strong>
                            </div>
                            <div style="display: flex; justify-content: space-between; padding: 12px 0;">
                                <span>Auto Sync</span>
                                <strong style="color: var(--blue);">Enabled</strong>
                            </div>
                        </div>
                    </div>
                </div>
            </div>
        </div>

        <!-- PROFILE -->
        <div id="profile" class="view">
            <div class="header-welcome">
                <h1>Profile</h1>
                <p>Manage your account information</p>
            </div>

            <div class="card" style="max-width: 600px;">
                <div style="display: flex; align-items: center; gap: 24px; margin-bottom: 32px;">
                    <div style="width: 80px; height: 80px; background: var(--blue); border-radius: 50%; border: var(--border); display: flex; align-items: center; justify-content: center; color: var(--white); font-size: 32px; font-weight: 800;">A</div>
                    <div>
                        <h2>Alex Pratama</h2>
                        <p style="opacity: 0.7;">alex.pratama@nara.id</p>
                    </div>
                </div>

                <div style="display: flex; flex-direction: column; gap: 16px;">
                    <div style="display: flex; justify-content: space-between; padding-bottom: 16px; border-bottom: 1px solid rgba(0,0,0,0.1);">
                        <span>Education Level</span>
                        <strong>SMP</strong>
                    </div>
                    <div style="display: flex; justify-content: space-between; padding-bottom: 16px; border-bottom: 1px solid rgba(0,0,0,0.1);">
                        <span>Grade</span>
                        <strong>Kelas 8</strong>
                    </div>
                    <div style="display: flex; justify-content: space-between; padding-bottom: 16px; border-bottom: 1px solid rgba(0,0,0,0.1);">
                        <span>NARA Device</span>
                        <strong style="color: var(--blue);">🟢 Connected</strong>
                    </div>
                    <div style="display: flex; justify-content: space-between;">
                        <span>Overall Progress</span>
                        <strong>72%</strong>
                    </div>
                </div>

                <button class="btn btn-black" style="margin-top: 32px; width: 100%;">Edit Learning Level</button>
            </div>
        </div>

    </main>
</div>

<!-- Floating NARA Speaking Indicator -->
<div class="nara-speaking" id="nara-speaking">
    <div class="pulse"></div>
    <span>NARA is speaking...</span>
</div>

<!-- Mobile Navigation -->
<nav class="mobile-nav">
    <div class="mobile-nav-item active" onclick="switchView('dashboard')">🏠 Home</div>
    <div class="mobile-nav-item" onclick="switchView('belajar')">📚 Belajar</div>
    <div class="mobile-nav-item" onclick="switchView('coding')">💻 Code</div>
    <div class="mobile-nav-item" onclick="switchView('tutor')">🩷 NARA</div>
    <div class="mobile-nav-item" onclick="switchView('progress')">📊 Stats</div>
</nav>

<script>
    // View Switching Logic
    function switchView(viewId) {
        // Hide all views
        document.querySelectorAll('.view').forEach(v => v.classList.remove('active'));
        // Show selected view
        document.getElementById(viewId).classList.add('active');
        
        // Update sidebar active state
        document.querySelectorAll('.sidebar .nav-item').forEach(n => {
            n.classList.remove('active', 'ai-active');
        });
        
        // Update mobile nav active state
        document.querySelectorAll('.mobile-nav-item').forEach(n => n.classList.remove('active'));
        
        // Special styling for AI Tutor
        const activeNav = document.querySelector(`.sidebar .nav-item[onclick="switchView('${viewId}')"]`);
        if (activeNav) {
            if (viewId === 'tutor') {
                activeNav.classList.add('ai-active');
            } else {
                activeNav.classList.add('active');
            }
        }
        
        window.scrollTo(0, 0);
    }

    // Latihan Logic
    function selectOption(btn, isCorrect) {
        // Reset all options
        document.querySelectorAll('.option-btn').forEach(o => {
            o.classList.remove('selected', 'correct', 'incorrect');
        });
        
        // Mark selected
        if (isCorrect) {
            btn.classList.add('correct');
            document.getElementById('feedback-box').style.display = 'block';
            document.getElementById('feedback-box').innerHTML = `
                <div class="card" style="background: var(--blue); color: var(--white); border-color: var(--black); box-shadow: none;">
                    <h3 style="margin-bottom: 8px;">✓ Correct!</h3>
                    <p style="font-size: 14px; opacity: 0.9;">Jawabanmu benar. Algoritma adalah langkah-langkah sistematis untuk menyelesaikan masalah.</p>
                    <div style="margin-top: 16px; display: flex; gap: 8px;">
                        <button class="btn btn-pink">Next Question</button>
                        <button class="btn btn-black" onclick="askNara('Menjelaskan jawaban yang benar')">Ask NARA to Explain</button>
                    </div>
                </div>
            `;
        } else {
            btn.classList.add('incorrect');
            document.getElementById('feedback-box').style.display = 'block';
            document.getElementById('feedback-box').innerHTML = `
                <div class="card" style="background: var(--pink); color: var(--white); border-color: var(--black); box-shadow: none;">
                    <h3 style="margin-bottom: 8px;">Not quite.</h3>
                    <p style="font-size: 14px; opacity: 0.9;">Let's understand why. Coba pelajari lagi materi dasar algoritma.</p>
                    <div style="margin-top: 16px; display: flex; gap: 8px;">
                        <button class="btn btn-black">Try Again</button>
                        <button class="btn btn-white" style="color: var(--black);">Review Material</button>
                    </div>
                </div>
            `;
        }
    }

    // NARA Speaking Simulation
    function askNara(message) {
        const speakingIndicator = document.getElementById('nara-speaking');
        speakingIndicator.classList.add('active');
        
        // Log message for demo
        console.log("Sent to NARA Device: " + message);
        
        // Simulate speaking duration
        setTimeout(() => {
            speakingIndicator.classList.remove('active');
        }, 3000);
    }

    // Sync Simulation
    function triggerSync() {
        const btn = event.target;
        const originalText = btn.innerText;
        btn.innerText = "Syncing...";
        btn.style.background = "var(--blue)";
        
        setTimeout(() => {
            btn.innerText = "✓ Synced!";
            setTimeout(() => {
                btn.innerText = originalText;
                btn.style.background = "";
            }, 1500);
        }, 2000);
    }

    // AI Generator Simulation
    function generateAI() {
        const btn = event.target;
        btn.innerText = "Generating...";
        btn.disabled = true;
        
        setTimeout(() => {
            btn.innerText = "✓ 10 Questions Generated";
            setTimeout(() => {
                btn.innerText = "Generate with AI";
                btn.disabled = false;
            }, 2000);
        }, 2000);
    }

    // Chat Logic
    function sendMessage() {
        const input = document.getElementById('chat-input-field');
        if (input.value.trim() !== '') {
            const chatMessages = document.querySelector('.chat-messages');
            const userMsg = document.createElement('div');
            userMsg.className = 'message user';
            userMsg.innerText = input.value;
            chatMessages.appendChild(userMsg);
            
            // NARA Reply
            setTimeout(() => {
                const naraMsg = document.createElement('div');
                naraMsg.className = 'message nara';
                naraMsg.innerHTML = "Menarik pertanyaan! Mari kita pelajari bersama. NARA sedang menganalisis materi untuk memberikan jawaban terbaik...";
                chatMessages.appendChild(naraMsg);
                chatMessages.scrollTop = chatMessages.scrollHeight;
            }, 1000);
            
            input.value = '';
            chatMessages.scrollTop = chatMessages.scrollHeight;
        }
    }

    function quickPrompt(text) {
        document.getElementById('chat-input-field').value = text;
        sendMessage();
    }
</script>

</body>
</html>

# 17. PROMPT YANG DIGUNAKAN
Design and build a complete, modern, production-quality educational web platform called **NARA**.

NARA stands for:

**Nalar, Algoritma, Rekayasa & Artificial Intelligence**

NARA is an educational technology ecosystem specifically designed for the Indonesian school subject:

**KKA — Koding dan Kecerdasan Artifisial**

NARA combines:

* Artificial Intelligence
* Coding education
* Interactive learning
* Practice exercises
* Coding laboratory
* Physical IoT learning device
* Central server
* Interactive web platform

The website is not a standalone LMS.

It is one component of a larger ecosystem consisting of:

```text
                    NARA SERVER
                         │
             ┌───────────┴───────────┐
             │                       │
       NARA IoT DEVICE          NARA WEBSITE
             │                       │
       ┌─────┼─────┐           ┌─────┼─────────┐
       │     │     │           │     │         │
     Voice  Learn Practice   Learn Practice Coding Lab
       │     │     │           │     │         │
       └─────┴─────┘           └─────┴─────────┘
                         │
                        AI
```

The website, server, and physical NARA device must feel like **one unified product**.

---

# 1. MAIN PRODUCT CONCEPT

NARA is a **smart learning companion for KKA**.

The physical NARA device provides a simple, tangible learning experience.

The website provides a larger and more powerful learning environment.

The server acts as the central system responsible for:

* user data,
* learning materials,
* exercises,
* AI services,
* progress,
* device communication,
* synchronization,
* Coding Lab analysis,
* recommendations.

The website should therefore emphasize the relationship between:

**USER ↔ WEBSITE ↔ SERVER ↔ NARA DEVICE**

---

# 2. TARGET USERS

The system supports students from:

### SD

* SD Kelas 5
* SD Kelas 6

### SMP

* SMP Kelas 7
* SMP Kelas 8
* SMP Kelas 9

### SMA / SMK

* SMA/SMK Kelas 10
* SMA/SMK Kelas 11
* SMA/SMK Kelas 12

The learning level is selected when the NARA device is initially configured.

The same learning level can also be changed through the website.

The selected level determines:

* available materials,
* recommended materials,
* practice questions,
* AI-generated questions,
* difficulty,
* AI explanations,
* Coding Lab exercises,
* recommendations.

The interface itself should remain professional and consistent across all age groups.

Do not make the interface look childish for younger students.

Instead, adapt the educational content and complexity.

---

# 3. NARA PHYSICAL DEVICE

The website must be designed to communicate with a physical NARA IoT device.

Hardware concept:

* ESP32-S3 WROOM N16R8 CAM
* INMP441 Omnidirectional MEMS I2S Microphone
* MAX98357 I2S Audio Amplifier
* ILI9341 2.4" TFT LCD 240×320
* 3 physical buttons

The website should not attempt to replicate the small device screen.

Instead:

**NARA DEVICE = simple physical learning companion**

**NARA WEBSITE = complete learning workspace**

---

# 4. FOUR NARA MODES

The physical NARA device has four primary modes.

## MODE 1 — VOICE WITH AI

The user talks to NARA.

Flow:

```text
USER SPEAKS
     ↓
NARA MICROPHONE
     ↓
STT
     ↓
NARA SERVER
     ↓
AI
     ↓
TTS
     ↓
NARA SPEAKER
```

The website should show the device's current state.

Example:

```text
🩷 NARA is listening...

🩷 NARA is thinking...

🩷 NARA is speaking...
```

The website may also show conversation history when appropriate.

---

# MODE 2 — BELAJAR

NARA retrieves learning materials from the server.

Flow:

```text
NARA
 ↓
SERVER
 ↓
MATERIAL DATABASE
 ↓
NARA DISPLAY
```

The website provides the complete version of the learning material.

Users can:

* browse materials,
* read lessons,
* continue lessons,
* track progress,
* send lessons to NARA.

Important interaction:

**"Open on NARA"**

Example:

```text
Lesson: Algoritma Dasar

Progress: 70%

[ Continue Learning ]

[ Open on NARA ]
```

When the user clicks "Open on NARA":

```text
WEBSITE
 ↓
SERVER
 ↓
NARA DEVICE
```

The NARA device should open the selected material.

---

# MODE 3 — LATIHAN

Practice questions come from:

* server database,
* AI-generated questions.

The system must generate questions appropriate to the user's educational level.

Users can practice on:

* NARA device
* website

Results must synchronize.

Example:

```text
Website Practice
       ↓
Answer
       ↓
Server
       ↓
Evaluation
       ↓
Progress
       ↓
NARA + Website
```

---

# MODE 4 — CODING LAB

Coding Lab is one of the most important features of NARA.

The user writes code through the website.

The system analyzes the code and provides educational feedback.

Flow:

```text
USER
 ↓
CODING LAB
 ↓
SERVER
 ↓
CODE ANALYSIS
 ↓
AI
 ↓
FEEDBACK
 ↓
WEBSITE
 ↓
OPTIONALLY NARA
```

If the AI finds an error, the user can select:

**"Ask NARA"**

Then:

```text
WEBSITE
 ↓
SERVER
 ↓
NARA
 ↓
SPEAKER
```

NARA can verbally explain the detected issue.

This is a key differentiating feature of the platform.

---

# 5. WEBSITE INFORMATION ARCHITECTURE

Primary navigation:

```text
NARA

Dashboard
Belajar
Latihan
Coding Lab
AI Tutor
Progress
```

Secondary device section:

```text
NARA DEVICE

Device Status
Sync
Settings
```

Profile:

```text
Profile
Learning Level
Account
Preferences
```

---

# 6. DASHBOARD

Create a highly personalized dashboard.

The dashboard should immediately answer:

1. Who is the user?
2. What class are they in?
3. What are they learning?
4. What is their progress?
5. What should they learn next?
6. Is their NARA device connected?
7. What can they do next?

Example layout:

```text
Good morning, Alex 👋

SMP • Kelas 8

┌─────────────────────────────────────┐
│ YOUR LEARNING PROGRESS              │
│                                     │
│ 72%                                 │
│ ████████████████░░░░                │
│                                     │
│ 24 lessons completed                │
└─────────────────────────────────────┘

Quick Actions

[ 📚 Belajar ]
[ 🧠 Latihan ]
[ 💻 Coding Lab ]
[ 🩷 AI Tutor ]

Continue Learning

┌─────────────────────────────────────┐
│ Algoritma Dasar                     │
│ Progress 70%                        │
│                                     │
│ [ Continue ]                        │
└─────────────────────────────────────┘

Recommended for You

[ Percabangan ]
[ HTML Dasar ]
[ Algoritma ]

NARA Device

🟢 NARA Connected
NARA-001
Mode: Belajar
```

Make the dashboard visually engaging but not cluttered.

---

# 7. BELAJAR PAGE

Create a complete learning library.

Structure:

```text
Belajar

Search materials...

Categories:

[ Semua ]
[ Algoritma ]
[ Pemrograman ]
[ Web ]
[ Kecerdasan Artifisial ]

Recommended
Continue Learning
All Materials
```

Each material card should display:

* title,
* category,
* educational level,
* estimated duration,
* progress,
* difficulty,
* completion state.

Example:

```text
Algoritma Dasar

Memahami konsep dasar algoritma
dan cara berpikir komputasional.

SMP • Kelas 8

15 min
Progress 70%

[ Continue ]
```

---

# 8. LEARNING READER

Create an immersive learning reader.

Do not make it look like a PDF viewer.

Use:

* large readable content,
* illustrations,
* diagrams,
* examples,
* code snippets,
* interactive elements,
* progress indicator,
* previous/next navigation.

Example:

```text
← Back

Algoritma Dasar

01 / 05

[ Learning Content ]

[ Interactive Example ]

[ Code Example ]

[ Mini Quiz ]

← Previous       Next →
```

Add:

**[ Open on NARA ]**

The user can transfer the current lesson to the physical NARA device.

---

# 9. MATERIAL SYNCHRONIZATION

Create a clear synchronization system.

Possible states:

```text
🟢 NARA Connected

🔵 Syncing with NARA...

✓ Synced with NARA

⚫ NARA Offline
```

The website should communicate synchronization clearly without overwhelming the user.

---

# 10. LATIHAN PAGE

Create an interactive practice environment.

Support:

* multiple choice,
* short answers,
* coding questions,
* question navigation,
* progress tracking,
* instant feedback,
* AI-generated exercises.

Example:

```text
LATIHAN KKA

Algoritma Dasar

Question 3 / 10

Apa tujuan dari sebuah algoritma?

○ Membuat komputer lebih cepat
○ Menentukan langkah penyelesaian masalah
○ Menghapus program
○ Menyimpan file

[ Submit Answer ]
```

After answering:

Correct:

```text
✓ Correct!

Jawabanmu benar.

[ Next Question ]
```

Incorrect:

```text
Not quite.

Let's understand why.

[ Explain ]
[ Review Material ]
[ Try Again ]
```

---

# 11. AI PRACTICE GENERATOR

Create a dedicated interface for AI-generated practice.

```text
Generate Practice

Material
[ Algoritma ▼ ]

Difficulty
[ Medium ▼ ]

Question Type
[ Multiple Choice ▼ ]

Number
[ 10 ]

[ Generate with AI ]
```

The server should ensure generated questions match:

* user's grade,
* material,
* difficulty,
* learning objectives.

AI should not randomly generate unrelated advanced questions.

---

# 12. CODING LAB

Make Coding Lab visually distinctive.

It should feel like a beginner-friendly professional developer environment.

Desktop layout:

```text
┌─────────────────────────────────────────────────────────┐
│ CODING LAB                         🟢 NARA CONNECTED     │
├────────────────────────┬────────────────────────────────┤
│                        │                                │
│ CODE EDITOR            │ LIVE PREVIEW                  │
│                        │                                │
│ 1  <!DOCTYPE html>     │ ┌──────────────────────────┐   │
│ 2  <html>              │ │                          │   │
│ 3    <body>            │ │       Hello World        │   │
│ 4      <h1>Hello</h1>  │ │                          │   │
│ 5    </body>           │ └──────────────────────────┘   │
│ 6  </html>             │                                │
│                        │                                │
├────────────────────────┴────────────────────────────────┤
│ AI CODE ANALYSIS                                         │
│                                                         │
│ 🩷 Possible issue found on line 4                       │
│                                                         │
│ [ Run ] [ Analyze ] [ Ask NARA ] [ Submit ]             │
└─────────────────────────────────────────────────────────┘
```

Features:

* syntax highlighting,
* line numbers,
* code editor,
* live preview,
* output/console,
* error detection,
* AI code analysis,
* code explanation,
* beginner-friendly suggestions.

---

# 13. AI CODE ANALYSIS

The AI should teach rather than simply correct.

Example:

```text
AI Analysis

⚠ 1 possible issue

Line 12

You are using a variable before
declaring it.

Why this matters:
...

How to improve:
...

[ Show Example ]
[ Ask NARA ]
```

The system should encourage understanding.

Do not immediately replace the student's entire code.

---

# 14. ASK NARA

This is one of NARA's signature interactions.

When the user encounters an error:

```text
[ Ask NARA ]
```

The website sends the context to the server.

The server sends the relevant explanation to the NARA device.

NARA speaks the explanation.

Show:

```text
🩷 NARA is speaking...
```

The website should visually indicate that the physical device is currently responding.

---

# 15. AI TUTOR

Create an AI Tutor that feels like NARA, not a generic chatbot.

The AI Tutor should understand:

* user's grade,
* current subject,
* current lesson,
* current exercise,
* recent mistakes,
* Coding Lab context,
* learning progress.

Interface:

```text
🩷 NARA Tutor

Hi! What would you like to learn?

[ Explain more simply ]
[ Give an example ]
[ Give an analogy ]
[ Give me a practice question ]
[ Help me understand my mistake ]
```

Allow normal conversation below these shortcuts.

---

# 16. PROGRESS PAGE

Create a simple but useful learning analytics page.

Show:

```text
Overall Progress

72%

Algoritma
████████████████░░ 82%

Pemrograman
████████████░░░░░░ 65%

HTML
██████████████████ 91%

Artificial Intelligence
████████░░░░░░░░░░ 43%
```

Also show:

* completed lessons,
* practice results,
* Coding Lab activity,
* learning streak,
* strengths,
* weak areas,
* recommended next topics.

Keep the analytics understandable for students.

---

# 17. RECOMMENDATION SYSTEM

Create:

**Recommended for You**

Recommendations should use:

* education level,
* learning history,
* quiz results,
* mistakes,
* Coding Lab activity,
* current lesson.

Example:

```text
🎯 Recommended Next

You seem to need more practice
with conditional statements.

Try:

[ Review Conditional Logic ]

[ Practice ]

[ Open Coding Lab ]
```

---

# 18. PROFILE

Profile should contain:

```text
PROFILE

Name
Alex

Education Level
SMP

Grade
8

NARA Device
🟢 Connected

Learning Progress
72%

[ Edit Learning Level ]
```

Changing the learning level should synchronize with the server.

---

# 19. DEVICE MANAGEMENT

Create a dedicated NARA Device page.

Display:

```text
NARA DEVICE

🟢 Connected

NARA-001

Firmware
v1.0.0

Wi-Fi
Connected

Current Mode
Belajar

Last Sync
Just now

[ Sync ]
[ Device Settings ]
```

Potential settings:

* device name,
* volume,
* display settings,
* learning level,
* synchronization,
* firmware update,
* connection status.

Only show settings that are actually supported by the backend.

---

# 20. NARA DEVICE CONNECTION

The website should always make the IoT relationship visible but subtle.

Examples:

```text
🟢 NARA Connected
```

```text
🔵 Syncing...
```

```text
⚫ NARA Offline
```

```text
🩷 NARA is speaking...
```

Do not turn the website into a device-management dashboard.

Learning remains the primary purpose.

---

# 21. WEBSITE ↔ SERVER ↔ NARA ARCHITECTURE

Visually communicate these relationships:

### Voice AI

```text
NARA
 ↓
STT
 ↓
SERVER
 ↓
AI
 ↓
TTS
 ↓
NARA
```

### Learning

```text
WEBSITE / NARA
 ↓
SERVER
 ↓
MATERIAL DATABASE
 ↓
WEBSITE / NARA
```

### Practice

```text
WEBSITE / NARA
 ↓
SERVER
 ↓
QUESTION DATABASE / AI
 ↓
ANSWER
 ↓
EVALUATION
 ↓
PROGRESS
```

### Coding Lab

```text
WEBSITE
 ↓
CODE
 ↓
SERVER
 ↓
CODE ANALYSIS / AI
 ↓
FEEDBACK
 ↓
WEBSITE
 ↓
NARA
```

---

# 22. VISUAL DESIGN SYSTEM

The entire interface must use exactly four main colors.

## WHITE

`#FFFFFF`

## BLUE

`#4D7CFE`

## PINK

`#FF6B9D`

## BLACK

`#111111`

Approximate visual distribution:

**White — 30%**

**Blue — 25%**

**Pink — 25%**

**Black — 10%**

**Remaining 10% — combinations of these same four colors**

The remaining 10% must NOT introduce another color.

---

# 23. ABSOLUTELY NO GRADIENT

This is a strict requirement.

Do NOT use:

* linear gradients,
* radial gradients,
* mesh gradients,
* gradient text,
* gradient buttons,
* gradient backgrounds,
* gradient borders,
* color blending,
* neon color transitions.

Every element must use **solid flat colors**.

No blue-to-pink gradient.

No pink-to-white gradient.

No black-to-blue gradient.

Only solid colors.

---

# 24. NO FIFTH COLOR

Do not introduce:

* green,
* purple,
* orange,
* yellow,
* cyan,
* brown,
* beige,
* gray.

The design must remain based on:

**WHITE + BLUE + PINK + BLACK**

If visual hierarchy is required, use:

* spacing,
* typography,
* borders,
* solid color blocks,
* size,
* opacity of existing colors,
* positioning.

Do not introduce another color.

---

# 25. FLAT DESIGN

Use a modern flat UI style.

Characteristics:

* solid color surfaces,
* simple geometric elements,
* clean cards,
* strong typography,
* clear spacing,
* subtle borders,
* minimal shadows,
* no excessive visual effects.

Avoid excessive glassmorphism.

Avoid excessive 3D effects.

Avoid glowing neon effects.

Avoid photorealistic elements.

The website should feel polished and professional.

---

# 26. COLOR MEANING

Use the colors consistently.

### BLUE

Technology
Coding
Learning
Primary actions
IoT

### PINK

NARA
AI
Creativity
AI feedback
Special interactions

### BLACK

Code
Intelligence
Technical information
Typography

### WHITE

Learning
Clarity
Content
Space

This consistency should exist throughout the entire website.

---

# 27. TYPOGRAPHY

Use a modern sans-serif font.

Preferred:

* Inter
* Plus Jakarta Sans
* Manrope
* Geist

Use:

* bold headings,
* medium section titles,
* highly readable body text,
* clear metadata.

Typography must be accessible and easy to read for students.

---

# 28. NAVIGATION

Desktop:

Use a clean left sidebar.

Example:

```text
NARA

🏠 Dashboard

📚 Belajar
🧠 Latihan
💻 Coding Lab
🩷 AI Tutor
📊 Progress

────────────

NARA DEVICE
⚙ Device

────────────

👤 Profile
```

The active page should use solid Blue.

AI Tutor should have a Pink identity.

---

# 29. RESPONSIVE DESIGN

The website must work on:

* desktop,
* laptop,
* tablet,
* mobile.

Desktop:

Full sidebar + multi-column layouts.

Tablet:

Compact sidebar.

Mobile:

Bottom navigation or compact navigation.

Coding Lab should become a stacked layout:

```text
Code Editor
↓
Preview
↓
Output
↓
AI Analysis
```

Do not make mobile users horizontally scroll unnecessarily.

---

# 30. INTERACTION DESIGN

Use subtle, fast interactions:

* button hover,
* card hover,
* active navigation,
* progress animation,
* page transitions,
* loading states,
* synchronization states,
* AI thinking state.

Do not use excessive animation.

Interactions should feel responsive and educational.

---

# 31. LOADING STATES

Never display a blank screen.

Use meaningful loading states:

```text
Loading lesson...

Generating practice...

Analyzing your code...

Syncing with NARA...

NARA is thinking...
```

---

# 32. ERROR STATES

Do not expose technical errors to students.

Instead of:

```text
WebSocket error 1006
```

show:

```text
Something went wrong.

NARA couldn't connect to the server.

Check your connection and try again.

[ Retry ]
```

Technical diagnostics can exist separately for developers.

---

# 33. EMPTY STATES

Create friendly empty states.

Example:

```text
🩷

Your NARA is not connected.

Connect your device to unlock
the full NARA experience.

[ Connect NARA ]
```

---

# 34. ACCESSIBILITY

Support:

* readable text,
* strong contrast,
* keyboard navigation,
* focus states,
* accessible buttons,
* semantic HTML,
* screen readers,
* clear labels.

Do not rely only on color to communicate information.

---

# 35. DESIGN PRINCIPLE

The website should never feel like:

* a generic school LMS,
* a corporate dashboard,
* a generic ChatGPT clone,
* a children's game,
* or a simple IoT control panel.

It should feel like:

**A complete AI-powered learning ecosystem for KKA.**

The product should communicate:

**Education + AI + Coding + IoT**

---

# 36. IMPORTANT WEBSITE ↔ NARA INTERACTIONS

Throughout the website, include contextual actions such as:

**Open on NARA**

**Ask NARA**

**Send to NARA**

**Continue on NARA**

**Sync with NARA**

**Practice on NARA**

These actions should appear only where relevant.

Do not place them everywhere.

The physical NARA device should feel like a natural extension of the website.

---

# 37. MAIN USER JOURNEY

The ideal user journey is:

```text
LOGIN
 ↓
DASHBOARD
 ↓
SEE RECOMMENDATION
 ↓
OPEN MATERIAL
 ↓
LEARN
 ↓
SEND TO NARA
 ↓
CONTINUE LEARNING ON NARA
 ↓
PRACTICE
 ↓
SEE MISTAKE
 ↓
ASK NARA / AI TUTOR
 ↓
OPEN CODING LAB
 ↓
WRITE CODE
 ↓
AI ANALYZES CODE
 ↓
ASK NARA TO EXPLAIN
 ↓
PROGRESS UPDATED
 ↓
NEXT RECOMMENDATION
```

The entire experience should feel connected.

---

# 38. FINAL DESIGN GOAL

Create NARA as a **high-quality Indonesian EdTech product for KKA**.

The website should feel:

**Modern**

**Smart**

**Colorful**

**Friendly**

**Technical**

**Interactive**

**Educational**

**Professional**

Use the four-color identity consistently:

**WHITE + BLUE + PINK + BLACK**

Use **flat solid colors only**.

No gradients.

No fifth color.

No excessive effects.

No unnecessary decoration.

The most important visual impression should be:

> **NARA is a friendly AI learning companion that connects coding education, artificial intelligence, a physical IoT device, and an interactive learning website into one ecosystem.**
