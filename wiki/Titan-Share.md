<div align="center">
  <img src="https://raw.githubusercontent.com/GitGuru29/ArchTitan-OS/main/assets/logo.png" alt="ArchTitan OS" width="130" />
</div>

# TitanShare Subsystem (P2P File Transfer)

**TitanShare** is ArchTitan OS's native local-network peer-to-peer file transfer subsystem. Comprising a high-performance **C++ Linux daemon** and a native **Kotlin / Jetpack Compose Android application**, TitanShare enables fast local file exchange over Wi-Fi / Ethernet using mDNS discovery — eliminating cloud servers, accounts, or USB ADB cables. It is surfaced directly in **Titan Quick Settings / Control Center** and **ArchTitan Settings**.

---

## 1. Storage Configuration & Directory Path Resolution

At runtime, the daemon resolves its base data directory (`DATA_DIR`) based on User ID (UID):

| Runner / Execution Context | Base Data Directory (`DATA_DIR`) | Description |
| :--- | :--- | :--- |
| **Root User** (`getuid() == 0`) | `/var/lib/titanshare` | Default path for system service mode (`titanshare-daemon.service`) |
| **Normal User** (`getuid() != 0`) | `$HOME/.local/share/titanshare` | User session mode execution |
| **Fallback** (No `$HOME`) | `/tmp/titanshare` | Emergency temporary storage path |

### Directory Layout & File Roles

* **Received Files Directory (`RECEIVED_FILES_DIR`)**: `<DATA_DIR>/received_files` — staging area for received files with strict path-traversal sanitization (slashes and null bytes stripped).
* **Send Drop Directory (`SEND_TO_ANDROID_DIR`)**: `<DATA_DIR>/send_to_android` — staging directory for outgoing files queued for connected Android peers.
* **Session Persistence File (`SESSION_FILE_PATH`)**: `<DATA_DIR>/last_session.json` — persists device pairing history and socket session state across restarts.

---

## 2. Configuration Overrides

Override storage locations via `/etc/titanshare/titanshare.conf`:

```ini
# /etc/titanshare/titanshare.conf
[daemon]
received_dir = /var/lib/titanshare/received_files
```

---

## 3. Systemd Sandboxing, Security & IPC Architecture

```mermaid
flowchart TD
    subgraph Systemd["Systemd Service Sandbox (titanshare-daemon.service)"]
        SD["StateDirectory=titanshare<br>(Auto-creates /var/lib/titanshare 0755)"]
        RD["RuntimeDirectory=titanshare<br>(Auto-creates /run/titanshare/)"]
        RWP["ReadWritePaths=/var/lib/titanshare"]
        PROT["ProtectSystem=strict & ProtectHome=read-only"]
        TMP["PrivateTmp=true"]
    end

    subgraph Daemon["TitanShare C++ Daemon"]
        PIN_GEN["Pairing Engine & mDNS Advertiser"]
        FILE_IO["File Transfer & Sanitizer Engine"]
    end

    subgraph IPC["Runtime IPC Layer"]
        PIN_FILE["/run/titanshare/titanshare-pin.json<br>(Pairing PIN JSON)"]
        GUI["Control Center & ArchTitan Settings<br>(QFileSystemWatcher)"]
    end

    SD --> FILE_IO
    RD --> PIN_GEN
    PIN_GEN -->|Writes PIN| PIN_FILE
    PIN_FILE -.->|Monitors| GUI
```

### Key Security Directives

* **`StateDirectory=titanshare`**: Automatically creates `/var/lib/titanshare` (`0755`) with explicit `ReadWritePaths=/var/lib/titanshare`.
* **`ProtectSystem=strict` & `ProtectHome=read-only`**: Protects system trees and prevents unauthorized writes to user home directories.
* **`RuntimeDirectory=titanshare`**: Provisions volatile `/run/titanshare/` for `/run/titanshare/titanshare-pin.json`.

---

## 4. Integration with Titan Hardware Manager (`titan-hwm`)

* **Protected Daemon Status**: TitanShare binaries (`titan-share`, `titanshare`) are protected under THM so active high-speed LAN transfers are never frozen or disrupted under heavy developer workloads.

---

## 5. Subsystem Directory Structure

Source code and assets live in [`subsystems/titan-share/`](https://github.com/GitGuru29/ArchTitan-OS/tree/main/subsystems/titan-share):

```
subsystems/titan-share/
├── src/            ← C++ daemon source code & mDNS networking
├── tests/          ← P2P transfer unit & integration test suite
├── docs/           ← Protocol specifications & storage layout
├── configs/        ← Default /etc/titanshare/titanshare.conf & systemd unit
└── README.md       ← Subsystem overview
```
