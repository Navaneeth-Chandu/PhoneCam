# Privacy Policy — PhoneCam

**Effective date:** 2026-12-29

PhoneCam is an open-source application that streams video from your Android device directly to your own computer over USB (ADB) or your local Wi-Fi network.

## Data Collection

- **No accounts, no ads, no analytics, no telemetry.**
- **No cloud servers.** Video and settings never leave your device except directly to a receiver you connect over USB or your local network.
- **No audio recording or storage.** PhoneCam captures video only when you grant camera permission and run the app.

## Permissions Used (Android)

| Permission | Purpose |
|---|---|
| `CAMERA` | Captures live video from your selected camera sensor. |
| `INTERNET` | Serves the video stream and local web control UI on your chosen port (default `47470`). |
| `ACCESS_NETWORK_STATE` | Displays your phone's local Wi-Fi IPv4 address inside the app. |
| `WAKE_LOCK` | Prevents the phone and Wi-Fi radio from sleeping during an active stream. |
| `FOREGROUND_SERVICE` / `FOREGROUND_SERVICE_CAMERA` | Keeps the camera stream running with a persistent notification while you switch apps or dim the screen. |
| `POST_NOTIFICATIONS` | Displays the ongoing streaming notification on Android 13+. |

## Local Storage & Backups

- Preferences (selected camera, resolution, codec, port, mirror mode) are stored locally in Android `SharedPreferences` (`MODE_PRIVATE`).
- Cloud backup and device transfer are disabled (`android:allowBackup="false"`).
- On Windows, optional saved Wi-Fi fallback targets are stored in `%APPDATA%\PhoneCam\target`.

## Contact

For privacy or security questions, open an issue at `https://github.com/Navaneeth-Chandu/PhoneCam/issues`.
