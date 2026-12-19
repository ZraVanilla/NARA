---
AIGC:
    Label: "1"
    ContentProducer: 001191440300708461136T1XGW3
    ProduceID: 75ef37609f132bd72ab028fb7bf4c9d2_0bed5bbe955a11f1b6b5525400287e28
    ReservedCode1: YUWMsrl+e+ZURFnKgb8I4olvyIIECoMvCzkIphChfVFXWGJQKpSkS9FZY0HEuCCgJGXPriSGDo2ZmzDbQDTO9ulozcn2M+YH/N19qPrS3/cfMUCXMsGuQJGBImWIhv2PucYvTimW69Zk5irBySjgrxthJc2qdipaKjoi+KwifubYH8Jg8T438m5rhjU=
    ContentPropagator: 001191440300708461136T1XGW3
    PropagateID: 75ef37609f132bd72ab028fb7bf4c9d2_0bed5bbe955a11f1b6b5525400287e28
    ReservedCode2: YUWMsrl+e+ZURFnKgb8I4olvyIIECoMvCzkIphChfVFXWGJQKpSkS9FZY0HEuCCgJGXPriSGDo2ZmzDbQDTO9ulozcn2M+YH/N19qPrS3/cfMUCXMsGuQJGBImWIhv2PucYvTimW69Zk5irBySjgrxthJc2qdipaKjoi+KwifubYH8Jg8T438m5rhjU=
---



# NARA Server

Backend server untuk ekosistem pembelajaran NARA.

## Tech Stack

- Python 3.12 + FastAPI
- PostgreSQL 16
- Redis 7
- HiveMQ MQTT (Docker)
- Docker Compose

## Quick Start

```bash
# Copy environment config
cp .env.example .env

# Edit .env with your API keys

# Start all services (API, PostgreSQL, Redis, HiveMQ)
docker compose up -d

# API docs at http://localhost:8000/docs
```

## Buku rujukan di website

Halaman **Belajar → Buku rujukan** memakai PDF di folder `materi/`. Jalankan
`docker compose up -d --build nara-api` agar image API menyertakan Poppler.
Compose memasang `../materi` sebagai volume baca-saja. Jika PDF disimpan di
lokasi lain pada host, atur `NARA_BOOKS_HOST_DIR` ke direktori itu. Untuk
server yang berjalan tanpa Docker, pasang Poppler dan gunakan
`NARA_MATERI_DIR` jika lokasi PDF berbeda dari folder proyek.

## Project Structure

```
nara-server/
├── app/
│   ├── main.py              # FastAPI app entry point
│   ├── core/                 # Config, database, security
│   ├── auth/                 # Authentication & user models
│   ├── users/                # User management
│   ├── education/            # Education levels
│   ├── materials/            # Learning materials
│   ├── progress/             # Learning progress
│   ├── practice/             # Practice exercises
│   ├── coding/               # Coding Lab + sandbox
│   ├── ai/                   # AI service abstraction
│   ├── devices/              # NARA IoT device management
│   ├── mqtt/                 # MQTT service
│   ├── websocket/            # Real-time WebSocket
│   ├── notifications/        # User notifications
│   └── admin/                # Admin endpoints
├── migrations/               # Alembic migrations
├── tests/                    # Unit & integration tests
├── docker/                   # Docker configs
├── docker-compose.yml
├── Dockerfile
├── requirements.txt
└── .env.example
```

## API Endpoints

### Health
| Method | Endpoint | Auth |
|--------|----------|------|
| GET | `/health` | Public |
| GET | `/health/live` | Public |
| GET | `/health/ready` | Public |

### Auth
| Method | Endpoint | Auth |
|--------|----------|------|
| POST | `/api/v1/auth/register` | Public |
| POST | `/api/v1/auth/login` | Public |
| POST | `/api/v1/auth/refresh` | Public |
| POST | `/api/v1/auth/logout` | Bearer |
| GET | `/api/v1/auth/me` | Bearer |
| PATCH | `/api/v1/auth/me` | Bearer |
| POST | `/api/v1/auth/change-password` | Bearer |
| POST | `/api/v1/auth/reset-password` | Public |
| POST | `/api/v1/auth/reset-password/confirm` | Public |

### Users (Admin only)
| Method | Endpoint | Auth |
|--------|----------|------|
| GET | `/api/v1/users` | Bearer (admin) |
| POST | `/api/v1/users` | Bearer (admin) |
| GET | `/api/v1/users/{id}` | Bearer (admin) |
| PATCH | `/api/v1/users/{id}` | Bearer (admin) |
| DELETE | `/api/v1/users/{id}` | Bearer (admin) |

### Learning Content
| Method | Endpoint | Auth |
|--------|----------|------|
| GET | `/api/v1/materials` | Bearer |
| GET | `/api/v1/materials/by-level?education_level=SD-5` | Bearer |
| GET | `/api/v1/materials/subjects` | Bearer |
| GET | `/api/v1/materials/{id}` | Bearer |

### Progress
| Method | Endpoint | Auth |
|--------|----------|------|
| GET | `/api/v1/progress/summary` | Bearer |
| GET | `/api/v1/progress?subject=informatika` | Bearer |
| POST | `/api/v1/progress/start` | Bearer |
| PATCH | `/api/v1/progress/{material_id}` | Bearer |

## Environment Variables

See `.env.example` for all required variables.

Key variables:
- `DATABASE_URL` — PostgreSQL connection string
- `REDIS_URL` — Redis connection string
- `JWT_SECRET` — Secret for JWT signing
- `AI_API_KEY` — AI provider API key
- `MQTT_HOST` / `MQTT_PORT` — HiveMQ broker config
- `PUBLIC_API_URL` — Public ngrok URL for ESP32 & website access
- `CODING_LAB_EXECUTION_ENABLED` — Defaults to `false`. Enabling it runs learner-submitted code in a local subprocess, which is not a production-grade security boundary; only enable it in an isolated, trusted environment.
*（内容由AI生成，仅供参考）*
*（内容由AI生成，仅供参考）*
