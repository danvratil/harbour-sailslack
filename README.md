# harbour-sailslack

Unoffical [Slack](https://slack.com/) client for [Sailfish](https://sailfishos.org) available in _Jolla Store_.

This is a fork of [Slackfish](https://github.com/markussammallahti/harbour-slackfish) developed by Markuss Sammallahti.

## Development

* Create [new Slack application](https://api.slack.com/apps?new_app=1)
and insert its id and secret to file `slack.conf`:
```
slack_client_id=xxxxxxxxxxx.xxxxxxxxxxxx
slack_client_secret=xxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxx
```

* In Sailfish IDE go to `Tools` → `Options` → `Sailfish OS` → `Build Engine` → `Manage Build Targets` and install `sailfish-components-webview-qt5` for all targets you want to build for.

* Connect to Mer SDK via ssh and, go to Sailslack project directory and build it:
```bash
mb2 -t SailfishOS-2.1.4.13-armv7hl build
```

* The build uses CMake. Select the platform with `-DFLAVOR=silica` (Qt 5), `-DFLAVOR=kirigami` (Qt 6) or
`-DFLAVOR=uuitk` (Ubuntu Touch, Qt 5; `clickable build` uses `clickable.yaml`). For a desktop build:
```bash
cmake -B build -DFLAVOR=kirigami
cmake --build build
```

* To build and run the tests (not on Sailfish OS), add `-DBUILD_TESTING=ON` and run `ctest --test-dir build`.

* The QML components in `qml/components/platform.*` come from
[Amazfish](https://github.com/piggz/harbour-amazfish). They form a library that other
apps share, so keep Sailslack code out of them: its platform-specific parts are in `qml/components/app.*`. After
adding or removing a file in these folders, run `./update-qrc.sh` to regenerate the `platform-*.qrc` files.
