# Troubleshooting

## No text in the corner
- `mad2patch.dll` must be in `rtplugins`, not next to `Mad2.exe`.
- `Hud=0` in the ini hides the text.

## The game doesn't start
- **Smart App Control (Windows 11)** blocks unsigned programs that Microsoft doesn't know. That includes this DLL.
- **The Documents folder.** The game ends itself before any window if it can't create `Documents\Activision\Madagascar 2`. Right-click Documents > Properties > Location > Restore Default, and make sure there's no *file* called `Activision` in there.
- **The folder name.** The game doesn't start from a folder with letters your Windows language doesn't have (for example Cyrillic on an English Windows). It's the same without the DLL.
- **Shortcuts.** "Start in" must be the game's folder.

## No text in the menu, or loading never ends
This happens without the DLL (or with a version before 1.3) if you have several versions of the game, like the Russian and the normal one. They share one language setting. Update the DLL, or set the language back in the Command Prompt:

```
reg add "HKCU\Software\Activision\Madagascar 2" /v Language /t REG_SZ /d en /f
```

To choose a language for each copy, use `Language=` in its `mad2patch.ini`.

## The game is suddenly in English
Since version 1.3 English is the default. Write your language in `mad2patch.ini`, for example `Language=ru`. If the line isn't there, add it.

## No mad2patch.ini shows up
The folder is write protected, which is normal in `Program Files`. The game still runs with the default settings. You can create the file yourself, or move the game somewhere else.

If there's also a `mad2patch.ini.txt` (Windows likes to hide the `.txt`), that one is used.

## Stuck at "Saving..."
The original waits forever if a save can't be written. With the DLL you get the game's own question after a few seconds, and you can continue without saving. The reason is usually that Windows blocks the Documents folder ("controlled folder access" in Windows Security), or that Documents is on a network drive.

## The crash file
`mad2patch_crash.txt` in `rtplugins` says when the game crashed, in which level and at which place in the code. New crashes are added at the end. It has no names or personal folders in it, and nothing is sent anywhere. It only knows about crashes, not freezes, and it can't be written in a protected folder.
