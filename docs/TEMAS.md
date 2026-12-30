# Themes

Appearance is resolved by `src/ui/themes.blood` from palette records in `themes/builtins.blood`. Each built-in record contains a name, background, panel color, accent and a light/dark flag. Colors are RGB values converted by the native UI renderer. There are 22 choices. Bonfire is the default. Ember and Bloodstone remain available in the theme gallery.

Settings → Themes applies a palette immediately. **Try 30s** previews a palette for 30 seconds. The expiration timer is tied to that preview, so selecting another preview can start a fresh timer. **Roll back** uses the previously selected palette. **Custom palette** enables editable RGB hex values for the accent and chat background. Theme choices are saved in SQLite.

The palette record is an internal format. Importable theme packages, external assets and layout scripting are pending.
