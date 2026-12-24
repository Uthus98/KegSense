# KegSense project guides

Complete build, wiring and operating guides for KegSense v2 on the
`v2-refactor` branch.

## English

- [KegSense complete project guide (PDF)](KegSense-complete-project-guide-EN.pdf)

## Norsk

- [KegSense komplett prosjektveiledning (PDF)](KegSense-komplett-veiledning-NO.pdf)

Section 6 explains direct Wi-Fi and section 7.3 covers two-point pressure
calibration for each keg. Appendix A shows the wiring for both platforms
and a separate voltage divider for each pressure sensor.

| Function | DOUT / DATA | SCK |
| --- | --- | --- |
| Scale 1 | GPIO 32 | GPIO 33 |
| Scale 2 | GPIO 16 | GPIO 17 |
| DS18B20 | GPIO 13 | - |
| Keg 1 pressure through divider | GPIO 35 | - |
| Keg 2 pressure through divider | GPIO 34 | - |
