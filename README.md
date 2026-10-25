# Automatone Project

### Theremin like instrument project by the Automatone ECE362 team.

This project uses an RP2350 and ultrasonic distance sensors to play a musical tone. This tone can have different voices. This project also integrates an optional microSD card which can be used to store and recall user-generated music.

<hr>

[Google Drive Folder](https://drive.google.com/drive/folders/1-IKr9AgyX4GoyD8ynTm6jgpr4-kh2bs-?usp=sharing)

<hr>

Tentative Project Flowchart:

![Flowchart](planning/Project%20Flowchart.png)

## Project Description

A theremin like device for use as a musical instrument. Ultrasonic distance sensors are used to sense the user’s hands to control pitch, volume, and other features. Two PIO state machines are needed to send the trigger pulses and time the echoing signal to sense distance in real time, triggered on rapidly alternating cycles so that they don’t interfere with each other. These readings will be mapped to a frequency range.

The system builds the sound from a wave table and streams it through a PWM slice running above the audible range. The speaker is driven by an RC filter with an amplifier (class D). Volume is either set digitally through scaling or through a potentiometer. Three potentiometers are read through the ADC to let the user switch waveforms, choose a scale (continuous gliding, chromatic, major, etc), and shift the octaves. A quantized mode can let the pitch snap to the nearest note in the scale. The current note can be shown through a TFT LCD on SPI, as well as additional information like the frequency, the volume bar, and possibly a preview of the waveform being played.

Songs can also be stored and recalled from an SD card which utilizes the display for easier song selection.

Everything will be run on the RP2350 Proton board, and the device can be split into one part per teammate for a total of four parts: ultrasonic sensing and filtering, audio synthesis and amplifier, controls and scaling logic, and display and integration.

## Project Objectives

- [ ] An ability to use **SPI** to
communicate with the SD card reader attached to the TFT LCD display to store and recall songs.

- [ ] An ability to use **SPI** to
communicate with the TFT LCD display with information on the current note, such as note name, frequency, current volume, and/or the visual shape of the waveform.

- [ ] An ability to use **PWM** to
synthesize an audio waveform to play a specific note (primary) frequency and timbre (overtones and waveforms).

- [ ] An ability to use **PIO** to
trigger and read the response from an ultrasonic sensor used to play the device.

## Related Works

### Otamatone [LINK](https://otamatone.com/)

Differences: The Otamatone uses touch-based sensors to locate the player’s hand & determine pitch, while our project used distance-based sensors. Our project also features more complex displays and selectable instrument voices.

### Featheremin [LINK](https://github.com/RobCranfill/featheremin)

Differences: Our project uses a different microcontroller (RP2350 instead of RP2040) and different distance sensors. We will also implement the new feature of having the current note displayed on the LCD screen. Our project also uses an ultrasonic sensor instead of a light based sensor.

# License

This project uses the Attribution-NonCommercial-ShareAlike 4.0 International license as listed in the [LICENSE](LICENSE) file inherited from the use of the template provided by the [proton-labs](https://github.com/ece362-purdue/proton-labs) git repository created by [ece362-purdue](https://github.com/ece362-purdue).
