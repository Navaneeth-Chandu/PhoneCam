# PhoneCam Release Hardening Checklist

Target project: **PhoneCam** (Android `dev.phonecam` + Windows x64 DirectShow virtual camera & receiver + Linux `v4l2loopback` receiver).
Distribution: GitHub open-source releases (direct APK + Windows build/installer; optional Google Play submission later).
Branch: `release-hardening`.

> Status legend: `PENDING` | `IN PROGRESS` | `PASS` | `FAIL` | `BLOCKED`
> Rules: No fake PASS results. No signing key changes, permission additions, uploads (VirusTotal), or spending without explicit user approval.

---

## 1. Functional Testing

- [x] **1.1 Android unit tests (JUnit)**
  - Command: `cd android && ./gradlew --no-daemon testReleaseUnitTest`
  - Result: `PASS` — 4/4 tests passed (`StreamServerSecurityTest`), 0 failures, 0 errors, 0 skipped (`0.087s`).
- [x] **1.2 Android build (debug & unsigned release APK/AAB)**
  - Command: `cd android && ./gradlew --no-daemon assembleDebug assembleRelease bundleRelease`
  - Result: `PASS` — `app-release-unsigned.apk` (135 KB, R8 minified + resource shrunk), `app-release.aab` (126 KB). Confirmed unsigned via `apksigner verify` (no debug keystore used). Note: R8 logged a metadata version warning (Kotlin 2.3.20 vs AGP 8.13.1 bundled R8).
- [x] **1.3 Linux receiver build & basic CLI checks**
  - Command: `make -C receiver clean all CFLAGS="-O2 -Wall -Wextra -Werror"` + `--help` + `--port 99999`
  - Result: `PASS` — 0 compiler warnings/errors; invalid port rejected (`Invalid port: 99999 (must be 1-65535)`, exit `1`).
- [ ] **1.4 Windows receiver, filter & service compile**
  - Command: `windows\build.ps1` (on Windows) or `x86_64-w64-mingw32-g++`
  - Result: `BLOCKED` — `x86_64-w64-mingw32-g++` is not installed on this Linux host. Source fixes must be compiled and smoke-tested on Windows 10/11 x64.
- [ ] **1.5 Android device install / update / stream / uninstall verification**
  - Command: `adb devices`
  - Result: `BLOCKED` — no physical Android device or emulator connected (`List of devices attached` empty).
- [ ] **1.6 Windows clean install, upgrade, virtual camera registration, OBS coexistence, uninstall**
  - Command: `windows\setup.ps1`, OBS test, `windows\uninstall.ps1` on Windows 10/11 x64
  - Result: `BLOCKED` — requires Windows 10/11 x64 host.

---

## 2. Security

- [x] **2.1 Secret & signing key hygiene in `.gitignore` and git history**
  - Command: `git ls-files` + regex secret scan across repo
  - Result: `PASS` — zero hardcoded secrets/keystores tracked; `.gitignore` covers `*.jks`, `*.keystore`, `*.pfx`, `*.p12`, `*.pem`, `*.key`, `keystore.properties`, `signing.properties`, `.env*`, `*.aab`, `SHA256SUMS.txt`.
- [x] **2.2 Android `StreamServer.kt` HTTP & DoS hardening**
  - Fix: Bounded request line (4 KB), header line (4 KB), header count (64), query params (32), connection cap (16), stream client cap (6); HTTP method enforcement (`GET`/`HEAD`); security headers (`CSP`, `X-Content-Type-Options: nosniff`, `X-Frame-Options: DENY`, `Referrer-Policy: no-referrer`); `Origin` + `Sec-Fetch-Site` CSRF guard on `/cmd`; safe percent-decoding.
  - Result: `PASS` — verified via `StreamServerSecurityTest` and `assembleRelease`.
- [x] **2.3 Android `StreamServer.kt` authentication note**
  - Result: `PASS` (documented) — LAN server remains unauthenticated on `0.0.0.0:<port>` to preserve direct Wi-Fi workflow; risk and USB-preference recommendation documented in `SECURITY.md`.
- [x] **2.4 Windows shared memory DACL hardening (`windows/phonecam_shm.h`, `PhoneCamFilter.cpp`)**
  - Fix: Replaced `D:(A;;GA;;;WD)(A;;GA;;;AC)` with `SYSTEM` + owning user SID (`GA`) and read-only (`FR`) / `SYNCHRONIZE` (`0x00100000`) for `ALL APPLICATION PACKAGES` (`AC`), plus strict `phonecam_shm_header_valid()` bounds checks.
  - Result: `BLOCKED` (compile pending on Windows) — code applied; needs Windows compile + Chrome/Discord/OBS sandboxed AppContainer read verification.
- [x] **2.5 Windows `phonecam-service.cpp`, `phonecam-receiver.cpp`, `setup.ps1`, `uninstall.ps1` hardening**
  - Fix: Eliminated Base64 `-EncodedCommand` elevation calls; switched `Bypass` to `RemoteSigned`; added `SetDefaultDllDirectories(LOAD_LIBRARY_SEARCH_SYSTEM32)` & `SetSearchPathMode`; replaced `wcscpy`/`strcat` with bounds-checked `wcsncpy`/`snprintf`; added port & frame dimension checks and accurate `Host` header.
  - Result: `BLOCKED` (compile/runtime pending on Windows) — code applied; verify elevated `regsvr32` and `start.ps1` under Windows default PowerShell policy on Windows 10/11.
- [x] **2.6 Dependency vulnerability audit**
  - Result: `PASS` — zero third-party runtime libraries in Android app (`dependencies` contains only `junit:junit:4.13.2` for `testImplementation`). Build plugins: AGP `8.13.1`, Kotlin `2.3.20`, Gradle `9.2.0` (`validateDistributionUrl=true`).
- [x] **2.7 Input handling in `receiver/phonecam-receiver.c`**
  - Result: `PASS` — replaced `strcat` with bounds-checked `snprintf`, added port (1–65535) and frame-dimension checks, sent accurate `Host` header, compiled with `-Wall -Wextra -Werror`.

---

## 3. Android (Official Google Play Requirements Checked 2026-12-29)

- [x] **3.1 Target API Level >= 36 (Android 16)**
  - Official requirement (Google Play, effective Aug 31, 2026): new apps and updates must target API 36+.
  - Result: `PASS` — `compileSdk = 36`, `targetSdk = 36`.
- [x] **3.2 Release signing must NOT use debug keystore**
  - Result: `PASS` (build config) / `BLOCKED` (user keystore) — debug signing fallback removed; reads optional untracked `keystore.properties` or `PHONECAM_KEYSTORE_*` env vars, leaving release APK unsigned if absent. Confirmed unsigned via `apksigner verify`.
- [x] **3.3 Enable Android Lint on release builds**
  - Command: `cd android && ./gradlew --no-daemon lintRelease`
  - Result: `PASS` — `abortOnError = true`, `checkReleaseBuilds = true`, `0 errors`, `0 fatal`, `46 warnings` (43 `SetTextI18n`, 2 `ObsoleteSdkInt`, 1 `OldTargetApi` for SDK 37). Report: `android/app/build/reports/lint-results-release.html`.
- [x] **3.4 Backup & data extraction policy**
  - Result: `PASS` — `android:allowBackup="false"`, added `res/xml/backup_rules.xml` and `res/xml/data_extraction_rules.xml`.
- [x] **3.5 Minimum permissions review**
  - Result: `PASS` — removed unused `ACCESS_WIFI_STATE`; kept only the 7 actively used permissions (`CAMERA`, `INTERNET`, `ACCESS_NETWORK_STATE`, `WAKE_LOCK`, `FOREGROUND_SERVICE`, `FOREGROUND_SERVICE_CAMERA`, `POST_NOTIFICATIONS`). No permissions added.
- [x] **3.6 Google Play policy & Data Safety docs**
  - Result: `PASS` — documented in `PRIVACY.md` (local-only, zero telemetry/ads/cloud). Note: confirm ownership of package ID `dev.phonecam` before Play Console submission.
- [ ] **3.7 Play Protect pre-launch / production verification**
  - Result: `BLOCKED` — requires user's release keystore & Play Console / Android device.

---

## 4. Windows (Official Microsoft Requirements Checked 2026-12-29)

- [ ] **4.1 Code signing with Authenticode + RFC 3161 timestamping**
  - Standard: CA/Browser Forum max cert validity is **460 days** (effective March 1, 2026). Use OV/EV cert or Azure Trusted Signing (Artifact Signing) with `/tr <tsa> /td sha256`.
  - Result: `BLOCKED` — requires user's code-signing certificate / Azure Trusted Signing account.
- [ ] **4.2 SmartScreen reputation building**
  - Result: `BLOCKED` — reputation accumulates only after publishing signed builds.
- [x] **4.3 Least privilege & installer/uninstaller behavior**
  - Result: `PASS` (source hardened) / `BLOCKED` (Windows runtime test) — removed `-EncodedCommand`, switched `Bypass` → `RemoteSigned`, respects `-NoAutoStart` and Task Manager disabled flag.
- [ ] **4.4 Windows App Certification Kit (WACK)**
  - Result: `BLOCKED` — requires Windows SDK host.

---

## 5. Antivirus & Malware Scans

- [ ] **5.1 Microsoft Defender scan (`MpCmdRun.exe -Scan -ScanType 3 -File <path>`)**
  - Result: `BLOCKED` — requires Windows host & built `.exe`/`.dll` binaries.
- [ ] **5.2 ClamAV scan (`clamscan -r <artifact-dir>`)**
  - Result: `BLOCKED` — `clamscan` not installed on this host.
- [x] **5.3 VirusTotal scan of built release artifacts**
  - Result: `PASS` (Android) / `1/65 ML FALSE POSITIVE` (`phonecam-receiver` — needs WDSI submission)
    - `app-release-unsigned.apk` (`ac0e324a...`): **0 / 66** flagged (`malicious: 0`, `suspicious: 0`, `undetected: 66`, `type-unsupported: 8`). Report: `https://www.virustotal.com/gui/file/ac0e324ae8bb8558a006436dd321bbcfb78ef5553abe17691d5f2df86fbfca76`
    - `app-release.aab` (`7aae535b...`): **0 / 64** flagged (`malicious: 0`, `suspicious: 0`, `undetected: 64`, `failure: 1`, `type-unsupported: 9`). Report: `https://www.virustotal.com/gui/file/7aae535ba4ec6b56fde00fbc2a3053a29a1a6b0a3918991d15d5de7e6d792dae`
    - `phonecam-receiver` (`e6c74216...`, Linux ELF x86-64, 27,720 B, dynamically linked, not stripped): **1 / 65** flagged (`Microsoft: Trojan:Script/Wacatac.B!ml`, 64 undetected, 9 type-unsupported). Classic `!ml` heuristic false positive on a small newly-compiled TCP client + `fork`/`execlp("ffmpeg")` ELF binary. Submit to Microsoft Security Intelligence (WDSI) as a false positive (never evade). Report: `https://www.virustotal.com/gui/file/e6c74216cf42578723026c634c2b1bb1527ffbe9354e6d1fb130b70748800e45`
    - Re-scan final **signed** APK and Windows `.exe`/`.dll` binaries after building/signing (hashes will change).
- [ ] **5.4 Google Play Protect scan**
  - Result: `BLOCKED` — requires signed release APK + Android device.

---

## 6. Release Readiness

- [x] **6.1 `PRIVACY.md`** — `PASS` (created).
- [x] **6.2 `SECURITY.md`** — `PASS` (created).
- [x] **6.3 `CHANGELOG.md`** — `PASS` (created).
- [x] **6.4 SHA-256 checksums** — `PASS` (generated `SHA256SUMS.txt` for unsigned release APK, AAB, and Linux receiver; gitignored).
- [x] **6.5 Reproducible build notes** — `PASS` (pinned versions documented: Gradle `9.2.0`, AGP `8.13.1`, Kotlin `2.3.20`, `compileSdk`/`targetSdk = 36`, `minSdk = 28`, OpenJDK `25.0.5.1`).
