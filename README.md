# nightcap-vpn

Run only Nightcap through a Proton VPN WireGuard tunnel on Linux. The rest of the system stays on your normal connection.

The installer sets up two Nightcap launchers, `Nightcap (No VPN)` and `Nightcap (VPN)` with its own icon and a small Proton VPN badge, plus a small floating `Nightcap Default Mode` picker with its own icon. The main `io.github.CoderDayton.nightcap.desktop` entry, which LinusWare and Roblox link handlers use, is set to No VPN by default and can be switched to VPN from the picker.

This is for the free Proton VPN plan, which does not include split tunneling. It uses kernel WireGuard with policy routing and a small preload library that binds Nightcap's network sockets to the VPN address, so Nightcap's TCP and UDP game traffic go through Proton. It does not use Nightcap's HTTP/SOCKS proxy fields.

## What is not in this repo

No Proton account, WireGuard config, private key, server details, or Roblox login is included. Every user downloads their own WireGuard config from their own Proton account and signs in with their own Roblox account.

Get yours here:

1. Sign in at https://account.protonvpn.com/downloads
2. Open WireGuard configuration
3. Create a config for a free server
4. Download the `.conf` file and keep it private

## Requirements

- Linux with a desktop session (Wayland or X11)
- Nightcap AppImage installed and already able to launch
- `wireguard-tools` (`wg-quick`), `iproute2` (`ip`), `util-linux` (`runuser`), `sudo`
- `gcc` (or `clang`) to build the small preload library
- `zenity` (or `kdialog`, `yad`, or `rofi`) for the password prompt and the fallback mode picker
- Optional: `python3-gobject`, `gtk3`, and `gtk-layer-shell` for the small floating Wayland mode picker

Arch:

```bash
sudo pacman -S wireguard-tools iproute2 util-linux sudo gcc zenity python-gobject gtk3 gtk-layer-shell
```

Debian or Ubuntu:

```bash
sudo apt install wireguard-tools iproute2 util-linux sudo gcc zenity
```

Fedora:

```bash
sudo dnf install wireguard-tools iproute util-linux sudo gcc zenity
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

- Copies the launcher to `~/.local/bin/nightcap-vpn` and the mode picker to `~/.local/bin/nightcap-mode`
- Builds the preload library in `~/.local/share/nightcap-vpn/libnightcap-vpn.so`
- Saves your local paths in `~/.config/nightcap-vpn/config` with mode 600
- Creates `Nightcap (No VPN)`, `Nightcap (VPN)`, and `Nightcap Default Mode` menu entries
- Makes No VPN the default main entry on a fresh install (LinusWare uses this entry)
- Keeps any existing Roblox link handler (for example Sober) instead of overriding it

## Use

Choose which mode LinusWare and Roblox links should use:

```bash
nightcap-mode          # open the graphical picker
nightcap-mode status   # show the current default
nightcap-mode no-vpn   # make No VPN the default
nightcap-mode vpn      # make VPN the default
```

The same picker is available in your app launcher as `Nightcap Default Mode`. Switching modes rewrites the main `io.github.CoderDayton.nightcap.desktop` entry, so restart LinusWare and close any running Nightcap window before launching again.

You can still launch `Nightcap (No VPN)` or `Nightcap (VPN)` directly from the app launcher at any time.

For VPN mode, the first launch asks for your sudo password with a graphical prompt. It then:

1. Starts WireGuard on a private interface
2. Adds a policy route for the VPN address only
3. Launches Nightcap with the preload library so its sockets bind to the VPN address
4. Removes the interface, route, and rule when Nightcap exits

Your browser and everything else stay on your normal connection.

Keep the Proton VPN desktop app disconnected while using this launcher. Do not put any Proton IP in Nightcap's proxy fields.

Name resolution uses your normal system resolver; Nightcap's game and web traffic use the VPN address.

## Commands

```bash
nightcap-vpn run       # launch the game through the VPN (default, skips launcher)
nightcap-vpn start     # start the VPN only
nightcap-vpn stop      # stop the VPN
nightcap-vpn restart   # restart the VPN
nightcap-vpn status    # show VPN and IP status
nightcap-vpn install   # reinstall or update the launcher and menu entries
nightcap-mode gui      # open the default mode picker
nightcap-mode status   # show which Nightcap entry is the default
nightcap-mode no-vpn   # make Nightcap (No VPN) the default
nightcap-mode vpn      # make Nightcap (VPN) the default
```

If `~/.local/bin` is not in your `PATH`, run `~/.local/bin/nightcap-vpn`.

## Troubleshooting

Check status:

```bash
~/.local/bin/nightcap-vpn status
```

Stop a leftover VPN:

```bash
~/.local/bin/nightcap-vpn stop
```

If `wg-quick` fails, run the launcher from a terminal to see the error:

```bash
~/.local/bin/nightcap-vpn run
```

The launcher also writes its last run messages to:

```bash
~/.local/state/nightcap-vpn/last-run.log
```

Do not paste your WireGuard `.conf` contents into an issue or chat. It contains your private key.

## How it works

Nightcap's built-in proxy setting only covers HTTP traffic, not the game's UDP connection. A normal VPN app would tunnel the whole system. This launcher instead creates a WireGuard interface with `Table = off`, adds a default route for it in a private routing table, and adds one rule for traffic sourced from the VPN address. A small `LD_PRELOAD` library binds Nightcap's outbound IPv4 sockets to that VPN address before they connect or send. `SHARUN_ALLOW_LD_PRELOAD=1` keeps the AppImage runtime from stripping the preload library. Only those sockets use the tunnel; the host route table and DNS stay untouched.
