# QR Viewer

A Pebble watchapp that turns any text, URL or code into a QR code on your
wrist. Set the contents once from the Pebble mobile app and the watch keeps
showing it offline — handy for boarding passes, loyalty codes, Wi-Fi
credentials or a link you want to hand off quickly.

## How it works

The QR matrix is generated on the phone (PebbleKit JS, using
[`qrcode-generator`](https://github.com/kazuhikoarase/qrcode-generator)) and
sent to the watch as a packed bitmap over AppMessage. The watch renders the
modules and persists them, so the last code stays visible after a restart with
no phone connection required.

## Setting your QR code

1. Open the **Pebble** mobile app.
2. Go to the **QR Viewer** app and tap **Settings** (gear icon).
3. Enter the text, URL or code and tap **Send to Watch**.

The watch updates immediately and remembers the code until you change it.

> The config page only appears when the app declares the `configurable`
> capability in `package.json`. Long inputs that would exceed a 45×45 matrix
> (QR version 7) are rejected, since that is the largest code the watch buffer
> holds.

## Permissions

QR Viewer doesn't use the Internet, your location or any other phone data, so
`package.json` declares `manifestVersion` 2 with an empty `usesPermissions`
list. The settings page is built into the app and your text never leaves the
phone and watch.

`pebble build` warns that no `usesPermissions` are declared, which is expected
here. Don't run `pebble convert-manifest`: it finds the URLs in the comments of
`qrcode.js` and requests Internet access for them.

## Building

Requires the [Pebble SDK](https://github.com/coredevices/pebble-tool) 4.44 or
later.

```bash
pebble build
pebble install --cloudpebble    # or --emulator emery
```

Target platforms: Pebble Time 2 (emery) and Pebble Round 2 (gabbro).

## Project layout

- `src/c/main.c` — watch app: receives the matrix and draws it.
- `src/pkjs/index.js` — phone side: config page + QR generation.
- `src/pkjs/qrcode.js` — bundled QR matrix generator.
- `resources/images/qr_icon.png` — launcher menu icon.
