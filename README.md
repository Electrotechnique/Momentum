# Momentum
Electrotechnique Momentum Synthesizer

3D Models - STL models of 3D printed components

Manual - User Manual including build guide

Momentum - Folder with source code, set-up for PlatformIO

[Patch editor](https://electrotechnique.cc/editor/?synth=momentum) - Shows and changes every setting of a patch from a web browser (Chrome, Edge or Firefox) over USB MIDI. Its source and tests are in the [website repository](https://github.com/Electrotechnique/electrotechnique.github.io/tree/master/editor)

SDCard - Folder with 'factory presets'. Copy the contents of the SDCard folder straight onto a formatted micro SD card

# Flashing firmware
The easiest way: the [web flasher](https://electrotechnique.cc/flash/?synth=momentum) updates Momentum to the latest firmware from your browser (Chrome, Edge or Opera on a computer), with nothing to install. It also offers [Momentum-PD](https://github.com/Electrotechnique/Momentum-PD).

Get the firmware hex file from [RELEASES](https://github.com/ElectroTechnique/Momentum/releases) on the right
Firmware can be put on root folder of SD card and Momentum will ask to update on reboot.
See the User Manual sections on Flashing Firmware - use either TyUploader (recommended) or Teensy Loader.
TyUploader is in [TyTools Releases](https://github.com/Koromix/tytools/releases)
Teensy Loader is at [PJRC](https://www.pjrc.com/teensy/loader.html)
