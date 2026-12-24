# After the Finale

A small native Windows x64 ASI plugin for ViceHook that lets you continue free roaming without accidentally starting the final story mission.

**Version:** 0.3.0-alpha  
**Tested target:** ViceHook 0.29.2 and Xbox Series build 1.0.2.1 (VODKA). Other versions are not supported.

## Download and installation

Download `AfterTheFinale.asi` from the [release page](https://github.com/matz-l0l/AfterTheFinale/releases). Close the game, back up your save, remove any previous versions of this plugin, and place the ASI in your ViceHook mods directory. Do not install multiple copies.

Load your save and enter free roam. Press **Page Down** once to enable the automatic block. It is off by default.

| Key | Action |
| --- | --- |
| Page Down | Toggle final mission block; restore the entry when safe |
| Page Up | Read-only status check |

The plugin remembers your preference in `AfterTheFinale.ini` next to `ViceHook.log`. It checks for reactivation every five seconds when enabled and only applies a change after validating the exact active story node. It does not directly edit save files or force-complete missions.

Disable the plugin before replaying the story. This is an alpha release; keep save backups and report issues with your game build, ViceHook version, and relevant log excerpts (remove personal paths first).

## What's new in 0.3.0-alpha

- Persistent opt-in across restarts.
- Automatic reapplication after reloading a save.
- Version checks and story-state validation before writes.
- Eight simulated PE machine-code tests passed; the save-reload fix was also confirmed by a player in game.

## Build from source

On a Linux x86-64 environment with GCC, GNU binutils (including PE support) and Python 3, run `bash build.sh`. The output is `AfterTheFinale.asi`.

Only the original plugin source and compiled plugin are provided; no game files or third-party loaders are included.
