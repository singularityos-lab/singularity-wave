# singularity-wave

> [!IMPORTANT]
> Report bugs and request features in the
> [Singularity Desktop tracker](https://github.com/singularityos-lab/singularity-desktop/issues/new/choose).

Wave for the [Singularity Desktop Environment](https://github.com/singularityos-lab): record, edit, restore and mix audio.

## Requirements

- Foundation SDK
- Meson and Ninja
- SIT and libsinty
- GStreamer 1.0 with its app, audio, video and pbutils libraries

## Build & Install

```sh
meson setup build
meson compile -C build
meson install -C build
```

The Foundation workspace is at the repository root. Meson builds the
`singularity-wave` member by default. Distributors can pass an existing executable
with `-Dfoundation_binary=/absolute/path/to/singularity-wave`.

## Tests

Run the tests of the audio engine without a display.

```sh
foundationc test wave --backend llvm
```

## Third-party code

- `wave/native/plugins/abi_clap.h`, `abi_lv2.h` and `abi_ladspa.h`: the plugin interfaces of [CLAP](https://github.com/free-audio/clap) (MIT License), [LV2](https://lv2plug.in/) (ISC License) and [LADSPA](https://www.ladspa.org/) (GNU LGPL 2.1), written out so Wave can host those plugins.
- `wave/native/dsp/reverb.c`: the comb and allpass delay lengths of Freeverb by Jezar at Dreampoint, public domain.

## License

GPL-3.0-only - see [LICENSE](LICENSE).

## Use of Generative AI

Maintainers may use generative AI tools as assistants while working on singularity-wave. Non-trivial assisted commits disclose the tool, model, and scope of the work.

AI tools may assist with code comments, documentation, repetitive code, and issue triage. Maintainers make project decisions and review every assisted change before it is merged.

Use these trailers for non-trivial assisted commits:

```plain
Assisted-by: <tool>:<model-version>
AI-Scope: <what the tool generated and the prompt or a short prompt summary>
```

Single-line completions, renames, and formatting changes do not need trailers.

Coding agents must also follow [AGENTS.md](AGENTS.md) before changing files,
creating commits, or opening pull requests.
