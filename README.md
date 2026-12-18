# Balatro N64

An unofficial Nintendo 64 fan port of Balatro, built with libdragon for original hardware. The first beta lets you take the Red Deck through Ante 8, build a lineup of Jokers and save a run to finish later.

The controls and menus were adapted for the N64 controller and a TV screen. Press **Z** to bring up a full-screen card description, or watch the score build as individual cards and Jokers trigger.

## Getting started

You’ll need **your own legally obtained PC copy of Balatro** and a 64-bit Windows PC with .NET Framework 4.8 for the export tool. Once you’ve saved the ROM, you can play it on your N64 or in ares without running the exporter again.

1. Open the repository’s **Releases** section and download the Windows exporter ZIP attached to **v0.4.1**.
2. Extract the ZIP and run **Balatro64.exe**.
3. Click **Choose installation folder**. For Steam, select the Balatro folder containing `Balatro.exe`. For the Xbox app, select the installation folder, `Content` or `Assets`.
4. When verification passes, choose where to save **Balatro_N64.z64**.
5. Copy the saved file to your EverDrive SD card or play it in [ares emulator](https://ares-emu.net/).

## How verification works

The Windows exporter contains an encrypted copy of the N64 ROM. It reads 59 files from your PC installation, including textures, audio, fonts and language files. Matching files supply the data needed to decrypt the ROM. The exporter checks the decrypted ROM’s integrity before opening the save dialog.

Everything runs offline. Your game files stay on your computer. The check establishes file compatibility. It cannot confirm a purchase or check your Steam or Xbox account.

**The reference PC version is 1.0.1o.** The exporter checks file contents, so a mod or an update that changes even one required file can prevent export. A different version number alone won’t block it. The earlier browser checker inspected file structure and could accept files that differ from this build.

## What’s playable in v0.4.1

- Take on Small, Big and Boss Blinds through Ante 8 with the Red Deck.
- Build combinations from 69 Jokers, including all five Legendary Jokers.
- Visit shops between rounds, reroll offers, open booster packs and redeem Vouchers.
- Use Tarot, Planet and Spectral cards to reshape your deck and level up poker hands.
- Combine enhancements, seals and editions on individual cards.
- Play with animated backgrounds, moving cards, scoring effects and music adapted from the PC game.
- Save and resume a run. Choose between 320×240 and 640×480 display modes.

English is the default on first launch. To choose one of 15 languages, press **Right** on the title screen and confirm with **A**. The game remembers your choice.

## Controls

Use the D-pad or analog stick to move, **A** to confirm and **B** to go back.

| At the table | Action |
| --- | --- |
| A | Select or deselect a card, up to five |
| B | Clear the selection |
| L / R | Play / discard the selected cards |
| Z | Inspect a card or Joker in full screen |
| C-Left / C-Right | Sort by rank / suit |
| C-Up | View poker hands and their levels |
| C-Down | Open consumables |
| Up, then hold A and press Left or Right | Rearrange Jokers |
| A during scoring | Advance the scoring sequence |
| Start | Open the help menu |

In the shop, press **A** to buy, **R** to reroll or **Z** to inspect an offer.

## Compatibility and troubleshooting

The v0.4.1 ROM was tested on an original Nintendo 64 with an EverDrive and in [ares](https://ares-emu.net/). For emulation, we recommend ares. Other emulators and graphics plugins may show a black screen at startup or render the game incorrectly.

Both Steam and Xbox app installations on Windows passed the earlier browser check. The native exporter uses a stricter file comparison. The exporter targets Windows x64.

- **Installation not found?** Select the game folder itself. On Xbox, try selecting the Assets folder directly.
- **Files differ?** Check for mods or a recent game update. If you use mods, back them up before restoring original files through your launcher.
- **Black screen?** Open the exported .z64 file in ares and check whether the same issue occurs.

For bug reports, open an Issue with the port version, PC storefront, game version and steps to reproduce. Include the exact error message or your console or emulator setup. Please keep ROMs and original game files out of reports.

## Credits

Balatro was created by LocalThunk and published by Playstack. Music by LouisF. The Nintendo 64 port uses libdragon. ChatGPT assisted with programming the port and developing the Windows exporter.

This independent fan project has no affiliation with or endorsement from LocalThunk, Playstack or Nintendo.
