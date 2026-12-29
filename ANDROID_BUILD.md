# Bad Thef Auto Android APK

The Android app is a fullscreen WebView shell around the current mobile browser game.

## Build
GitHub Actions workflow: **Build Bad Thef Auto APK**.

Every push to `main` packages the current root `index.html` as an Android asset and builds:
`app/build/outputs/apk/debug/app-debug.apk`.

The APK is uploaded as the workflow artifact **Bad-Thef-Auto-APK**.

## Install
Download `Bad-Thef-Auto-debug.apk` from the successful Actions run, install it on Android, and allow installation from the browser/files app if Android asks.

This is a debug APK, not a Play Store-signed release. The game itself remains a WebGL browser prototype running inside Android WebView.
