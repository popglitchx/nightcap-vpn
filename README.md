# nightcap-vpn

Run only Nightcap through a Proton VPN WireGuard tunnel on Linux. The rest of the system stays on your normal connection.

This is for the free Proton VPN plan, which does not include split tunneling. It uses a private network namespace and kernel WireGuard, so it also carries Nightcap's UDP game traffic. It does not use Nightcap's HTTP/SOCKS proxy fields.

## What is not in this repo

No Proton account, WireGuard config, private key, or server details are included. Every user downloads their own WireGuard config from their own Proton account.

Get yours here:

1. Sign in at https://account.protonvpn.com/downloads
2. Open WireGuard configuration
3. Create a config for a free server
4. Download the `.conf` file and keep it private

## Requirements

- Linux with a desktop session (Wayland or X11)
- Nightcap AppImage installed and already able to launch
- `wireguard-tools` (`wg-quick`), `iproute2` (`ip`), `util-linux` (`runuser`), `sudo`
- `zenity` (or `kdialog`, `yad`, or `rofi`) for the password prompt when launching from the app menu

Arch:

```bash
sudo pacman -S wireguard-tools iproute2 util-linux sudo zenity
```

Debian or Ubuntu:

```bash
sudo apt install wireguard-tools iproute2 util-linux sudo zenity
```

Fedora:

```bash
sudo dnf install wireguard-tools iproute util-linux sudo zenity
```

## Install

```bash
curl -fsSL https://raw.githubusercontent.com/popglitchx/nightcap-vpn/main/install.sh | bash
```

The installer looks for your newest `wg-*.conf` in `~/Downloads` and for the Nightcap AppImage. If it cannot find one, pass the paths explicitly:

```bash
curl -fsSL https://raw.githubusercontent.com/popglitchx/nightcap-vpn/main/install.sh | WG_CONF="$HOME/Downloads/your-proton.conf" NIGHTCAP_APP="$HOME/AppImages/nightcap.appImage" bash
```

Or pass them as arguments:

```bash
curl -fsSL https://raw.githubusercontent.com/popglitchx/nightcap-vpn/main/install.sh | bash -s -- "$HOME/Downloads/your-proton.conf" "$HOME/AppImages/nightcap.appImage"
```

The installer:

- Copies the launcher to `~/.local/bin/nightcap-vpn`
- Saves your local paths in `~/.config/nightcap-vpn/config` with mode 600
- Points Nightcap's menu entry at the launcher

## Use

Close any Nightcap window that was already open, then launch Nightcap from your app launcher.

The first launch asks for your sudo password with a graphical prompt. It then:

1. Creates an isolated network namespace
2. Starts WireGuard inside that namespace only
3. Launches Nightcap inside it
4. Removes the namespace and tunnel when Nightcap exits

Your browser and everything else stay on your normal connection.

Keep the Proton VPN desktop app disconnected while using this launcher. Do not put any Proton IP in Nightcap's proxy fields.

## Commands

```bash
nightcap-vpn run       # launch Nightcap through the VPN (default)
nightcap-vpn start     # start the VPN namespace only
nightcap-vpn stop      # stop the VPN namespace
nightcap-vpn restart   # restart the VPN namespace
nightcap-vpn status    # show namespace and IP status
nightcap-vpn install   # reinstall or update the launcher and menu entry
```

If `~/.local/bin` is not in your `PATH`, run `~/.local/bin/nightcap-vpn`.

## Troubleshooting

Check status:

```bash
~/.local/bin/nightcap-vpn status
```

Stop a leftover namespace:

```bash
~/.local/bin/nightcap-vpn stop
```

If `wg-quick` fails, run the launcher from a terminal to see the error:

```bash
~/.local/bin/nightcap-vpn run
```

Do not paste your WireGuard `.conf` contents into an issue or chat. It contains your private key.

## How it works

Nightcap's built-in proxy setting only covers HTTP traffic, not the game's UDP connection. A normal VPN app would tunnel the whole system. This launcher instead creates a separate network namespace, starts WireGuard only inside it, and runs Nightcap there. That gives Nightcap its own VPN route without changing the host route table or DNS.
