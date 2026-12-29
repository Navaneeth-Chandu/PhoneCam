# Security Policy — PhoneCam

## Supported Versions

Only the latest release on `main` (and `release-hardening` during pre-release verification) receives security fixes.

## Reporting a Vulnerability

Please report security issues privately before public disclosure: open a GitHub Security Advisory at `https://github.com/Navaneeth-Chandu/PhoneCam/security/advisories/new`.

## Threat Model & Known Limits

1. **Local Network Streaming (LAN):**
   - The Android app binds an unauthenticated HTTP server to `0.0.0.0:<port>` (default `47470`) so Wi-Fi streaming works directly without pairing friction.
   - **Recommendation:** Prefer **USB (`adb forward tcp:47470 tcp:47470`)** on untrusted networks, or only use Wi-Fi mode on a private network you control. Do **not** port-forward port `47470` to the public internet.
   - Cross-origin browser control requests to `/cmd` are blocked via `Origin` and `Sec-Fetch-Site` checks. HTTP request lines, headers, query parameters, and concurrent connections are bounded.
2. **Windows Shared Memory (`Local\PhoneCamVideoShm`):**
   - Scoped to `SYSTEM` and the owning user SID (`GA`), with read-only (`FR`) / `SYNCHRONIZE` access for `ALL APPLICATION PACKAGES` (`AC`) so sandboxed capture apps (Chrome, Edge, Discord) can read frames without write/tamper privileges.
   - `PhoneCamFilter.dll` validates header magic, version, header size, and slot size before reading frame data.
3. **Windows Code Signing & Auto-Start:**
   - Release binaries should be signed with a publicly trusted Authenticode certificate (or Azure Trusted Signing / Artifact Signing) with RFC 3161 SHA-256 timestamping.
   - `setup.ps1` and `uninstall.ps1` avoid Base64 `-EncodedCommand` arguments, and `phonecam-service.exe` / `phonecam-receiver.exe` harden DLL search paths (`SetDefaultDllDirectories(LOAD_LIBRARY_SEARCH_SYSTEM32)`).
   - Auto-start is opt-out via `-NoAutoStart` and respects Task Manager's Startup disabled state.
4. **Android Release Signing:**
   - Never sign release builds with the debug keystore. Configure an untracked `android/keystore.properties` or set `PHONECAM_KEYSTORE_PATH`, `PHONECAM_KEYSTORE_PASSWORD`, `PHONECAM_KEY_ALIAS`, and `PHONECAM_KEY_PASSWORD` in your CI/local environment.
   - Never commit `*.jks`, `*.keystore`, `*.p12`, `*.pfx`, `*.pem`, `*.key`, or `keystore.properties`.
