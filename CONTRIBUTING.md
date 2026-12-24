# Contributing

How to change Remote Engine and send the change in.

## Set up

Follow [docs/development.md](docs/development.md) to get the code, build it and run the tests.

## Make a change

- Branch from `dev` and keep the change to one topic.
- Add or update a test when behavior changes.
- Update the page in `docs/` that covers it. Arguments, exit codes and the probe are in [docs/commands.md](docs/commands.md), lines and records in [docs/architecture.md](docs/architecture.md).
- Never commit settings, keys or credentials.
- Write commit messages as [Conventional Commits](https://www.conventionalcommits.org/) and code comments in short English.
- Keep code that came from Moonlight Web recognizable, so its changes stay easy to merge. When you take a change from there, name its commit and author, see [docs/fork.md](docs/fork.md#taking-changes-from-upstream).

## Open a pull request

Open it into `dev` and say what changed and how you tested it. CI must pass before it is merged.

Report security problems [privately](SECURITY.md), not in a pull request or issue.

## License

Your change is licensed under the same [GPL-3.0 license](LICENSE) as the rest of the repository. Keep the existing copyright notices and credits.
