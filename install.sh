#!/usr/bin/env bash
set -euo pipefail

REPO_RAW="${NIGHTCAP_VPN_RAW:-https://raw.githubusercontent.com/popglitchx/nightcap-vpn/main}"
BIN_DIR="${NIGHTCAP_VPN_BIN_DIR:-$HOME/.local/bin}"
BIN_PATH="${BIN_DIR}/nightcap-vpn"

command -v curl >/dev/null 2>&1 || {
    printf 'install.sh: curl is required\n' >&2
    exit 1
}

mkdir -p "$BIN_DIR"
tmp="$(mktemp "${BIN_DIR}/.nightcap-vpn.XXXXXX")"
trap 'rm -f -- "$tmp"' EXIT
curl -fsSL "$REPO_RAW/nightcap-vpn" -o "$tmp"
chmod 755 "$tmp"
mv "$tmp" "$BIN_PATH"
trap - EXIT

exec "$BIN_PATH" install "$@"
