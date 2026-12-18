# Licensing

| Part | From | Licence |
|---|---|---|
| `app/` (the engine, the screens, the ROM loader, the tools, the tests, the page) | Conte Audio Lab | GPL-3.0-only ([LICENSE](LICENSE)) |
| `app/app.h`, `app/fm1.toml`, `app/words.tsv`: their layout | fm1-base's template | MPL-2.0 (base/LICENSE) |
| `app/web/panel.jpg`, `app/web/parts/` | Conte Audio Lab's drawing of the panel | GPL-3.0-only |
| `base/` (a submodule) | [fm1-base](https://github.com/charlesvestal/fm1-base), with [felucca-bsp](https://github.com/hugelton/felucca-bsp) in `base/bsp/` | MPL-2.0 and the licences in `base/LICENSING.md` |
| `.github/workflows/release.yml` | fm1-base's template | MPL-2.0 |
| `scripts/hooks/pre-commit` | conte-templates | GPL-3.0-only here |

The firmware package (`.fwsc`) links the app with fm1-base and felucca-bsp; fm1-base's build writes every part's
licence text into it.

No Roland ROM is in this repository or in its packages: the Alpha Juno-2's OS ROM is the player's own, loaded into
the FM-1 from the page. The engine's references to `engine.py`, `env.py`, `control.py`, `mb87123.py`, `ir3r05.py`,
`hpf.py` and `rea.md` name the author's unpublished research notes on the Alpha Juno-2 (app/README.md).
