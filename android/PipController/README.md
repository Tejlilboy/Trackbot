# Pip Controller (Android)

A full-screen, landscape-only app that opens Pip's controller. It's a wrapper: the actual
controls are the page Pip serves from his firmware (firmware/Trackbot/WebApp.h), so firmware updates
change the app too. No reinstall needed.

It finds Pip by trying: the last address that worked, then http://pip.local (same home WiFi),
then http://192.168.4.1 (Pip's own hotspot "Pip", password pip12345). If none answer it shows
Retry plus a box to type Pip's IP (printed in the Serial Monitor at boot).

## Build the APK (Android Studio)
1. File > Open > this PipController folder. Let Gradle sync (first time downloads the build tools).
   If it offers to upgrade the Android Gradle Plugin, accept.
2. Build > Build App Bundle(s) / APK(s) > Build APK(s).
3. The APK lands in app/build/outputs/apk/debug/Trackbot.apk ("locate" link in the popup).
   Or plug the phone in with USB debugging on and press Run.
