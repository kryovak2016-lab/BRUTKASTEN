# Builds the two BRUTKASTEN soundbanks (180 presets). Run it by hand under Actions > soundbanks.
name: soundbanks
on:
  workflow_dispatch:

permissions:
  contents: read

jobs:
  soundbanks:
    runs-on: ubuntu-latest
    steps:
      - uses: actions/checkout@v4

      - name: Compile the generator
        run: g++ -std=c++17 -O2 tools/soundbanks.cpp dsp/Params.cpp -o soundbanks

      - name: Make the presets
        run: ./soundbanks Programs

      - name: Offer the download
        uses: actions/upload-artifact@v4
        with:
          name: BRUTKASTEN-Soundbanks
          path: Programs
          if-no-files-found: error
