# Changelog

[Summary](CHANGELOG.md) · [Español](CHANGELOG.es.md) · [简体中文](CHANGELOG.zh-CN.md)

## Unreleased

**Documentation**

- The READMEs in the three languages show pictures of the real window with made-up people, say on which systems it has been tested and on which it has not, and how to see the demo without an account. `tools/yapfast/readme_demo.py` makes them. The window has not been tested on Windows or macOS.

**Security**

- The documents now say that Bloodycord identifies to Discord as Firefox, that it is still an unofficial client, and that the account can be banned.

**Voice calls**

- On Linux you can join voice channels of servers and call or answer one person, with sound both ways: mute, deafen, pick the microphone and the output, see who speaks, and stay in the call while you browse. The interface follows Yapfast. Checked against a local voice server with Discord's encryption and synthetic sound, **not with the real Discord**. No video, screen sharing or group calls. Building needs `libopus-dev`, `libsodium-dev`, `libspeexdsp-dev` and `libpulse-dev`, and `scripts/build-libdave.sh` for the encryption. [Details](docs/VOZ.md) (Spanish).
- Calls sound steadier: the wait follows the network, and the speakers and the microphone each keep their own pace. Nothing is cut in the local checks with PulseAudio and PipeWire, with clocks that disagree, with pauses of the network and with a busy computer.
- The green border no longer stays on this account because of a fan or of the other person's voice from the speakers. The microphone learns how the room sounds.
- Noise suppression, echo cancellation, automatic gain and both volumes, in Settings, Voice. Some echo can remain without headphones.
- Soft sounds, made by the program, for muting, deafening, entering and leaving a call, and for incoming and outgoing calls. Settings, Sounds has a switch and a volume.
- The code for calls and for signing in now exists on Windows and macOS: microphone, speakers, encryption and the system's keyring. It builds and its tests pass on GitHub's computers, but nobody has opened the window, signed in or called there. `scripts/native-deps.ps1` and `scripts/native-deps.sh` get the libraries.

**Messages**

- With a Discord account you can edit and delete messages, reply, react, pin, forward to up to five places and mark as unread. The menu, the bar under the pointer, the reactions, the edit box, the pinned messages and both dialogs follow Yapfast. Nothing changes on screen before Discord accepts, a refusal says why, and nothing is sent twice. The menu only offers what the permissions allow. Checked against the local fake server and with unit tests, not against the real Discord. A pinned message that this device has not loaded can't be opened from the list yet.
- Read marks go to Discord and come from it (Settings, Discord). Reads within a second travel together, and a channel only counts as read while the window has the keyboard. X11 does not tell which window has it, so there an open channel always counts. Channels that you can't access can show locked; Bloodycord never asks for what they hold. Role changes made while connected don't update the permissions until the next connection.
- `tools/yapfast/reference.py` runs Yapfast with its own made-up people and takes captures, to compare both programs. It never uses an account.
- The composer, the box that edits a message and "About me" take several lines: Shift+Enter adds one, long lines wrap, and the box grows up to half the window. Selection with the mouse and the keyboard, word steps, copy, cut, paste, undo and redo work in all three, and an emoji goes where the caret is. Text from an input method is shown while it is composed, but its candidate window does not follow the caret.
- The conversation follows Yapfast: the header of a direct message with the person's activity, the welcome at its start, dividers, and the spacing between messages. The bar over a message no longer vanishes when the pointer reaches its buttons.
- A second comparison with Yapfast, live and at two window sizes, fixed the messages: titles, quotes, lists, nested marks, real italics, dates, named links, mentions with the current name, full link cards, spoiler pictures, and Chinese, Japanese, Korean, Thai and Devanagari letters, which were blank. Replies show who and what they answer, and can stop notifying. The channel topic is in the header, and a "NEW" line marks where you left off.
- Discord polls, which showed as empty messages, can be read and voted in. Messages that bots build from parts show their text, pictures and buttons, but only links can be pressed. You can't create or close polls yet.
- The GIF, emoji and sticker picker follows Yapfast, and Discord's own stickers load now. Before, they never did.
- The quick switcher lists the places you opened and those with mentions, finds by kind (`@`, `#`, `!`, `*`) and works with the arrow keys. Servers and channels have a real menu instead of sample settings. Muting there only counts on this device. With an account, "Events" and "Browse Channels" no longer show, because they only held samples.
- Pinned messages keep their format, and notices no longer reveal spoilers. All of this was checked with unit tests and the local fake server, not with the real Discord.

**License**

- Bloodycord is now free software under the GPL, version 3 or later, the license of Yapfast. That allows porting parts of its interface, which the notices list file by file.

**Profiles, statuses, friends and settings**

- Animated avatars, avatar decorations, nameplates and profile effects move. They used to stay on their first frame. As in Yapfast, they start when the pointer is on the card, the row or the message group, and stay still otherwise. Animated banners always move. Settings, Accessibility and Appearance turn them off. Compared in a real window with Yapfast and the fake server, not with real Discord.
- Frames around the profile card, the fonts of name styles, and nameplates with Yapfast's colors.
- In a server, people show the nickname, avatar, role color and cosmetics they have there. The member list adds the role icon, the owner's crown, the boost gem, the timeout clock, the app tag and the icon of what each person does.
- The activity on a profile uses the game's icon when it has no picture, and its buttons ask before opening a page and say where it goes.
- The profile card opens beside the list or the avatar and no longer moves when pressed. Its banner is centered. A right click on the avatar shows it large.
- New bottom bar: avatar with status, a second line with the custom status, and microphone, headphones and settings. The menus beside the microphone and the headphones explain that there is no audio yet.
- Account card with edit profile, status, custom status, copy ID and settings.
- Custom status with an emoji picker, expiry and removal. The dialog stays open until Discord answers and shows the error if it refuses.
- Editor for your own profile, main or per server: name, pronouns, avatar, banner, color and "About me", with a preview, a counter and a notice of unsaved changes. What needs Nitro is disabled and says so.
- Other people's profiles as a card, as the side panel of direct messages and as a full window: banner, badges, roles, activity, private note, linked accounts, and friends and servers in common.
- Friends: send, accept, ignore and cancel requests, remove, block and unblock. A requests page with received, sent, message and spam requests. Nicknames that only you see.
- Rebuilt settings: 19 pages with search. New ones include desktop notifications, link previews, shortening long messages, splitting those over 2,000 characters, removing tracking from links, replying without a mention, date format, font, start with the system, automatic idle, streamer mode, and recording shortcuts by pressing the keys.
- Linked accounts and authorized apps: list, show on the profile, unlink and remove access.
- What needs something Bloodycord doesn't have (audio, plugins, updates) is disabled and explains what is missing.
- Discord may ask for a CAPTCHA when adding somebody. Bloodycord doesn't solve it: it says to do it in the official client.
- The settings window, the account menu, the custom status dialog, the friends and requests screens and the home sidebar are now ported from Yapfast, with its icons, and were compared side by side with it at 1280×800. New with them: friends' activity in an "Active Now" column, a box that filters conversations, one row for a person's friend request and message, and settings that can be reset card by card. Tested with made-up accounts only.
- Themes: Yapfast's 21 built-in themes with their exact colors (seven are new, and Void, Graphite and Lavender change to Yapfast's), a tile for each, an editor for all 44 colors with a picker, import and export in Yapfast's file format, and its public catalog on GitHub, from which only colors are taken. The two "own colors" become a theme of your own. Tested with files and packages made up for the tests. The catalog was not opened from the program.
- Settings pages follow Yapfast's names, explanations, sliders with marks and info buttons. Messages and Accessibility show an example that changes with them, Discord lists blocked accounts, and Streamer Mode and About have their cards. Compared with Yapfast at 1280×800.
- Profiles are now ported from Yapfast: the card, the side panel and the full window with the Board, Activity, Wishlist, mutual friends and servers tabs. They show avatar decorations, nameplates, server tags, profile effects, the two theme colors and the colors of names. Each can be turned off. Effects and decorations stay still, name fonts are not drawn, and activity buttons are left out.
- More than one account can be signed in on a computer. Switch Accounts in the account menu lists them, and Manage Accounts adds one with the QR code, switches, and signs out of one at a time. Each account has its own keyring entry, its own cache file and its own preferences. The account on screen stays connected while another one signs in, and nothing written for one account can leave as another. A session saved by an older version moves to its own entry. One account is connected at a time, so the others get no notifications. Tested only against the local fake server.
- The Profiles page follows Yapfast's: Main Profile and Per-server Profiles tabs, the banner color with its code and nine swatches, the two theme colors with a picker (Nitro only), and a preview with the decoration, status and theme that the profile will have. Leaving with unsaved changes is refused, and the bar turns red and shakes. Theme colors were not tried on real Discord.
- Tray icon with a menu (open, streamer mode, quit). `Close to tray` closes the window and keeps the session, and the icon opens it again. Without a tray, closing the window still quits. Checked on X11 and on a headless GNOME Wayland session with a stand-in for the tray; not tried on a real KDE or GNOME panel.
- Global shortcuts to open Bloodycord and to switch streamer mode, through the desktop's GlobalShortcuts portal. The setting says so when the desktop has none, as GNOME 46. Checked with a stand-in for the portal only.
- Streamer mode hides what you choose (usernames, names, avatars, messages, profile details, statuses, servers and more) as shapes or bars, shows it under the pointer, and turns on while a capture program runs. Soft and Strong draw as Hidden, as Yapfast does with the GPU. Own names inside menus and accessibility labels are not covered.
- The log in Advanced has Copy and Clear.
- Compared with Yapfast at 1280 × 800 and 960 × 600. The menus of people and servers have its size and icons, a long message request takes two lines, a name plate shows only on the pointed or open conversation, and the profile stays beside a direct message in a 960 px window. What still differs is in UI_PARITY.md.

Tested with sample data, a local server that imitates Discord, and the window on a virtual screen. **Not tested** with a real Discord account, nor the notifications and the automatic start on a real desktop.

## v0.0.6-alpha · 2026-12-30

**Discord account (Linux only)**

- QR sign-in, with the token in the system keyring and never in SQLite.
- Servers, categories, channels, direct messages, friends and the latest 50 messages per channel.
- Live messages over the Gateway, including a subscription to the open server so that large servers deliver them.
- Send text messages and replies, load older messages and open a direct message from the friends list.
- Profile pictures, server icons, images in chat, link previews, server emoji and stickers. A click opens an image at full size.
- Send images and other files, up to ten per message, and stickers.
- "Is typing" notices in direct messages, groups and server channels, in both directions: Discord is also told when you write.
- Each person's status (online, idle, do not disturb, offline or on a phone) and custom status or activity, in direct messages, friends, profiles and the member list. The Online tab of Friends works with an account.
- The server's own member list, grouped as in Discord, with the first 100 people.
- Account card over the user panel, to change your status and set a custom status that can clear itself.
- Animated emoji, stickers (Lottie too), GIF files and GIF links move while they are on screen. **Reduced motion** keeps them still.
- GIF tab in the picker: popular searches, trending GIFs and search. A click sends the GIF.
- If Discord asks for a CAPTCHA, the person completes it in their browser. Bloodycord never solves it.

**Interface**

- The window has its own title bar and can be moved, resized, minimized and maximized. The power button is gone.
- Yapfast's sizes, layout and default theme (Bonfire), with DM Sans and filled icons built in. Added the Yap theme.
- Emoji in color in messages and reactions. The picker has 1906 emoji with search, categories and recent ones.
- Message times and dates use the local time zone.
- Vector icons, pixel scrolling, unread counts and direct message previews.
- One wheel step moves the chat 120 px instead of 24, with a short animation.
- Fixed letters being lost when several keys arrived in one frame, and the newest message being cut off.
- Fixed the wheel not getting back to the newest message after scrolling up through a long history.

**Packaging and platforms**

- `.deb` package that declares every dependency, including the keyring tool and the file dialog.
- Portable `.AppImage` and `.tar.gz` with the libraries, the keyring tool and a file dialog inside, for other Linux systems with glibc 2.38 or later. [Details](docs/PAQUETES.md).
- [Downloads on GitHub](https://github.com/0mar089/Bloodycord/releases), built and published automatically from a tag.
- Updated to Blood 0.0.28. TLS now uses AWS-LC, built into the program, instead of the system OpenSSL.
- Build scripts for Linux, macOS and Windows. The macOS CI job is started by hand.
- README in English, Spanish and Chinese.

**Verification**

- `blood check`, 46 of 46 tests and `scripts/check-session.sh` against a local server, with stand-ins for the browser and `secret-tool`.
- First test with real Discord on 2026-12-30: the phone approved the QR code, and Discord then asked for a CAPTCHA. The CAPTCHA page was added afterwards.
- Later that day the owner signed in to real Discord, chatted and saw other people's profile pictures. In a later version, the owner confirmed that stickers, GIFs and server icons work.
- **Not confirmed on real Discord:** the new TLS library (that sign-in used OpenSSL), sending files, stickers and GIFs, GIF search, live messages in large servers, typing notices, statuses, the member list and changing your own status.
- The `.deb` was checked with a simulated installation on Ubuntu 24.04, not a real one.
- Before each release, GitHub opens the portable package in Debian 13, Ubuntu 26.04, Fedora, Arch and openSUSE containers with software graphics. **Not tested:** real desktops of those systems, KDE, NVIDIA cards, or signing in to Discord from the published files.
- After trying the application on 2026-12-30, the owner reported that it works well, without listing which features.

## v0.0.5-ui-parity · 2026-12-30

- Bonfire became the default palette, with the system font and Yapfast-style dimensions.
- Folding channel sidebar, message actions on hover and profile cards.
- The window closes correctly from inside the application.
- Updated to Blood 0.0.27.
- **Verification:** `blood check`, 12 of 12 tests, GPU build and a real window in Xvfb. The GNOME close button on Wayland was not checked.

## v0.0.4-repo-organizado · 2026-12-29

- Application, interface, core, storage and platform code grouped under `src/`, with separate folders for tests, themes and translations.
- Build script, automatic checks on GitHub and a command that renders the interface to a PNG.
- No new features for the user.
- **Verification:** `blood check`, 11 of 11 tests, GPU build and PNG render.

## v0.0.3-ui-alpha · 2026-12-29

- Offline interface: navigation, chat, search, drafts, direct messages, friends, profiles and settings, with sample data.
- 21 themes that change live and navigation in 12 languages.
- Preferences and local history stored in SQLite.
- **Verification:** 11 of 11 tests and a real window in Xvfb. In one sample, memory was about 124.5 MiB after 2 s, above the 30 MB goal, and idle CPU was 0.043% of one core. [Conditions](docs/BENCHMARKS.md).

## v0.0.2-alpha · 2026-12-29

- SQLite cache on disk with versioned migrations, loaded before the interface.
- **Verification:** 2 of 2 tests. The window could not be opened yet because `wgpu-native v29` was missing.

## v0.0.1-alpha · 2026-12-29

- First native interface that compiles: servers, channels, messages and members.
- Initial architecture, limitations and roadmap documents.
- **Verification:** `blood check` and build. There were no tests, and the window could not be opened.
