# PhantomLink – Telepresence Bot

PhantomLink is a Google Meet add-on controlled telepresence robot.
It connects a Google Meet side panel UI to an ESP32 firmware via Firebase Realtime Database.

## 🚀 Features

- Control a mecanum-wheeled robot directly inside Google Meet.
- Real-time movement commands sent through Firebase.
- Google Meet Add-on integration (side panel).
- Firebase hosting for web interface.
- Arduino (ESP32) firmware to receive and execute commands.

## ⚙️ Setup Instructions

### 1. Firebase Setup

- Go to Firebase Console
- Create a new Firebase project.
- Enable Realtime Database.
- Copy your Firebase credentials:
  ```apiKey, authDomain, databaseURL, projectId, etc.```
- Paste them into:
  ```SidePanel.html (Firebase config section), firmware.ino (firebaseHost).```

### 2. Google Cloud Setup

- Open Google Cloud Console
- Create a new Cloud Project.
- Enable:
  ```Google Workspace Add-on API, Google Workspace Marketplace SDK```
- In Marketplace SDK > Manage > HTTP Deployment:
- Create a new deployment.
- Paste the de-credentialized manifest JSON below:
```json
{
  "addOns": {
    "common": {
      "name": "PhantomLink",
      "logoUrl": "https://YOUR_PROJECT_ID.web.app/logo.png"
    },
    "meet": {
      "web": {
        "sidePanelUri": "https://YOUR_PROJECT_ID.web.app/SidePanel.html",
        "logoUrl": "https://YOUR_PROJECT_ID.web.app/logo.png",
        "addOnOrigins": ["https://YOUR_PROJECT_ID.web.app"],
        "darkModeLogoUrl": "https://YOUR_PROJECT_ID.web.app/logo.png"
      }
    },
    "httpOptions": {
      "granularOauthPermissionSupport": "OPT_IN"
    }
  }
}
```
- Save & install → the add-on will be installed for your account.

### 3. Hosting the Web App

From the Web/ directory:
```bash
cd Web
firebase init
firebase deploy
```

### 4. Running the Firmware

- Open firmware.ino in Arduino IDE (or PlatformIO).
- Replace:
```ssid → with your Wi-Fi SSID.```
```password → with your Wi-Fi password.```
```firebaseHost → with your Firebase Realtime DB URL.```
```Upload to your ESP32 board.```

## 🎮 Using PhantomLink

  Open a Google Meet.
- Click Meeting Tools → PhantomLink.
- Use the side panel controls:
- ⬆️ ⬇️ ⬅️ ➡️ → Move bot.
- ↺ / ↻ → Rotate.
- 🐌–🚀 slider → Adjust speed.
- Commands are sent from SidePanel.html → Firebase DB → ESP32 firmware.
