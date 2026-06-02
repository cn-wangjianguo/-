#!/usr/bin/env bash
set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
SCHEMA="${SCRIPT_DIR}/../sql/schema.sql"

MYSQL_USER="${MYSQL_USER:-root}"
MYSQL_HOST="${MYSQL_HOST:-127.0.0.1}"
MYSQL_ARGS=(-h"${MYSQL_HOST}" -u"${MYSQL_USER}")
APP_DB_USER="${APP_DB_USER:-smarthome_app}"
APP_DB_PASSWORD="${APP_DB_PASSWORD:-}"

if [[ -z "${APP_DB_PASSWORD}" ]]; then
  echo "APP_DB_PASSWORD is required, for example: APP_DB_PASSWORD='your-password' ./scripts/init_db.sh" >&2
  exit 1
fi

sql_escape() {
  printf "%s" "$1" | sed "s/'/''/g"
}

APP_DB_USER_SQL="$(sql_escape "${APP_DB_USER}")"
APP_DB_PASSWORD_SQL="$(sql_escape "${APP_DB_PASSWORD}")"

tmp_defaults=""
cleanup() {
  [[ -n "${tmp_defaults}" && -f "${tmp_defaults}" ]] && rm -f "${tmp_defaults}"
}
trap cleanup EXIT

if [[ -n "${MYSQL_PASSWORD:-}" ]]; then
  tmp_defaults="$(mktemp)"
  chmod 600 "${tmp_defaults}"
  cat > "${tmp_defaults}" <<EOF
[client]
password=${MYSQL_PASSWORD}
EOF
  MYSQL_ARGS=(--defaults-extra-file="${tmp_defaults}" -h"${MYSQL_HOST}" -u"${MYSQL_USER}")
fi

mysql "${MYSQL_ARGS[@]}" < "${SCHEMA}"

mysql "${MYSQL_ARGS[@]}" <<SQL
CREATE USER IF NOT EXISTS '${APP_DB_USER_SQL}'@'localhost' IDENTIFIED BY '${APP_DB_PASSWORD_SQL}';
CREATE USER IF NOT EXISTS '${APP_DB_USER_SQL}'@'127.0.0.1' IDENTIFIED BY '${APP_DB_PASSWORD_SQL}';
GRANT ALL PRIVILEGES ON smarthome_app.* TO '${APP_DB_USER_SQL}'@'localhost';
GRANT ALL PRIVILEGES ON smarthome_app.* TO '${APP_DB_USER_SQL}'@'127.0.0.1';
FLUSH PRIVILEGES;
SQL

echo "database smarthome_app initialized"
