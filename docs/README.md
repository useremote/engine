# Documentation

Everything about Remote Engine, which captures and streams the screen for Remote Connect. [Remote Connect](https://github.com/useremote/connect/blob/main/docs/README.md) and [the dashboard](https://github.com/useremote/server/blob/main/docs/README.md) have their own documentation.

## Using Remote Engine

- [Commands](commands.md): run it and read its answers

## Working on Remote Engine

- [Architecture](architecture.md): how it works, and every line and record it exchanges
- [Security](security.md): what it protects and what it doesn't
- [Development](development.md): build and test
- [Fork and license](fork.md): what changed from Moonlight Web, credits and upstream changes

## From upstream

These pages come from [Moonlight Web](https://github.com/linckosz/moonlight-web) by Bruno Martin and stay where upstream has them, so its changes stay easy to merge. Many describe parts this fork doesn't build, and some are in French.

- [Wiki](wiki/Home.md): upstream's technical wiki, cut down to what applies here
- [Native capture and encoding](design/native-capture-encoder.md): the main design note. The others are in [design/](design/)
- [Native host benchmarks](bench-native-host.md) and [how they are run](bench-campaign.md)
- [Optimizations of other streaming hosts](optimisations-existant.md)
- [MWSR](../mwsr/README.md): upstream's upscaler, under its own [MIT license](../mwsr/LICENSE)
- [Benchmark scripts](../scripts/bench/)
