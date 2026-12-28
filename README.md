# rammp_x_omni_chair

Template repository for building an ESP app with ESP++ (espp) components and
ESP-IDF components.

<!-- markdown-toc start - Don't edit this section. Run M-x markdown-toc-refresh-toc -->
**Table of Contents**

- [rammp_x_omni_chair](#rammp_x_omni_chair)
  - [Template](#template)
    - [Use within a Private Repository](#use-within-a-private-repository)
    - [Additional Dependencies](#additional-dependencies)
  - [Development](#development)
    - [Environment](#environment)
    - [Build and Flash](#build-and-flash)
  - [Output](#output)
  - [Data logger](#data-logger)
  - [Contributing](#contributing)
    - [Code style](#code-style)

<!-- markdown-toc end -->

## Template

This repository is designed to be used as a template repository - so you can
specify this as the template repository type when creating a new repository on
GitHub.

### Use within a Private Repository

If you are using this template in a private repository, there are a couple of
additional steps you will need to take:

- Update the
  [./.github/workflows/static_analysis.yml](./.github/workflows/static_analysis.yml).
  If you are using this in a private repository, you'll need to update the `on:
  pull_request_target: ...` section to instead just be `on: [pull_request]`, otherwise
  the action won't be able to properly run.

### Additional Dependencies

- Add additional component dependencies you may want, e.g.:

  ```console
  idf.py add-dependency "espp/timer>=1.0"
  ```

## Development

If you wish to modify / recompile the code, you will need to set up your
development environment to be able to build and flash your target hardware.

### Environment

This project is an ESP-IDF project, currently [ESP-IDF
v.5.5.1 or v6.0.0](https://github.com/espressif/esp-idf).

For information about setting up `ESP-IDF`, please see [the official
ESP-IDF getting started
documentation](https://docs.espressif.com/projects/esp-idf/en/release-v6.0/esp32s3/get-started/index.html).

### Build and Flash

Build the project and flash it to the board, then run monitor tool to view serial output:

```
idf.py -p PORT flash monitor
```

(Replace PORT with the name of the serial port to use.)

(To exit the serial monitor, type ``Ctrl-]``.)

See the Getting Started Guide for full steps to configure and use ESP-IDF to build projects.

## Output

Example screenshot of the console output from this app:

![CleanShot 2023-07-12 at 14 01 21](https://github.com/esp-cpp/template/assets/213467/7f8abeae-121b-4679-86d8-7214a76f1b75)

## Data logger

Each control tick, the P4 reads the RoboClaw encoders and wheel speeds and
sends one CSV line of telemetry on UART4 TX (GPIO 19, the CS pin of the MIB's
Enc6 port) at 230400 baud. An ESP32-S3 running the sketch in
[`s3_logger/`](./s3_logger) relays it over its own Wi-Fi network
(`OmniChair-Log`) to a live web page at `http://192.168.5.1`, which also records
debugging sessions as CSV files.

The logger is optional: the chair drives without the S3 connected. Wiring,
setup, the web page, the CSV format and the calculations are all in
[`s3_logger/README.md`](./s3_logger/README.md).

## Contributing

If you're developing code to contribute to this repository, it's recommended to
configure your development environment:

### Code style

1. Ensure `clang-format` is installed
2. Ensure [pre-commit](https://pre-commit.com) is installed
3. Set up `pre-commit` for this repository:

  ``` console
  pre-commit install
  ```

This helps ensure that consistent code formatting is applied, by running
`clang-format` each time you change the code (via a git pre-commit hook) using
the [./.clang-format](./.clang-format) code style configuration file.

If you ever want to re-run the code formatting on all files in the repository,
you can do so:

``` console
pre-commit run --all-files
```
