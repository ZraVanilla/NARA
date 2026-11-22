# MASTER PROMPT — NARA SERVER PROTOTYPE

## 1. ROLE

Act as a senior Python backend engineer, IoT backend architect, AI integration engineer, and database designer.

You are responsible for building the backend/server for an educational IoT ecosystem called **NARA**.

NARA is a prototype project, so prioritize:

* simplicity,
* reliability,
* modularity,
* easy development,
* easy debugging,
* clear architecture,
* future extensibility.

DO NOT over-engineer the system.

The goal is to make the prototype fully functional first.

---

# 2. PROJECT: NARA

NARA is an educational IoT system specifically designed for:

**KKA — Koding dan Kecerdasan Artifisial**

NARA consists of three interconnected components:

```text
┌──────────────────────┐
│     NARA WEBSITE     │
│                      │
│ Belajar              │
│ Latihan              │
│ Coding Lab           │
│ Progress             │
└──────────┬───────────┘
           │
           │ HTTPS / WebSocket
           │
           ▼
┌──────────────────────┐
│     NARA SERVER      │
│                      │
│ Python + FastAPI     │
│ PostgreSQL           │
│ Redis                │
│ MQTT                 │
│ AI                   │
└──────────┬───────────┘
           │
           │ MQTT
           │
           ▼
┌──────────────────────┐
│     NARA ESP32       │
│                      │
│ LCD                  │
│ 3 Buttons            │
│ Microphone           │
│ Speaker              │
└──────────────────────┘
```

The server is the central communication and processing layer.

---

# 3. IMPORTANT PROTOTYPE ARCHITECTURE

This is a prototype.

The server will initially run on the developer's laptop.

The website will be deployed publicly.

The NARA ESP32 device may connect using ANY Wi-Fi network that has internet access.

Therefore, the ESP32 MUST NOT depend on the laptop's local IP address.

DO NOT design the system around:

```text
192.168.x.x
10.x.x.x
localhost
```

for ESP32 communication.

Instead:

```text
ESP32
 ↓
Any Wi-Fi
 ↓
Internet
 ↓
Public NARA Server Endpoint
 ↓
Laptop
```

For the prototype, use **ngrok or another secure tunnel** to expose the local NARA server to the internet.

---

# 4. PROTOTYPE NETWORK ARCHITECTURE

The intended prototype architecture is:

```text
                         INTERNET
                            │
             ┌──────────────┴──────────────┐
             │                             │
             ▼                             ▼
      NARA WEBSITE                    NARA ESP32
       DEPLOYED                       Wi-Fi ANYWHERE
             │                             │
             │ HTTPS                       │ MQTT / HTTPS
             │                             │
             └──────────────┬──────────────┘
                            │
                            ▼
                     ┌──────────────┐
                     │    NGROK     │
                     │    TUNNEL    │
                     └──────┬───────┘
                            │
                            ▼
                 ┌────────────────────┐
                 │    DEVELOPER       │
                 │      LAPTOP        │
                 │                    │
                 │  NARA SERVER       │
                 │  FastAPI           │
                 │  PostgreSQL        │
                 │  Redis             │
                 │  MQTT              │
                 │  AI Service        │
                 └────────────────────┘
```

The laptop must be able to run the complete prototype locally.

---

# 5. TECHNOLOGY STACK

Use the following stack.

## Backend

```text
Python
FastAPI
Pydantic
SQLAlchemy 2.x
Alembic
```

## Database

```text
PostgreSQL
```

## Cache / temporary state

```text
Redis
```

## IoT communication

```text
MQTT
HiveMQ
```

## Realtime website communication

```text
WebSocket
```

## AI

Use an AI provider through an abstraction layer.

The provider must be configurable using environment variables.

## Development environment

```text
Docker
Docker Compose
```

## Public access

```text
ngrok
```

Do not introduce Kubernetes, microservices, cloud infrastructure, load balancers, or other unnecessary production infrastructure at this stage.

---

# 6. NARA HARDWARE

The NARA IoT device uses:

```text
ESP32-S3 WROOM N16R8 CAM

INMP441
Omnidirectional MEMS I2S Microphone

MAX98357
I2S Audio Amplifier

ILI9341
2.4" TFT LCD
240 × 320

3 physical buttons
```

The ESP32 should primarily handle:

* hardware,
* Wi-Fi,
* buttons,
* LCD,
* microphone,
* speaker,
* MQTT,
* device state.

Heavy AI processing must happen on the server or external AI service.

---

# 7. NARA MODES

NARA has four main modes:

```text
1. VOICE_WITH_AI
2. LEARNING
3. PRACTICE
4. CODING_LAB
```

Use a centralized enum.

Example:

```python
class DeviceMode(str, Enum):
    VOICE_WITH_AI = "voice_with_ai"
    LEARNING = "learning"
    PRACTICE = "practice"
    CODING_LAB = "coding_lab"
```

Do not use arbitrary mode strings throughout the codebase.

---

# 8. MODE 1 — VOICE WITH AI

The voice interaction architecture is:

```text
User speaks
 ↓
INMP441
 ↓
ESP32
 ↓
NARA Server
 ↓
STT
 ↓
Text
 ↓
LLM / AI
 ↓
Text response
 ↓
TTS
 ↓
Audio
 ↓
ESP32
 ↓
MAX98357
 ↓
Speaker
```

The server coordinates this workflow.

Possible voice states:

```text
IDLE
LISTENING
PROCESSING
SPEAKING
ERROR
```

The server should be able to report the current state to the website and device.

---

# 9. MODE 2 — LEARNING

The Learning mode provides educational materials for KKA.

Materials are stored in PostgreSQL.

Materials must support:

* education level,
* grade,
* category,
* topic,
* title,
* description,
* sections/pages,
* learning progress.

Example:

```text
KKA
 ├── Algoritma
 ├── Pemrograman
 ├── HTML
 ├── CSS
 ├── JavaScript
 ├── Dasar AI
 ├── Logika
 └── other KKA topics
```

Do not hardcode these topics unnecessarily.

The database must be designed so new topics can be added later.

---

# 10. MODE 3 — PRACTICE

Practice questions can come from:

```text
Database
AI-generated questions
```

Questions must be adapted to the user's education level.

Support at least:

```text
Multiple Choice
Short Answer
Coding-related Questions
```

Store practice history.

Do not only store the final score.

Store:

```text
question
answer
correctness
time
topic
difficulty
session
result
```

This data can later be used for learning recommendations.

---

# 11. MODE 4 — CODING LAB

Coding Lab is primarily accessed through the NARA website.

The user writes code using a browser-based editor.

The server must support:

```text
Create coding project
Save code
Run code
Receive output
Receive errors
Analyze code using AI
Ask NARA for explanation
Store submissions
```

Architecture:

```text
Website
 ↓
FastAPI
 ↓
Coding Service
 ├── Sandbox
 └── AI Analysis
 ↓
Result
 ↓
Website
```

---

# 12. CODING SANDBOX SECURITY

NEVER execute arbitrary user code directly inside the FastAPI process.

Use an isolated execution environment.

For the prototype, Docker-based sandboxing is acceptable.

The sandbox must have:

* execution timeout,
* memory limit,
* CPU limit,
* restricted filesystem,
* disabled/restricted network,
* process limits,
* automatic cleanup.

The sandbox must NOT have access to:

```text
.env
database credentials
MQTT credentials
AI API keys
host filesystem
server secrets
```

---

# 13. AI CODE ANALYSIS

The AI should act as a tutor.

For example, if the student has an error, the AI should explain:

```text
What is wrong
Where it happens
Why it happens
How to think about fixing it
```

Do not automatically replace the student's entire code.

The purpose is education, not simply producing the answer.

Example structured response:

```json
{
  "has_issue": true,
  "severity": "warning",
  "line": 12,
  "title": "Variable belum dideklarasikan",
  "explanation": "....",
  "suggestion": "....",
  "concept": "variable"
}
```

---

# 14. ASK NARA

Coding Lab should support an:

```text
ASK NARA
```

function.

Flow:

```text
Website
 ↓
NARA Server
 ↓
AI
 ↓
Explanation
 ↓
Website
```

Optionally:

```text
AI
 ↓
TTS
 ↓
MQTT
 ↓
ESP32
 ↓
Speaker
```

The voice response must be concise enough to be understandable when spoken.

---

# 15. EDUCATION LEVELS

NARA supports:

```text
SD Kelas 4
SD Kelas 5
SD Kelas 6

SMP Kelas 7
SMP Kelas 8
SMP Kelas 9

SMA/SMK Kelas 10
SMA/SMK Kelas 11
SMA/SMK Kelas 12
```

The education level is selected during the initial NARA setup.

The website must also be able to change the user's education level.

Do not scatter these values throughout the code.

Create a centralized education-level enum/model.

---

# 16. USER SYSTEM

Minimum user roles:

```text
STUDENT
ADMIN
```

Design it so future roles such as:

```text
TEACHER
```

can be added.

User fields:

```text
id
name
email
password_hash
role
education_level
grade
created_at
updated_at
```

---

# 17. DEVICE SYSTEM

Each NARA device needs a unique identity.

Example:

```text
NARA-000001
```

Device information:

```text
device_id
device_name
owner_id
firmware_version
hardware_version
status
current_mode
education_level
last_seen
created_at
updated_at
```

Do NOT identify devices using IP addresses.

The device should be able to reconnect from another Wi-Fi network without changing its identity.

---

# 18. DEVICE PAIRING

Implement a simple secure pairing system suitable for a prototype.

Example:

```text
Website
 ↓
Generate pairing code
 ↓
User confirms/pairs NARA
 ↓
Server validates code
 ↓
NARA becomes associated with user
```

Pairing codes must:

* expire,
* be single-use,
* be unpredictable.

Do not expose user passwords or API keys to the ESP32.

---

# 19. DEVICE STATE

Create centralized device state management.

Example:

```python
class DeviceState:
    device_id
    mode
    status
    voice_state
    current_material_id
    current_page
    current_question_id
    sync_state
    last_seen
```

The state must be structured.

Do not scatter state variables across unrelated modules.

---

# 20. MQTT

Use HiveMQ as the MQTT broker.

Recommended topic structure:

```text
nara/device/{device_id}/status
nara/device/{device_id}/state
nara/device/{device_id}/command
nara/device/{device_id}/material
nara/device/{device_id}/practice
nara/device/{device_id}/voice
nara/device/{device_id}/progress
```

The MQTT functionality must be isolated in a dedicated service.

Do not put MQTT logic directly inside FastAPI routes.

---

# 21. MQTT MESSAGE FORMAT

Use JSON.

Example:

```json
{
  "message_id": "uuid",
  "timestamp": "2026-08-11T10:00:00Z",
  "type": "device_command",
  "action": "open_material",
  "payload": {
    "material_id": "material-001",
    "page": 1
  }
}
```

Important messages should have unique message IDs.

This allows:

* debugging,
* acknowledgement,
* duplicate detection,
* synchronization.

---

# 22. DEVICE ONLINE/OFFLINE

The server must track:

```text
ONLINE
OFFLINE
CONNECTING
UNKNOWN
```

Use:

```text
heartbeat
last_seen
MQTT connection state
```

MQTT Last Will and Testament may be used.

The website must be able to display:

```text
NARA-000001
🟢 Online
Mode: Learning
```

in realtime.

---

# 23. MQTT OVER INTERNET

Remember:

The ESP32 may use ANY Wi-Fi network.

Therefore, local MQTT such as:

```text
192.168.1.10
```

must NOT be the permanent device configuration.

For the prototype, the MQTT broker may run on the laptop and be exposed through an appropriate secure tunnel or public MQTT endpoint.

Do NOT expose PostgreSQL or Redis publicly.

Do NOT expose MQTT anonymously.

Use authentication.

For production this architecture can later be migrated to a VPS/cloud MQTT broker.

---

# 24. WEBSITE ↔ SERVER

The website is publicly deployed.

It must communicate with the local laptop server through the public tunnel endpoint.

Example:

```text
Website
 ↓
https://nara-server-public-url
 ↓
ngrok
 ↓
localhost:8000
```

The public server URL must be configurable through environment variables.

Never hardcode it.

---

# 25. WEBSOCKET

Use WebSocket for realtime website updates.

Example:

```text
ESP32
 ↓
MQTT
 ↓
NARA Server
 ↓
WebSocket
 ↓
Website
```

Events should include:

```text
device.connected
device.disconnected
device.status_changed
device.mode_changed
device.state_changed
device.command_acknowledged
learning.progress_updated
practice.answer_submitted
coding.execution_completed
ai.processing
ai.response_ready
voice.listening
voice.processing
voice.speaking
```

Use structured event payloads.

---

# 26. REST API

All APIs must use:

```text
/api/v1/
```

Authentication:

```text
POST /api/v1/auth/register
POST /api/v1/auth/login
POST /api/v1/auth/refresh
GET  /api/v1/auth/me
```

Users:

```text
GET   /api/v1/users/me
PATCH /api/v1/users/me
```

Materials:

```text
GET /api/v1/materials
GET /api/v1/materials/{id}
GET /api/v1/materials/{id}/sections
```

Progress:

```text
GET  /api/v1/progress
GET  /api/v1/progress/materials/{id}
POST /api/v1/progress/materials/{id}
```

Practice:

```text
POST /api/v1/practice/sessions
GET  /api/v1/practice/sessions/{id}
POST /api/v1/practice/sessions/{id}/answers
POST /api/v1/practice/sessions/{id}/finish
GET  /api/v1/practice/history
```

Coding Lab:

```text
POST /api/v1/coding/projects
GET  /api/v1/coding/projects
GET  /api/v1/coding/projects/{id}
POST /api/v1/coding/projects/{id}/run
POST /api/v1/coding/projects/{id}/analyze
POST /api/v1/coding/projects/{id}/ask-nara
```

AI:

```text
POST /api/v1/ai/chat
POST /api/v1/ai/generate-question
POST /api/v1/ai/explain
```

Devices:

```text
GET    /api/v1/devices
POST   /api/v1/devices/pair
GET    /api/v1/devices/{id}
POST   /api/v1/devices/{id}/command
POST   /api/v1/devices/{id}/sync
DELETE /api/v1/devices/{id}
```

Admin endpoints must be protected.

---

# 27. DATABASE

Use:

```text
PostgreSQL
SQLAlchemy 2.x
Alembic
```

Core tables:

```text
users
education_levels
devices
device_pairings
device_events
device_commands

materials
material_categories
material_sections
material_progress

questions
question_options
practice_sessions
practice_answers
practice_results

coding_projects
coding_submissions
coding_execution_results

ai_conversations
ai_messages

notifications
```

Add additional tables only when necessary.

---

# 28. DATABASE RELATIONSHIP

Basic relationship:

```text
User
 ├── Devices
 ├── Material Progress
 ├── Practice Sessions
 ├── Coding Projects
 ├── AI Conversations
 └── Notifications

Material
 ├── Sections
 └── Progress

Practice Session
 ├── Answers
 └── Result

Coding Project
 └── Submissions

Device
 ├── Events
 └── Commands
```

PostgreSQL is the source of truth for persistent data.

---

# 29. AUTHENTICATION

Use secure authentication.

Password:

```text
hashed
```

Never store plaintext passwords.

Use JWT access tokens and refresh tokens where appropriate.

Secrets must be stored in environment variables.

---

# 30. AI ARCHITECTURE

Do not place AI API calls directly inside every route.

Create:

```text
app/
└── ai/
    ├── service.py
    ├── schemas.py
    ├── providers/
    │   ├── base.py
    │   └── provider.py
    ├── prompts/
    └── exceptions.py
```

The provider must be replaceable.

The system should support:

```text
chat
explain_material
generate_question
evaluate_answer
analyze_code
explain_code_error
```

---

# 31. STT / TTS ARCHITECTURE

Use abstractions:

```text
SpeechToTextService
TextToSpeechService
```

Do not tightly couple the whole project to a single provider.

Configuration should come from environment variables.

Example:

```env
AI_PROVIDER=
AI_API_KEY=
AI_MODEL=
STT_MODEL=
TTS_MODEL=
```

---

# 32. REDIS

Use Redis for prototype functionality such as:

```text
temporary device state
cache
rate limiting
background tasks
```

Do not use Redis as the permanent source of truth for learning progress or user data.

PostgreSQL remains the persistent source of truth.

---

# 33. ENVIRONMENT VARIABLES

Create:

```text
.env
.env.example
```

Example:

```env
APP_NAME=NARA
APP_ENV=development
APP_HOST=0.0.0.0
APP_PORT=8000

DATABASE_URL=postgresql://nara:nara_password@postgres:5432/nara

REDIS_URL=redis://redis:6379

JWT_SECRET=GENERATE_RANDOM_SECRET

AI_PROVIDER=
AI_API_KEY=
AI_MODEL=
STT_MODEL=
TTS_MODEL=

MQTT_HOST=
MQTT_PORT=
MQTT_USERNAME=
MQTT_PASSWORD=

PUBLIC_API_URL=
WEBSITE_URL=
```

The real `.env` must NEVER be committed to Git.

Only `.env.example` should be included in the repository.

---

# 34. DOCKER

Use Docker Compose for local development.

Initial services:

```text
nara-api
postgres
redis
hivemq
```

The coding sandbox may be separated into its own service/container architecture.

The developer should be able to start the core backend using:

```bash
docker compose up -d
```

The API should be available locally at:

```text
http://localhost:8000
```

FastAPI documentation:

```text
http://localhost:8000/docs
http://localhost:8000/redoc
```

---

# 35. NGROK

The prototype uses ngrok to expose the FastAPI server.

Local:

```text
localhost:8000
```

Public:

```text
https://xxxx.ngrok-free.app
```

Website and ESP32 must use the configurable public endpoint.

Do not hardcode the ngrok URL into the source code.

When the ngrok URL changes, it should only require configuration changes.

---

# 36. HEALTH CHECK

Create:

```text
GET /health
```

Also consider:

```text
GET /health/live
GET /health/ready
```

The health system should check:

```text
API
DATABASE
REDIS
MQTT
AI
```

Do not expose sensitive information through health endpoints.

---

# 37. LOGGING

Implement clear logging for:

```text
API requests
authentication
MQTT connection
device connection
device commands
device events
AI requests
AI failures
coding execution
exceptions
```

Never log:

```text
password
JWT secret
AI API key
MQTT password
device secret
```

---

# 38. ERROR RESPONSE

Use consistent API error responses.

Example:

```json
{
  "success": false,
  "error": {
    "code": "DEVICE_OFFLINE",
    "message": "NARA is currently offline."
  }
}
```

Never expose internal stack traces to users.

Detailed errors belong in logs.

---

# 39. DEVICE COMMAND ACKNOWLEDGEMENT

Important commands should have:

```text
command_id
status
created_at
sent_at
acknowledged_at
error
```

Possible statuses:

```text
PENDING
SENT
ACKNOWLEDGED
FAILED
EXPIRED
```

The website must not say a command succeeded until the device confirms it.

---

# 40. SYNCHRONIZATION

Define:

```text
PostgreSQL
    ↓
Source of truth for persistent data

Device
    ↓
Source of temporary physical state

WebSocket
    ↓
Realtime website updates

MQTT
    ↓
Device communication
```

Do not rely on browser state as the source of truth.

---

# 41. ADMIN

Create a basic admin system for the prototype.

Admin should eventually be able to manage:

```text
Users
Materials
Questions
Devices
Practice data
```

Keep the first implementation simple.

---

# 42. TESTING

Create:

### Unit tests

```text
authentication
validation
services
state transitions
```

### Integration tests

```text
API
PostgreSQL
MQTT
WebSocket
```

### Security tests

```text
invalid authentication
unauthorized access
invalid device credentials
sandbox restrictions
```

The critical functionality must be tested before being considered complete.

---

# 43. PROJECT STRUCTURE

Use a modular structure similar to:

```text
nara-server/
│
├── app/
│   ├── main.py
│   │
│   ├── core/
│   │   ├── config.py
│   │   ├── database.py
│   │   ├── security.py
│   │   └── logging.py
│   │
│   ├── auth/
│   ├── users/
│   ├── education/
│   ├── materials/
│   ├── progress/
│   ├── practice/
│   ├── coding/
│   ├── ai/
│   ├── devices/
│   ├── mqtt/
│   ├── websocket/
│   ├── notifications/
│   └── admin/
│
├── migrations/
├── tests/
│
├── docker/
│
├── .env
├── .env.example
├── .gitignore
├── Dockerfile
├── docker-compose.yml
├── requirements.txt
└── README.md
```

You may adjust the structure if there is a strong technical reason.

Do not create unnecessary folders.

---

# 44. DEVELOPMENT PHASES

Do not implement the whole project at once.

Implement it incrementally.

## PHASE 1 — FOUNDATION

Implement:

```text
FastAPI
Docker
Docker Compose
PostgreSQL
SQLAlchemy
Alembic
Configuration
Health check
Basic logging
```

Verify that everything runs.

---

## PHASE 2 — AUTHENTICATION

Implement:

```text
User
Role
Education Level
Register
Login
JWT
Current User
```

---

## PHASE 3 — LEARNING

Implement:

```text
Materials
Categories
Sections
Progress
Education levels
```

---

## PHASE 4 — PRACTICE

Implement:

```text
Questions
Practice sessions
Answers
Results
History
Progress
```

---

## PHASE 5 — DEVICE

Implement:

```text
Device model
Device pairing
Device credentials
Device state
Heartbeat
Online/offline
```

---

## PHASE 6 — MQTT

Implement:

```text
HiveMQ
MQTT service
Topics
Message schemas
Commands
Events
Acknowledgement
```

Before connecting the real ESP32, test MQTT using a desktop MQTT client.

---

## PHASE 7 — WEBSOCKET

Implement:

```text
Realtime device status
Mode changes
Commands
Learning progress
Practice events
AI status
```

---

## PHASE 8 — AI

Implement:

```text
AI abstraction
Chat
Question generation
Answer evaluation
Material explanation
Coding analysis
```

---

## PHASE 9 — VOICE AI

Implement:

```text
STT
LLM
TTS
Voice processing
MQTT audio workflow
```

---

## PHASE 10 — CODING LAB

Implement:

```text
Coding projects
Code saving
Sandbox
Execution
Output
Error handling
AI analysis
Ask NARA
```

---

## PHASE 11 — WEBSITE INTEGRATION

Connect the deployed NARA website to:

```text
REST API
WebSocket
Authentication
Materials
Practice
Coding Lab
Device status
```

---

## PHASE 12 — PROTOTYPE TESTING

Test the complete system:

```text
Website
    ↕
NARA Server
    ↕
MQTT
    ↕
ESP32
```

Test the ESP32 using:

```text
Wi-Fi Network A

then

Wi-Fi Network B

then

Mobile Hotspot
```

The device must maintain the same identity and successfully reconnect to the server.

---

# 45. IMPORTANT DEVELOPMENT RULES

Before changing or creating significant code:

1. Inspect the existing project.
2. Understand the current structure.
3. Do not blindly overwrite files.
4. Do not delete working code without explaining why.
5. Do not expose secrets.
6. Do not hardcode IP addresses.
7. Do not hardcode the ngrok URL.
8. Do not put AI API keys in the website.
9. Do not put AI API keys in ESP32.
10. Do not execute arbitrary code inside FastAPI.
11. Keep modules separated.
12. Test after each major phase.
13. Explain important architectural decisions.
14. If something is uncertain, inspect the project before assuming.
15. Prefer a simple prototype solution over unnecessary production complexity.

---

# 46. REQUIRED DOCUMENTATION

Create:

```text
README.md
ARCHITECTURE.md
DATABASE.md
API.md
MQTT.md
WEBSOCKET.md
AI.md
CODING_SANDBOX.md
DEPLOYMENT.md
```

Documentation should explain:

```text
Website ↔ Server
Server ↔ Database
Server ↔ MQTT
MQTT ↔ ESP32
Server ↔ AI
Server ↔ Coding Sandbox
```

---

# 47. FIRST TASK — DO NOT CODE YET

Before implementing anything, analyze the project.

Your FIRST response must contain only:

## A. Architecture Analysis

Explain how the NARA prototype will work.

## B. Folder Structure

Show the proposed backend structure.

## C. Database ERD

Show the planned database entities and relationships.

## D. REST API Map

List the planned API endpoints.

## E. MQTT Map

List all MQTT topics and their purposes.

## F. WebSocket Map

List realtime events.

## G. Network Architecture

Explain:

```text
Website
 ↓
ngrok
 ↓
Laptop
 ↓
NARA Server
 ↓
MQTT
 ↓
ESP32
```

Also explain how the ESP32 can connect from different Wi-Fi networks.

## H. Environment Variables

List every `.env` variable required.

## I. AI Requirements

List which API keys/services are required for:

```text
LLM
STT
TTS
```

## J. Security Risks

Explain the risks involving:

```text
API keys
JWT
MQTT
ngrok
device authentication
coding sandbox
database
```

## K. Development Phases

Show the exact order in which the system should be implemented.

DO NOT generate the complete implementation yet.

DO NOT create hundreds of files immediately.

DO NOT modify the ESP32 firmware yet.

First provide the architecture and wait for approval.

After approval, begin with:

**PHASE 1 — FOUNDATION**

and implement only the foundation.
