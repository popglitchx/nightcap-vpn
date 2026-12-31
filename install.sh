#!/usr/bin/env bash
set -euo pipefail

REPO_RAW="${NIGHTCAP_VPN_RAW:-https://raw.githubusercontent.com/popglitchx/nightcap-vpn/main}"
BIN_DIR="${NIGHTCAP_VPN_BIN_DIR:-$HOME/.local/bin}"
BIN_PATH="${BIN_DIR}/nightcap-vpn"
MODE_PATH="${BIN_DIR}/nightcap-mode"

command -v curl >/dev/null 2>&1 || {
    printf 'install.sh: curl is required\n' >&2
    exit 1
}

tmpdir="$(mktemp -d "${TMPDIR:-/tmp}/nightcap-vpn.XXXXXX")"
trap 'rm -rf -- "$tmpdir"' EXIT

curl -fsSL "$REPO_RAW/nightcap-vpn" -o "$tmpdir/nightcap-vpn"
curl -fsSL "$REPO_RAW/nightcap-vpn-shim.c" -o "$tmpdir/nightcap-vpn-shim.c"
curl -fsSL "$REPO_RAW/nightcap-mode" -o "$tmpdir/nightcap-mode"
chmod 755 "$tmpdir/nightcap-vpn" "$tmpdir/nightcap-mode"

mkdir -p "$BIN_DIR"
install -m 755 "$tmpdir/nightcap-vpn" "$BIN_PATH"
install -m 755 "$tmpdir/nightcap-mode" "$MODE_PATH"

NIGHTCAP_VPN_SHIM_SRC="$tmpdir/nightcap-vpn-shim.c" "$BIN_PATH" install "$@"
