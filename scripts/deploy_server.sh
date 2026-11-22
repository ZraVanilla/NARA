#!/usr/bin/env bash
set -euo pipefail

# One-click deployment script for NARA (Backend + Website) to remote server zra@zra
REMOTE_HOST="${NARA_REMOTE_HOST:-zra@zra}"
REMOTE_DIR="${NARA_REMOTE_DIR:-/home/zra/nara-server}"
PUBLIC_URL="${NARA_PUBLIC_URL:-https://nara.my.id}"
REPO_ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
SKIP_BUILD="${SKIP_BUILD:-0}"

echo "=========================================="
echo "  NARA Deploy -> ${REMOTE_HOST}:${REMOTE_DIR}"
echo "=========================================="

# 1. Build website locally
if [ "$SKIP_BUILD" != "1" ]; then
  echo "[1/6] Building website..."
  (cd "${REPO_ROOT}/website" && npm run build)
else
  echo "[1/6] Skipping website build (SKIP_BUILD=1)"
fi

# 2. Backup PostgreSQL on remote server (keep latest 7 backups)
echo "[2/6] Creating PostgreSQL backup on ${REMOTE_HOST}..."
ssh -o BatchMode=yes "${REMOTE_HOST}" "
  mkdir -p ~/backups/nara-db &&
  TS=\$(date +%Y%m%d_%H%M%S) &&
  docker exec nara-postgres pg_dump -U nara -d nara | gzip > ~/backups/nara-db/nara_\${TS}.sql.gz &&
  ls -1t ~/backups/nara-db/nara_*.sql.gz | tail -n +8 | xargs -r rm -f &&
  echo \"Backup saved: ~/backups/nara-db/nara_\${TS}.sql.gz\"
"

# 3. Sync backend app/, migrations/, seeds/, Dockerfile, docker-compose.yml
echo "[3/6] Syncing backend app, seeds & docker config..."
tar --exclude='__pycache__' --exclude='*.pyc' -C "${REPO_ROOT}/nara-server" -czf - \
  migrations seeds Dockerfile docker-compose.yml | \
  ssh -o BatchMode=yes "${REMOTE_HOST}" "
    mkdir -p '${REMOTE_DIR}/migrations' '${REMOTE_DIR}/seeds' &&
    tar -C '${REMOTE_DIR}' -xzf -
  "

tar --exclude='__pycache__' --exclude='*.pyc' -C "${REPO_ROOT}/nara-server/app" -czf - . | \
  ssh -o BatchMode=yes "${REMOTE_HOST}" "
    rm -rf '${REMOTE_DIR}/app_staging' &&
    mkdir -p '${REMOTE_DIR}/app_staging' &&
    tar -C '${REMOTE_DIR}/app_staging' -xzf - &&
    rm -rf '${REMOTE_DIR}/app' &&
    mv '${REMOTE_DIR}/app_staging' '${REMOTE_DIR}/app'
  "

# 4. Sync built website static bundle
echo "[4/6] Syncing website/dist -> ${REMOTE_DIR}/static/website..."
tar -C "${REPO_ROOT}/website/dist" -czf - . | \
  ssh -o BatchMode=yes "${REMOTE_HOST}" "
    rm -rf '${REMOTE_DIR}/static/website_staging' &&
    mkdir -p '${REMOTE_DIR}/static/website_staging' '${REMOTE_DIR}/static/tts' &&
    tar -C '${REMOTE_DIR}/static/website_staging' -xzf - &&
    rm -rf '${REMOTE_DIR}/static/website' &&
    mv '${REMOTE_DIR}/static/website_staging' '${REMOTE_DIR}/static/website'
  "

# 5. Apply Docker Compose updates & Alembic migrations
echo "[5/6] Recreating containers & running Alembic migrations..."
ssh -o BatchMode=yes "${REMOTE_HOST}" "
  cd '${REMOTE_DIR}' &&
  docker compose up -d postgres redis hivemq &&
  docker compose up -d --force-recreate nara-api &&
  for i in \$(seq 1 20); do
    if curl -sf http://localhost:8000/health/ready >/dev/null 2>&1; then
      break
    fi
    sleep 2
  done &&
  docker exec nara-api alembic upgrade head || true
"

# 6. Run post-deploy verification
echo "[6/6] Running smoke test against ${PUBLIC_URL}..."
"${REPO_ROOT}/scripts/smoke_test.sh" "${PUBLIC_URL}"

echo "=========================================="
echo "  Deploy selesai!"
echo "=========================================="
