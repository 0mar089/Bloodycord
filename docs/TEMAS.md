# Themes

A theme is 42 colors, whether it is dark, and two optional ones ("pill" and "header") that follow the text and the chat until they have their own. `themes/skins.blood` holds Yapfast's 21 built-in themes with their exact colors, and `themes/builtins.blood` lists them with the nine that Bloodycord had before. Those nine name three colors, and `src/app/themes.blood` works out the rest. Bonfire is the default.

`chrome` in `src/ui/components/components.blood` turns the applied theme into the colors that the views use.

- **Settings → Appearance** applies a theme with one press, filters by dark or light, and imports one from a file or the clipboard.
- **Settings → Themes → Create** copies any theme and changes every color, by its code or with a picker. The window shows the change at once. Nothing is saved until Save.
- **Marketplace** lists Yapfast's public catalog (`github.com/yapfast/themes`), and **Add from URL** reads the `theme.json` of a public GitHub repository. Nothing is asked for until the person presses the button, and GitHub sees their address then. Only colors are taken. A gradient becomes its middle color, and art, fonts, shapes, sounds and layouts are left out.

Themes made here are rows `own_theme:N` of `ui_preferences`, in the same JSON as an exported file. The format is Yapfast's (`yapfast-theme`, version 1), so a file works in both programs. Files over 64 KB and packages over 256 KB are refused, and a package cannot change the colors that warn.
