# PhoneCam Release Hardening Checklist

Target project: **PhoneCam** (Android `dev.phonecam` + Windows x64 DirectShow virtual camera & receiver + Linux `v4l2loopback` receiver).
Distribution: GitHub open-source releases (direct APK + Windows build/installer; optional Google Play submission later).
Branch: `release-hardening`.

> Status legend: `PENDING` | `IN PROGRESS` | `PASS` | `FAIL` | `BLOCKED`
> Rules: No fake PASS results. No signing key changes, permission additions, uploads (VirusTotal), or spending without explicit user approval.

---

## 1. Functional Testing

- [ ] **1.1 Android unit tests (JUnit) for pure logic (HTTP parsing, query bounds, header caps, codec validation)**
  - Command: `cd android && ./gradlew testReleaseUnitTest`
  - Expected: All unit tests pass, exit code 0.
  - Status: `PENDING`
- [ ] **1.2 Android build (debug & unsigned release APK/AAB)**
  - Command: `cd android && ./gradlew assembleDebug assembleRelease bundleRelease`
  - Expected: APKs/AAB built cleanly with `isMinifyEnabled = true` and ProGuard/R8 rules.
  - Status: `PENDING`
- [ ] **1.3 Linux receiver build & warning check**
  - Command: `make -C receiver clean all CFLAGS="-O2 -Wall -Wextra -Werror"` (plus `cppcheck` if available)
  - Expected: Zero compiler errors/warnings, binary runs `--help`.
  - Status: `PENDING`
- [ ] **1.4 Windows receiver, filter & service cross-compile**
  - Command: `x86_64-w64-mingw32-g++` / `make -C windows` (or `windows\build.ps1` on Windows)
  - Expected: Clean builds of `PhoneCamFilter.dll`, `phonecam-receiver.exe`, `phonecam-service.exe`.
  - Status: `BLOCKED` — `x86_64-w64-mingw32-g++` is not installed on this Linux host; must run on Windows (`windows\build.ps1`) or install MinGW-w64.
- [ ] **1.5 Android device install / update / stream / uninstall verification**
  - Command: `adb devices` + `adb install -r ...` + camera stream test + `adb uninstall dev.phonecam`
  - Expected: Clean install, streaming over USB & Wi-Fi, clean upgrade, clean uninstall.
  - Status: `BLOCKED` — verify if physical Android device or emulator is connected before running.
- [ ] **1.6 Windows clean install, upgrade, virtual camera registration, OBS coexistence, uninstall**
  - Command: `windows\setup.ps1`, OBS test, `windows\uninstall.ps1` on Windows 10/11 x64
  - Expected: Registers `PhoneCam`, coexists with OBS Virtual Camera, uninstall removes Run key, Scheduled Task, DLL, and PATH cleanly.
  - Status: `BLOCKED` — requires Windows 10/11 x64 test environment.

---

## 2. Security

- [ ] **2.1 Secret & signing key hygiene in `.gitignore` and git history**
  - Command: `git ls-files` + regex scan across tracked files
  - Expected: Zero hardcoded keys/tokens/passwords/keystores tracked; `.gitignore` covers `*.jks`, `*.keystore`, `*.pfx`, `*.p12`, `*.pem`, `*.key`, `keystore.properties`, `.env*`, `*.aab`.
  - Status: `IN PROGRESS`
- [ ] **2.2 Android `StreamServer.kt` HTTP & DoS hardening**
  - Fix: Bounded HTTP request-line length, bounded header line length & count, bounded concurrent client threads (max cap), security headers (`X-Content-Type-Options: nosniff`, `X-Frame-Options: DENY`, `Referrer-Policy: no-referrer`, strict CSP on HTML), `Origin`/`Host` CSRF defense on `/cmd`, strict query validation (port/bitrate/quality/orientation/fps bounds, valid camera ID), clean socket closure.
  - Command: Unit test + `./gradlew assembleRelease`
  - Expected: Oversized headers rejected, cross-origin `/cmd` blocked, valid local/browser UI commands pass.
  - Status: `PENDING`
- [ ] **2.3 Android `StreamServer.kt` authentication note**
  - Design note: Server listens on `0.0.0.0:<port>` so LAN Wi-Fi streaming works out of the box. Document risk in `SECURITY.md` / `PRIVACY.md` (use USB/ADB or trusted LAN only; optional future pairing token).
  - Status: `PENDING`
- [ ] **2.4 Windows shared memory DACL hardening (`windows/phonecam_shm.h`)**
  - Fix: Replace `D:(A;;GA;;;WD)(A;;GA;;;AC)` (which gives Everyone + AppContainer full WRITE/DELETE/DACL access!) with least-privilege read/sync for `AC` & owner/SYSTEM full control, plus strict bounds checks on `hdr->header_bytes` and `hdr->slot_bytes` inside `phonecam_shm_slot()` / `PhoneCamFilter.cpp`.
  - Command: Code review + host-side C/C++ header logic test + Windows compile on Windows host.
  - Expected: Unprivileged/sandboxed consumers can only READ frames & wait on event, never corrupt shared memory headers.
  - Status: `PENDING`
- [ ] **2.5 Windows `phonecam-service.cpp` & `setup.ps1` AV-heuristic & injection hardening**
  - Fix:
    - Eliminate `-EncodedCommand <base64>` in `setup.ps1` and `uninstall.ps1` (major Defender heuristic trigger).
    - Replace `powershell.exe -WindowStyle Hidden -ExecutionPolicy Bypass` in `phonecam-service.cpp` with cleaner startup / explicit user choice and safe `wcsncpy`/bounds checks; harden DLL search path (`SetDefaultDllDirectories(LOAD_LIBRARY_SEARCH_SYSTEM32)`).
    - Harden `phonecam-receiver.cpp` `ffmpeg` lookup (`SetSearchPathMode(BASE_SEARCH_PATH_ENABLE_SAFE_SEARCHMODE)` + `snprintf` instead of `strcat`).
  - Expected: Dramatically fewer false-positive heuristics; safer privilege elevation and DLL loading.
  - Status: `PENDING`
- [ ] **2.6 Dependency vulnerability audit**
  - Command: Inspect `android/build.gradle.kts`, `android/gradle/wrapper/gradle-wrapper.properties`, `android/app/build.gradle.kts` (zero third-party runtime libraries in Android app; only AGP/Kotlin/Gradle build plugins; C/C++ receivers use OS libraries + external `ffmpeg`).
  - Expected: No vulnerable runtime dependencies; record plugin versions checked.
  - Status: `PENDING`
- [ ] **2.7 Input handling in `receiver/phonecam-receiver.c`**
  - Fix: Replace `strcat` with bounds-checked `snprintf`; validate dimensions/integers from `PCAM` packet header cleanly (`in_w`, `in_h`, `len`, `port`).
  - Expected: Safe compilation with `-Wall -Wextra -Werror`.
  - Status: `PENDING`

---

## 3. Android (Current Official Requirements Checked 2026-12-29)

- [ ] **3.1 Target API Level >= 36 (Android 16)**
  - Official requirement (Google Play, effective Aug 31, 2026): new apps and updates must target API 36+.
  - Command: Check `android/app/build.gradle.kts` (`compileSdk = 36`, `targetSdk = 36`).
  - Expected: Already compliant (`36`).
  - Status: `PASS` — verified in `android/app/build.gradle.kts`.
- [ ] **3.2 Release signing must NOT use debug keystore**
  - Fix: Configure `signingConfigs.create("release")` to read from untracked `keystore.properties` or env vars (`PHONECAM_KEYSTORE_*`), and leave unsigned if absent (never sign release builds with debug key).
  - Status: `PENDING` (user must generate & guard their own release keystore — agent will NOT touch signing keys).
- [ ] **3.3 Enable Android Lint on release builds**
  - Fix: Set `lint { abortOnError = true; checkReleaseBuilds = true }` in `android/app/build.gradle.kts` and add `proguard-rules.pro` for R8.
  - Command: `cd android && ./gradlew lintRelease`
  - Expected: 0 errors, report generated in `android/app/build/reports/lint-results-release.html`.
  - Status: `PENDING`
- [ ] **3.4 Backup & data extraction policy**
  - Fix: Set `android:allowBackup="false"` and add explicit `data_extraction_rules.xml` / `full_backup_content.xml` (no implicit cloud backup of port/settings).
  - Status: `PENDING`
- [ ] **3.5 Minimum permissions review**
  - Current permissions: `CAMERA`, `INTERNET`, `ACCESS_NETWORK_STATE`, `ACCESS_WIFI_STATE`, `WAKE_LOCK`, `FOREGROUND_SERVICE`, `FOREGROUND_SERVICE_CAMERA`, `POST_NOTIFICATIONS`.
  - Action: Verify every single one is actively used; do NOT add any permissions.
  - Status: `PENDING`
- [ ] **3.6 Google Play policy & Data Safety declaration**
  - Action: Document camera usage, foreground service justification (`camera`), local-only streaming, zero analytics/ads/cloud collection in `PRIVACY.md`.
  - Note: Package ID `dev.phonecam` must be confirmed/owned on Play Console before publishing.
  - Status: `PENDING`
- [ ] **3.7 Play Protect pre-launch / production verification**
  - Expected: Clean install & Play Protect scan via real signed APK/AAB on Play Console internal testing / physical device.
  - Status: `BLOCKED` — requires user's release keystore & Play Console account.

---

## 4. Windows (Current Official Requirements Checked 2026-12-29)

- [ ] **4.1 Code signing with Authenticode + RFC 3161 timestamping**
  - Official standard: CA/Browser Forum max code-signing cert lifetime is **460 days** (since March 1, 2026). Must timestamp (`/tr`, `/td sha256`) using EV/OV certificate or Azure Trusted Signing (Artifact Signing).
  - Expected: Signed `PhoneCamFilter.dll`, `phonecam-receiver.exe`, `phonecam-service.exe`, and installer.
  - Status: `BLOCKED` — requires user's code-signing certificate / Azure Trusted Signing subscription.
- [ ] **4.2 SmartScreen reputation building**
  - Official model: Reputation is tied to verified publisher identity + download telemetry; new certs may temporarily show "Unrecognized App" until clean history accumulates.
  - Status: `BLOCKED` — happens after publishing signed binaries.
- [ ] **4.3 Least privilege & installer/uninstaller behavior**
  - Fix: Remove `-EncodedCommand` in `setup.ps1` / `uninstall.ps1`; pass plain script path or elevate `regsvr32` cleanly; add proper `PhoneCamFilter.dll` version info resource if desired; respect `-NoAutoStart` and Task Manager disabled flag.
  - Status: `PENDING`
- [ ] **4.4 Windows App Certification Kit (WACK)**
  - Command: `appcert.exe` on Windows 10/11 SDK
  - Expected: Pass applicable checks for packaged installer (if distributing MSIX/installer).
  - Status: `BLOCKED` — requires Windows SDK host.

---

## 5. Antivirus & Malware Scans

- [ ] **5.1 Microsoft Defender scan on Windows release binaries**
  - Command: `MpCmdRun.exe -Scan -ScanType 3 -File <path>` (Windows)
  - Expected: Zero threats detected. Submit false positives (never evade) to Microsoft Security Intelligence (WDSI) if flagged.
  - Status: `BLOCKED` — requires Windows host & built `.exe`/`.dll` binaries.
- [ ] **5.2 ClamAV scan on Linux/release artifacts**
  - Command: `clamscan -r <artifact-dir>`
  - Expected: Zero threats detected.
  - Status: `BLOCKED` — `clamscan` not installed on this host.
- [ ] **5.3 VirusTotal scan of final release artifacts**
  - Expected: Clean detection ratio; draft false-positive reports for any single-engine heuristic hits.
  - Status: `BLOCKED` — requires explicit user approval before uploading any file.
- [ ] **5.4 Google Play Protect scan**
  - Expected: No warnings when installing signed release APK.
  - Status: `BLOCKED` — requires user's release keystore & Android device.

---

## 6. Release Readiness

- [ ] **6.1 `PRIVACY.md` (Play Store & user transparency)**
  - Expected: Clear plain-English statement of permissions, local-only video streaming, zero telemetry/cloud storage, contact placeholder.
  - Status: `PENDING`
- [ ] **6.2 `SECURITY.md` (threat model, reporting, LAN warning, signing guidance)**
  - Expected: Clear security disclosures, vulnerability reporting path, release signing instructions for maintainers.
  - Status: `PENDING`
- [ ] **6.3 `CHANGELOG.md` (versioned release notes)**
  - Expected: Documents `1.0.0` baseline and `release-hardening` changes.
  - Status: `PENDING`
- [ ] **6.4 SHA-256 checksums for built release artifacts**
  - Command: `sha256sum <artifacts> > SHA256SUMS.txt`
  - Expected: Verifiable checksums generated for every built artifact.
  - Status: `PENDING`
- [ ] **6.5 Reproducible build checklist**
  - Action: Document pinned Gradle/AGP/Kotlin versions, JDK, SDK/build-tools, and Windows compiler versions.
  - Status: `PENDING`
