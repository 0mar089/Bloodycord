# Third-party notices

Bloodycord is distributed under the [GNU General Public License](LICENSE), version 3 or later. The components below keep their own licenses, all of which allow this combination.

## Yapfast

Copyright (C) wiredtenshi and the Yapfast contributors. [Yapfast](https://github.com/yapfast/yapfast) is free software under the GPL, version 3 or later.

Bloodycord ports parts of its interface from Rust to Blood, starting from commit `98f12cab8900c511b83dca69e79a438a44d301a8`. The ported code was changed in 2026 to work with Blood's interface library. Bloodycord is a separate project: it does not use Yapfast's name or logo as its own, and its authors do not endorse it.

| Bloodycord file | Yapfast files |
| --- | --- |
| `tools/yapfast/seat-weston13.c` | `testing/display/seat.c` |
| `assets/icons/*.svg` | `assets/icons/ui/*.svg` |
| `src/ui/components/controls.blood` | `crates/yapfast-iced-kit/src/{controls,form}.rs` |
| `src/ui/settings.blood` | `crates/yapfast-iced/src/settings/mod.rs`, `crates/yapfast-iced-kit/src/sheet.rs` |
| `src/ui/settings_form.blood` | `crates/yapfast-iced-kit/src/form.rs` |
| `src/ui/settings_catalog.blood` (names and hints) | `crates/yapfast-iced/src/settings/catalog.rs` |
| `src/ui/settings_pages.blood` | `crates/yapfast-iced/src/settings/pages/{about,accessibility,account,discord,messages,mod,streamer}.rs`, `settings/keybinds.rs` |
| `src/ui/theme_pages.blood` | `crates/yapfast-iced/src/settings/{appearance,theme_page,theme_creator}.rs`, `crates/yapfast-iced-kit/src/{theme_page,form,widgets/colour}.rs` |
| `src/app/themes.blood`, `themes/skins.blood`, `themes/builtins.blood` | `crates/yapfast-core/src/theme.rs`, `crates/yapfast-core/src/themes/remote.rs` |
| `src/ui/account.blood` | `crates/yapfast-iced/src/{account,status}.rs` |
| `src/ui/status.blood` | `crates/yapfast-iced/src/{status,dialogs}.rs` |
| `src/ui/friends.blood` | `crates/yapfast-iced/src/friends/mod.rs` |
| `src/ui/active_now.blood` | `crates/yapfast-iced/src/active_now.rs` |
| `src/ui/requests.blood` | `crates/yapfast-iced/src/friends/requests.rs` |
| `src/ui/message_actions.blood` | `crates/yapfast-iced/src/{timeline/view,menus,dialogs,header_popovers,found,forward}.rs`, `message/hover_bar.rs` |
| `src/app/deeds.blood` (when reads go to Discord) | `crates/yapfast-discord/src/service/read_acks.rs` |
| `src/ui/shell.blood` (home sidebar) | `crates/yapfast-iced/src/sidebar/{top,channels,dms}.rs` |
| `src/ui/accounts.blood`, `src/app/accounts.blood` | `crates/yapfast-iced/src/{accounts,status,signin}.rs` |
| `src/ui/profile_edit.blood` | `crates/yapfast-iced/src/settings/pages/profiles.rs`, `crates/yapfast-iced/src/profile/editor/{page,colour}.rs`, `crates/yapfast-iced-kit/src/form.rs` |
| `src/ui/context_menus.blood` | `crates/yapfast-iced/src/{menus,person_menu}.rs` |
| `src/ui/privacy.blood` (streamer mode) | `crates/yapfast-iced/src/privacy.rs`, `crates/yapfast-iced/src/settings/pages/streamer.rs`, `crates/yapfast-iced-kit/src/widgets/cover.rs` |
| `src/ui/profiles.blood`, `src/ui/profile_full.blood`, `src/ui/profile_look.blood` | `crates/yapfast-iced/src/profile/*.rs` |
| `src/app/stage.blood`, `src/core/cosmetics.blood` | `crates/yapfast-iced/src/{profile/cosmetic,looks}.rs`, `crates/yapfast-discord/src/cosmetics.rs` |
| `src/ui/members.blood` (rows), `src/ui/modals.blood` (the question before a link) | `crates/yapfast-iced/src/{members,dialogs}.rs` |
| `src/ui/markdown.blood`, `src/ui/rich_text.blood` | `crates/yapfast-iced/src/{markdown.rs,message/*.rs}` |
| `src/ui/attachments.blood` (link cards, bot parts), `src/ui/polls.blood` | `crates/yapfast-iced/src/{components,polls}.rs`, `message/*.rs` |
| `src/ui/picker.blood`, `src/ui/switcher.blood` | `crates/yapfast-iced/src/{picker/*,switcher}.rs` |
| `src/ui/chat.blood` (header, start of a conversation, dividers) | `crates/yapfast-iced/src/{header,timeline/*}.rs` |
| `src/ui/composer.blood` (the row and its buttons) | `crates/yapfast-iced/src/composer.rs` |
| `src/ui/components/text_area.blood` (behaviour and measures) | `crates/yapfast-iced-kit/src/field.rs` |
| `src/ui/call.blood` | `crates/yapfast-iced/src/call/{dock,dm}.rs`, `call/stage/{mod,layout}.rs`, `call/popups/device.rs`, `sidebar/voice.rs`, `crates/yapfast-iced-kit/src/tile.rs` |
| `src/app/calls.blood` | `crates/yapfast-core/src/application/calls.rs`, `crates/yapfast-core/src/discord_voice.rs` |
| `src/core/voice.blood`, `src/platform/calls.blood` | `crates/yapfast-discord/src/{voice_connection,call_connection,dave}.rs`, `crates/yapfast-discord/src/service/voice_join.rs` |
| `src/core/sound.blood` | `crates/yapfast-discord/src/{rtp,call_connection}.rs`, `crates/yapfast-core/src/discord_audio.rs` |
| `src/core/seats.blood` | `crates/yapfast-discord/src/ready.rs`, `crates/yapfast-discord/src/service/tracker.rs` |

The files about calls come from commit `e737dc7f25b36c34859d53de2b3e7563ae6c0cd8`.

## Other components

- Bloodycord uses the Blood compiler and first-party packages pinned in `package.lock`. Blood's upstream license is MIT. [Blood 0.0.28 license](https://github.com/anomalyco/blood/blob/v0.0.28/LICENSE)
- The program includes [AWS-LC](https://github.com/aws/aws-lc) 5.19.0, linked by Blood's `tls.awslc`. Licenses in `packaging/licenses/AWS-LC.txt`.
- The optional Linux GPU build links a system-installed `wgpu-native` v29 library. The repository does not vendor that binary or its headers. The `.deb` built by `scripts/package-deb.sh` does include the library, with its MIT license from `packaging/wgpu-native-LICENSE`. Consult the license and notices accompanying the chosen upstream distribution. [wgpu-native v29.0.1.1](https://github.com/gfx-rs/wgpu-native/tree/v29.0.1.1)
- The portable package built by `scripts/package-portable.sh` also includes unmodified Ubuntu libraries (such as OpenSSL, HarfBuzz, FreeType, Fontconfig, GLib and libsecret) and `secret-tool`. Several are LGPL and stay as separate, replaceable files. Each license is in the package's `licenses` folder, and `licenses/packages.txt` names the exact source packages, available from [Ubuntu](https://launchpad.net/ubuntu).
- The AppImage starts with the [AppImage type 2 runtime](https://github.com/AppImage/type2-runtime) 20251108. License: MIT, with the notices of its own components, in `packaging/portable/type2-runtime-LICENSE`.
- The icons in `assets/icons`, drawn into `assets/fonts/BloodycordIcons.ttf`, come from Yapfast's repository. Most are from [Solar](https://www.figma.com/community/file/1166831539721848736) by 480 Design, some of them adapted, under [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/). The arrows, check, chevrons, `x`, `forward` and `reply` are from [Lucide](https://lucide.dev), with the license below. Bold, italic and strikethrough are Google's Material Symbols, under the [Apache License 2.0](https://www.apache.org/licenses/LICENSE-2.0). The rest were drawn for Yapfast, under its GPL. Yapfast's own list is in its `docs/third-party/icons.md`. The font's conversion to outlines is the only change made here.
- The outlined icons listed in `scripts/build-fonts.py` come from Lucide 1.97.0 too. The filled ones there were drawn for Bloodycord.
- [DM Sans](https://github.com/googlefonts/dm-fonts) is embedded in the program, cut into one file per weight, with one for bold italic. License: OFL 1.1, in `packaging/licenses/DM-Sans-OFL.txt`.
- The fonts of display name styles in `assets/fonts/display-names` are the ones that Yapfast ships, unmodified, and are embedded in the program. They are under the OFL 1.1, except Medieval, under the OIFL. The licenses are `packaging/licenses/LICENSE-OFL-DisplayNames.txt`, `LICENSE-OFL-Vampyre.txt` and `LICENSE-OIFL-Medieval.txt`. Where each comes from is in Yapfast's `docs/third-party/fonts.md`.
- The emoji pictures in `assets/emoji/twemoji.pack` are the 72 px images of [Twemoji](https://github.com/jdecked/twemoji), copyright Twitter, Inc. and other contributors, unmodified and packed into one file. License: [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/), in `packaging/licenses/Twemoji-CC-BY-4.0.txt`.
- The emoji names in `src/ui/emoji_data.blood` come from [Emojibase](https://github.com/milesj/emojibase), as shipped with GTK. License: MIT, in `packaging/licenses/Emojibase-MIT.txt`.
- [rlottie](https://github.com/Samsung/rlottie) draws Lottie stickers. The program opens it at run time when it is present. The packages include Ubuntu's unmodified build. License: LGPL 2.1 or later, with parts under the FreeType, MIT, BSD and MPL 1.1 licenses. The full text travels in the packages.
- [FFmpeg](https://ffmpeg.org) 6.1.7 plays the videos of GIF links, also opened at run time. The packages include an unmodified build with only the MP4 reader and the H.264 decoder, made by `scripts/motion-libs.sh`. License: LGPL 2.1 or later. H.264 may be covered by patents in some countries.
- [libdave](https://github.com/discord/libdave), Discord's end-to-end encryption for calls, is opened at run time. `scripts/build-libdave.sh` builds it, unmodified, from a fixed commit, with [mlspp](https://github.com/cisco/mlspp) and [nlohmann/json](https://github.com/nlohmann/json) inside. Licenses: MIT, BSD 2-Clause and MIT. The packages carry the first two texts beside it. `src/platform/native/libdave.h` declares its C functions.
- Calls link the system's [libopus](https://opus-codec.org) (BSD 3-Clause), [libsodium](https://libsodium.org) (ISC), [SpeexDSP](https://gitlab.xiph.org/xiph/speexdsp) (BSD 3-Clause) and [PulseAudio](https://www.freedesktop.org/wiki/Software/PulseAudio/) client library (LGPL 2.1 or later).
- [miniaudio](https://miniaud.io) 0.11.25 by David Reid is in `src/platform/native/vendor/miniaudio.h`, unmodified, for the microphone and the speakers on Windows and macOS. License: public domain or MIT No Attribution, at the end of the file.

## Lucide license

```text
ISC License

Copyright (c) 2026 Lucide Icons and Contributors

Permission to use, copy, modify, and/or distribute this software for any
purpose with or without fee is hereby granted, provided that the above
copyright notice and this permission notice appear in all copies.

THE SOFTWARE IS PROVIDED "AS IS" AND THE AUTHOR DISCLAIMS ALL WARRANTIES
WITH REGARD TO THIS SOFTWARE INCLUDING ALL IMPLIED WARRANTIES OF
MERCHANTABILITY AND FITNESS. IN NO EVENT SHALL THE AUTHOR BE LIABLE FOR
ANY SPECIAL, DIRECT, INDIRECT, OR CONSEQUENTIAL DAMAGES OR ANY DAMAGES
WHATSOEVER RESULTING FROM LOSS OF USE, DATA OR PROFITS, WHETHER IN AN
ACTION OF CONTRACT, NEGLIGENCE OR OTHER TORTIOUS ACTION, ARISING OUT OF
OR IN CONNECTION WITH THE USE OR PERFORMANCE OF THIS SOFTWARE.

---

The following Lucide icons are derived from the Feather project:

airplay, alert-circle, alert-octagon, alert-triangle, aperture, arrow-down-circle, arrow-down-left, arrow-down-right, arrow-down, arrow-left-circle, arrow-left, arrow-right-circle, arrow-right, arrow-up-circle, arrow-up-left, arrow-up-right, arrow-up, at-sign, calendar, cast, check, chevron-down, chevron-left, chevron-right, chevron-up, chevrons-down, chevrons-left, chevrons-right, chevrons-up, circle, clipboard, clock, code, columns, command, compass, corner-down-left, corner-down-right, corner-left-down, corner-left-up, corner-right-down, corner-right-up, corner-up-left, corner-up-right, crosshair, database, divide-circle, divide-square, dollar-sign, download, external-link, feather, frown, hash, headphones, help-circle, info, italic, key, layout, life-buoy, link-2, link, loader, lock, log-in, log-out, maximize, meh, minimize, minimize-2, minus-circle, minus-square, minus, monitor, moon, more-horizontal, more-vertical, move, music, navigation-2, navigation, octagon, pause-circle, percent, plus-circle, plus-square, plus, power, radio, rss, search, server, share, shopping-bag, sidebar, smartphone, smile, square, table-2, tablet, target, terminal, trash-2, trash, triangle, tv, type, upload, x-circle, x-octagon, x-square, x, zoom-in, zoom-out

The MIT License (MIT) (for the icons listed above)

Copyright (c) 2013-present Cole Bemis

Permission is hereby granted, free of charge, to any person obtaining a copy
of this software and associated documentation files (the "Software"), to deal
in the Software without restriction, including without limitation the rights
to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
copies of the Software, and to permit persons to whom the Software is
furnished to do so, subject to the following conditions:

The above copyright notice and this permission notice shall be included in all
copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
SOFTWARE.
```
