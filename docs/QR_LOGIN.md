# QR sign-in

Bloodycord signs in with Discord's remote-auth protocol v2. A phone that already uses the account scans a QR code and approves the session. It works on Linux only, because the keyring and the QR session key are only built and tested there.

**Risk:** Discord does not allow unofficial clients or automated use of user accounts, and it can suspend the account. On 2026-12-31 Discord closed the account that the owner used with Bloodycord; the exact reason is not known. Any account used here can be lost, a secondary one included.

**Status:** verified against `tools/fake_discord.py`, a loopback server. First test against Discord on 2026-12-30: the owner scanned the code and the phone confirmed the sign-in, but Discord asked for a CAPTCHA when Bloodycord exchanged the ticket. No token was received, so nothing after that step has been tested against Discord. The CAPTCHA page below was added after that test. Later that day the owner reported that sign-in works against real Discord.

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

## CAPTCHA

Discord can answer the ticket exchange with an hCaptcha. **The person completes it; Bloodycord never solves it.**

1. `src/platform/captcha.blood` serves the challenge at `http://127.0.0.1:<random port>/<random path>` and `browser.blood` opens it with `xdg-open`.
2. The person completes it, and the page posts the answer back to that address.
3. `qr_login.blood` repeats the request with `X-Captcha-Key`, `X-Captcha-Rqtoken` and `X-Captcha-Session-Id`. The remote-auth connection keeps its heartbeat meanwhile.

It stops after three CAPTCHAs in one sign-in, after 10 minutes, or when the person cancels. The answer is not written to disk or logs.

The widget is told that its host is `discord.com`, because the site key belongs to Discord. The owner approved that on 2026-12-30. Requests to Discord identify as Firefox on Linux, not as Bloodycord. It is still an unofficial client, and the account can be banned. [Security](SEGURIDAD.md). Yapfast uses the same approach and served as a protocol reference; its code (GPL-3.0) was not copied. Field and header names come from the unofficial [CAPTCHA page](https://docs.discord.food/topics/captcha-handling).

**Not verified:** whether Discord accepts the answer. It can reject a correct one if it distrusts the client.

## Checks

`blood test` covers the crypto, QR encoder, payload decoding and SQLite sync. `scripts/check-session.sh` runs the whole flow over TLS 1.3, including a CAPTCHA with a stand-in browser, refused CAPTCHAs, a false fingerprint and a revoked session.
