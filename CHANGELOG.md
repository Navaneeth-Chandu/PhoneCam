# Changelog

All notable changes to PhoneCam are documented in this file.

## [Unreleased] — `release-hardening`

### Security
- **Android `StreamServer`:** Added bounded request-line/header/query parsing, connection and stream client caps, HTTP security headers (`CSP`, `X-Content-Type-Options: nosniff`, `X-Frame-Options: DENY`, `Referrer-Policy: no-referrer`), HTTP method enforcement, and `Origin`/`Sec-Fetch-Site` CSRF protection on `/cmd`.
- **Android Manifest & Backup:** Removed unused `ACCESS_WIFI_STATE` permission, disabled automatic cloud backup (`android:allowBackup="false"`), and added explicit `backup_rules.xml` and `data_extraction_rules.xml`.
- **Android Release Build:** Removed debug signing fallback from `release`, wired optional untracked `keystore.properties` / env vars (leaving builds unsigned when unconfigured), enabled `isShrinkResources`, added `proguard-rules.pro`, and enabled Android Lint checks on release builds (`abortOnError = true`, `checkReleaseBuilds = true`).
- **Windows Shared Memory (`phonecam_shm.h` / `PhoneCamFilter.cpp`):** Replaced overly permissive `WD`/`AC` `GA` DACL with owner SID + `SYSTEM` full access and read/sync-only access for `ALL APPLICATION PACKAGES`, plus strict header/slot bounds validation.
- **Windows Service & Receiver:** Added `SetDefaultDllDirectories(LOAD_LIBRARY_SEARCH_SYSTEM32)` and `SetSearchPathMode` hardening, bounds-checked `wcsncpy`/`snprintf` usage, accurate `Host` header, and packet dimension/port validation.
- **Windows Installer/Uninstaller:** Removed Base64 `-EncodedCommand` elevation calls and switched `Bypass` flags to `RemoteSigned` to reduce false-positive AV heuristics and improve transparency.
- **Linux Receiver:** Replaced `strcat` with bounds-checked `snprintf`, added port and frame-dimension validation, and sent accurate `Host` header.
- **Repository Hygiene:** Expanded `.gitignore` for signing keys, certificates, keystores, `.aab`, `.env*`, and release checksums.

### Added
- JUnit security unit tests for `StreamServer` request/query/CSRF validation.
- `PRIVACY.md`, `SECURITY.md`, `CHANGELOG.md`, and `TODO.md` release checklist.

## [1.0.0]

- Initial public release of PhoneCam for Android (`Camera2`, H.264/MJPEG), Linux (`v4l2loopback`), and Windows (DirectShow virtual camera, receiver, and background service).
