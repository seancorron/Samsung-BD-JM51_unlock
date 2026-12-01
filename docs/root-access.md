# Root access and Telnet

The initial USB bootstrap already executes a Linux script as root. You do not need to know Samsung's existing root password. To obtain a reusable interactive login after installation, enable the optional network service and choose your own password.

## Configure Telnet before installation

The USB installer expects two owner-supplied files in `local/` on the USB stick:

| File | Contents |
|---|---|
| `enable_network_services` | Empty marker file |
| `root-password.hash` | One Unix encrypted password hash for your chosen root password |
| `enable_http` | Optional empty marker to start an HTTP server on port 8080 |

Generate the hash on your own computer using a tool that supports the target's password hashing format. For example, on a Linux shell with OpenSSL (or a Windows WSL environment), from the repository root after preparing `usb-install`:

```sh
mkdir -p usb-install/local
openssl passwd -1 > usb-install/local/root-password.hash
touch usb-install/local/enable_network_services
```

OpenSSL prompts for your password without including it in the command. The example produces a traditional MD5-crypt hash, which is a compatibility option for older Linux systems; support for this specific hash and the portable `chpasswd -e` startup path has not been independently verified on stock firmware. Do not use an important or reused password. If your device supports a stronger hash format, use it. Keep the hash private as well as the password. Never commit either to Git or upload the credential file.

If you also need file retrieval over HTTP, create `usb-install/local/enable_http`. Otherwise leave it absent. Copy the prepared files to the USB as directed in [installation](installation.md). The installer stores the hash with owner-only permissions internally, and startup applies it using `busybox chpasswd -e`. It then starts the built-in `inetd` service. No shared/default root password is supplied.

## Connect after installation

1. Connect the player to your trusted wired LAN. Find its IP address in the player's network settings or your router's DHCP client list.
2. Open a Telnet client (for example PuTTY in Telnet mode) and connect to that address on TCP port 23. Or use `telnet PLAYER_IP 23` in a terminal with a Telnet client installed.
3. Log in as `root`, using the password you chose when generating the hash.
4. Run `busybox id` to confirm UID 0.

Telnet sends credentials and commands in plaintext. Use it only on an isolated trusted network, never expose it to the public Internet, and disable it if you no longer need it. Remove the credential-bearing files from the installation USB once it is no longer needed. The password hash stays in internal storage for startup.

If the service is not available, check network connectivity and the startup log (`/tmp/bdjm51_autostart.log`) if you already have root access by another means. Do not repeatedly reinstall to troubleshoot. The original working access method started a root shell, set the password using `chpasswd`, and launched `inetd`; the portable opt-in startup procedure is the packaged alternative.

## Check saved regions

From a root shell, these are read-only configuration checks:

```sh
busybox od -An -tu1 -j 1069 -N 1 /acfg/config_file.txt
busybox od -An -tu1 -j 1106 -N 1 /acfg/config_file.txt
```

The first value is DVD region (0 = free); the second is Blu-ray region (1=A, 2=B, 4=C). Do not edit these bytes directly. Use the native DVD AutoScript and Blu-ray remote codes.

## Optional file server

If enabled, HTTP serves `/tmp/export` on port 8080 at the player's wired IP. It has no authentication: copy only files you intend to share into that folder and remove them afterward. Do not place credentials, device keys or private configuration there.

## Disable network services

If you have root access, remove the opt-in markers and the stored password hash from `/mnt/ubi_boot/var/local/bdjm51_tools/local/`, then restart normally. This prevents the custom startup script from enabling these services on the next boot; it does not undo other services started by the original firmware. Keep a local recovery path if you still need administrative access.
