#!/usr/bin/env bash
set -euo pipefail

BASE_URL="${1:-https://nara.my.id}"
echo "Testing NARA at ${BASE_URL}..."

check_endpoint() {
  local path="$1"
  local expected="${2:-200}"
  local code
  code="$(curl -sS -o /dev/null -w '%{http_code}' -m 10 "${BASE_URL}${path}")"
  if [ "$code" != "$expected" ]; then
    echo "FAIL: GET ${path} -> HTTP ${code} (expected ${expected})"
    exit 1
  fi
  echo "OK:   GET ${path} -> HTTP ${code}"
}

check_endpoint "/health" 200
check_endpoint "/health/ready" 200
check_endpoint "/" 200
check_endpoint "/favicon.ico" 200
check_endpoint "/openapi.json" 200
check_endpoint "/api/v1/auth/google/config" 200

echo "Health ready payload:"
curl -sS -m 10 "${BASE_URL}/health/ready"
echo ""
