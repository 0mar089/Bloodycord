# QR sign-in

Bloodycord signs in with Discord's remote-auth protocol v2. A phone that already uses the account scans a QR code and approves the session. It works on Linux only, because `tls.openssl` supports only Linux.

**Risk:** Discord does not allow unofficial clients or automated use of user accounts, and it can suspend the account. Test with a secondary account.

**Status:** verified against `tools/fake_discord.py`, a loopback server. First test against Discord on 2026-12-30: the owner scanned the code and the phone confirmed the sign-in, but Discord asked for a CAPTCHA when Bloodycord exchanged the ticket. No token was received, so nothing after that step has been tested against Discord.

## Flow

| Step | Code |
|---|---|
| Create an RSA-2048 key in memory | `src/platform/rsa.blood`, `src/platform/native/session_crypto.c` |
| Open `wss://remote-auth-gateway.discord.gg/?v=2` with `Origin: https://discord.com` | `src/platform/tls_ws.blood` |
| Answer `hello` with `init`, and `nonce_proof` with base64url(SHA-256(nonce)) | `src/platform/qr_login.blood` |
| Compare the returned fingerprint with our own key, then draw the QR code | `qr_login.blood`, `src/core/qr.blood` |
| Show who scanned (`pending_ticket`) and wait for `pending_login` | `qr_login.blood` |
| Exchange the ticket at `POST /users/@me/remote-auth/login` and decrypt the token | `qr_login.blood`, `src/platform/api.blood` |
| Store the token in the keyring | `src/platform/keyring.blood` |
| Connect to Gateway v9 and fill SQLite | `session.blood`, `gateway.blood`, `src/storage/sync.blood` |
| After sign-in: history, sending and opening a direct message over REST; server subscription over the Gateway | `session.blood`, `api.blood` |

The unofficial [protocol page](https://github.com/discord-userdoccers/discord-userdoccers/blob/main/pages/remote-authentication/desktop.mdx) describes a `nonce` field with the raw nonce. [Yapfast](https://github.com/yapfast/yapfast/blob/main/crates/yapfast-discord/src/remote_auth.rs) and [agent-messenger](https://github.com/agent-messenger/agent-messenger/pull/257) send `proof` with the hash, and Bloodycord does the same. If Discord closes the connection after `nonce_proof`, check this first.

If Discord asks for a CAPTCHA, the sign-in stops with a message. Bloodycord does not solve or bypass it.

Our request sends the documented body (`ticket`) to the documented endpoint, so no mistake was found in it. Yapfast, which presents itself as Firefox, also handles a CAPTCHA at this step: it opens a page in the browser where the person solves it, and repeats the request with `X-Captcha-Key`, `X-Captcha-Rqtoken` and `X-Captcha-Session-Id`. That page has to tell hCaptcha that it is on `discord.com`. Whether Bloodycord should do something similar is the owner's decision and is not implemented.

## Checks

`blood test` covers the crypto, QR encoder, payload decoding and SQLite sync. `scripts/check-session.sh` runs the whole flow over TLS 1.3, including a CAPTCHA, a false fingerprint and a revoked session.
