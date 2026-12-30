# Balatro N64

An unofficial Nintendo 64 fan port of Balatro, built with libdragon for original hardware.

The controls and menus were adapted for the N64 controller and a TV screen. Press **Z** to bring up a full-screen card description, or watch the score build as individual cards and Jokers trigger.

<img width="589" height="450" alt="Balatro64Preview" src="https://github.com/user-attachments/assets/05416a7d-89e4-47ec-a5ec-9c94057bbeb8" />

## Compatibility and troubleshooting

The ROM was tested on an original Nintendo 64 with an EverDrive and in [ares emulator](https://ares-emu.net/). For emulation, we recommend ares. Other emulators and graphics plugins may show a black screen at startup or render the game incorrectly.

Both Steam and Xbox app installations on Windows passed the earlier browser check. The native exporter uses a stricter file comparison. The exporter targets Windows x64.

- **Installation not found?** Select the game folder itself. On Xbox, try selecting the Assets folder directly.
- **Files differ?** Check for mods or a recent game update. If you use mods, back them up before restoring original files through your launcher.
- **Black screen?** Open the exported .z64 file in ares and check whether the same issue occurs.

For bug reports, open an Issue with the port version, PC storefront, game version and steps to reproduce. Include the exact error message or your console or emulator setup. Please keep ROMs and original game files out of reports.

## Getting started

You’ll need **your own legally obtained PC copy of Balatro** and a 64-bit Windows PC with .NET Framework 4.8 for the export tool. Once you’ve saved the ROM, you can play it on your N64 or in ares without running the exporter again.

1. Open the repository’s [Releases](https://github.com/Zer00110000/balatro-n64/releases) section and download the Windows executable.
2. Run the executable.
3. Click **Choose installation folder and select the game folder.
4. When verification passes, choose where to save **Balatro_N64.z64**.
5. Copy the saved file to your EverDrive SD card or play it in [ares emulator](https://ares-emu.net/).

## What’s playable in v0.4.1

- Take on Small, Big and Boss Blinds through Ante 8 with the Red Deck.
- Build combinations from 69 Jokers, including all five Legendary Jokers.
- Visit shops between rounds, reroll offers, open booster packs and redeem Vouchers.
- Use Tarot, Planet and Spectral cards to reshape your deck and level up poker hands.
- Combine enhancements, seals and editions on individual cards.
- Play with animated backgrounds, moving cards, scoring effects and music adapted from the PC game.
- Save and resume a run. Choose between 320×240 and 640×480 display modes.

English is the default on first launch, however, you can choose from 15 languages, either via the menu or through the game settings.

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

## Credits

Balatro was created by LocalThunk and published by Playstack. Music by LouisF. The Nintendo 64 port uses libdragon. ChatGPT assisted with programming the port and developing the Windows exporter.

This independent fan project has no affiliation with or endorsement from LocalThunk, Playstack or Nintendo.
