![Muslimtify](assets/muslimtify-banner.png)

# Muslimtify

Muslimtify keeps you consistent with your daily prayers. It calculates prayer times on your own machine and sends desktop notifications on Linux and Windows: reminders before the Adhan (30, 15 and 5 minutes by default), the Adhan itself, and optional reminders after it for mosques where the congregation starts later. It supports 21 calculation methods, picks the standard one for your country, and needs no account and no tracking. The only network request is location detection through `ipinfo.io`, and you can avoid it by setting your coordinates by hand or reading them from a GPS receiver.

Use it from the `muslimtify` command, or from the desktop app `muslimtify-gui`, which shows today's prayers on a sky dial, the week, any month or a range of dates, and every setting the command has.

**Documentation:** [muslimtify.org](https://www.muslimtify.org/docs/)

> [!Note]
> Prayer time calculations are powered by [libmuslim](https://github.com/muslimtify-org/libmuslim), a portable library extracted from this project for other Muslim developers to build on.

## Demo GUI and Reminder

https://github.com/user-attachments/assets/5616ba47-724f-4d9f-997b-6cc4ec413d5b


| Linux | Windows |
| --- | --- |
| <img width="1920" height="1080" alt="2026-07-08-202423_hyprshot" src="https://github.com/user-attachments/assets/8757b26e-e793-466f-83fc-353552456a94" /> | <img width="1920" height="1080" alt="Cuplikan layar 2026-07-07 211731" src="https://github.com/user-attachments/assets/85dd71ce-f382-423c-98ac-b6c732ee2011" /> |

## Install

```bash
yay -S muslimtify                                   # Arch Linux (AUR)

sudo dnf copr enable rizukirr/muslimtify            # Fedora (COPR)
sudo dnf install muslimtify

sudo add-apt-repository ppa:rizukirr/muslimtify     # Debian/Ubuntu (PPA)
sudo apt update && sudo apt install muslimtify

winget install muslimtify                           # Windows
```

Prebuilt binaries and Windows installers are on the [Releases page](https://github.com/muslimtify-org/muslimtify/releases/latest). The [Get Started guide](https://www.muslimtify.org/docs/) covers them and building from source.

Then check that the background service runs and your location is right:

```bash
muslimtify daemon status    # run 'muslimtify daemon install' if it is not registered
muslimtify                  # today's prayer times, location and method
```

## Documentation

- [Get Started](https://www.muslimtify.org/docs/): installing, building from source and GPS support
- [Configuration](https://www.muslimtify.org/docs/configuration): location, method, reminders, adhan and `config.json`
- [Command reference](https://www.muslimtify.org/docs/command): every `muslimtify` command
- [Calculation methods](https://www.muslimtify.org/docs/calculation-methods): the 21 methods and how they differ
- [Troubleshooting](https://www.muslimtify.org/docs/troubleshooting)

## Roadmap

- ~Merge `location auto` and `method auto` into `config auto`, with detection tuned for 249 countries~
- ~Replace the timer with a portable long-running loop~
- ~Custom adhan sounds~
- ~Redesigned command line~
- ~Read coordinates from GPS~
- ~Desktop app~
- Flatpak
- macOS support
- Wearable devices
- Embedded devices

> [!Important]
> Muslimtify does not run on macOS yet, because we need a Mac to port it to. If you have a Mac and experience with low-level C, your help bringing Muslimtify to macOS is welcome. You can also support the project through GitHub Sponsors.

## Contributing

Contributions are welcome. See [CONTRIBUTING.md](CONTRIBUTING.md) for the workflow, style and testing guidance.

## License

Muslimtify is released under the GPLv3. See [LICENSE](LICENSE).

## Support

- Bugs and feature requests: [GitHub Issues](https://github.com/muslimtify-org/muslimtify/issues)
- Questions and discussion: [GitHub Discussions](https://github.com/muslimtify-org/muslimtify/discussions)
