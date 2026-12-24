<div align="center">

  <img src="banner.png" alt="After the Finale — The story ends. The world doesn't." width="100%" />

  <br />

  **Stay in free roam. Make the ending yours.**

  <a href="https://github.com/matz-l0l/AfterTheFinale/releases/download/v0.3.0-alpha/AfterTheFinale.asi"><img src="https://img.shields.io/badge/DOWNLOAD-ASI-EC407A?style=for-the-badge&logo=github&logoColor=white" alt="Download ASI" /></a>
  <a href="https://github.com/matz-l0l/AfterTheFinale/releases/tag/v0.3.0-alpha"><img src="https://img.shields.io/badge/RELEASE-v0.3.0--alpha-15A6C8?style=for-the-badge" alt="Version 0.3.0-alpha" /></a>
  <a href="https://github.com/matz-l0l/AfterTheFinale/issues"><img src="https://img.shields.io/badge/REPORT-AN_ISSUE-38465A?style=for-the-badge&logo=github&logoColor=white" alt="Report an issue" /></a>

  [Installation](#installation) · [Controls](#controls) · [Compatibility](#compatibility) · [Source & testing](#source--testing)

</div>

---

## Keep the world open

**After the Finale** is a lightweight native Windows x64 ASI plugin for ViceHook. It hides the final mission marker and blocks its trigger when you opt in, letting you continue free roaming at your own pace.

| Feature | What it does |
| :--- | :--- |
| **Free roam** | Hides the final story mission marker and disables its trigger. |
| **Persistent preference** | Remembers the setting after restarting the game. |
| **Automatic reapplication** | Checks every five seconds when enabled and reapplies the block after save reactivation. |
| **Guarded writes** | Validates the exact active story node and avoids changes during active missions or autosaves. |
| **Native & lightweight** | About 16 KB; no Lua dependency or direct save-file edits. |

## Installation

1. Close the game and back up your save.
2. [Download AfterTheFinale.asi](https://github.com/matz-l0l/AfterTheFinale/releases/download/v0.3.0-alpha/AfterTheFinale.asi).
3. Remove any older copies of the plugin. Place the ASI in your ViceHook mods directory.
4. Load your save, enter free roam and press <kbd>Page Down</kbd> once to enable the block.

> [!IMPORTANT]
> The block is **off by default**. Disable it before replaying the story. This is an alpha release, so keep save backups and use only a supported build.

## Controls

| Key | Action |
| :---: | :--- |
| <kbd>Page Down</kbd> | Toggle the automatic block; restore the entry when safe. |
| <kbd>Page Up</kbd> | Read-only status check. |

The preference is stored in `AfterTheFinale.ini` next to `ViceHook.log`.

## Compatibility

| Component | Supported target |
| :--- | :--- |
| Game build | Xbox Series 1.0.2.1 / VODKA |
| Hook | ViceHook 0.29.2 |
| Platform | Windows x64 / native ASI |
| Other builds | Unsupported |

## Source & testing

The full [release archive](https://github.com/matz-l0l/AfterTheFinale/releases/download/v0.3.0-alpha/After-the-Finale-0.3.0-alpha.zip) includes the tested ASI, source code and offline tests.

- Eight simulated PE machine-code scenarios passed.
- The initial tester confirmed that the save-reload fix works in game.
- Broader compatibility and performance testing is still pending.

**Build:** on Linux x86-64 with GCC, GNU binutils (PE support) and Python 3, run:

```bash
bash build.sh
```

The output is `AfterTheFinale.asi`. Only original plugin source and the compiled plugin are provided; no game files or third-party loaders are included.

---

<div align="center">

  <sub>AFTER THE FINALE &nbsp;·&nbsp; A single-player project by <a href="https://github.com/matz-l0l">matz-l0l</a></sub>

</div>
