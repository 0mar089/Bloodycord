# Discord account linking

Bloodycord opens on a Discord linking screen. **Continue offline** opens the local preview. The build has no active QR link, Discord session, or post-login synchronization.

Yapfast uses Discord's private desktop session handoff. Discord's public documentation describes QR sign-in for its own desktop and web clients and a separate device authorization flow for the Social SDK. The authorization flow grants the scopes approved for an application. [Discord desktop QR sign-in](https://support.discord.com/hc/en-us/articles/360039213771-QR-Code-Login-FAQ) · [Discord device authorization](https://docs.discord.com/developers/discord-social-sdk/development-guides/account-linking-on-consoles)

The current integration boundary is the startup screen and the SQLite-backed workspace. The cache opens before the UI and supplies local servers, channels and messages. The Friends view uses sample data. No post-login RSS measurement is available.
