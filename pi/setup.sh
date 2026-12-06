#!/bin/sh
# One-time setup on the Pi: turns on the SPI bus (the sign) and I2C (the PiSugar battery
# board), and installs the compiler and the I2C library if they're missing.
set -e
sudo raspi-config nonint do_spi 0
sudo raspi-config nonint do_i2c 0
python3 -c 'import smbus2' 2>/dev/null || {
  sudo apt-get update
  sudo apt-get install -y python3-smbus2
}
command -v g++ >/dev/null && command -v make >/dev/null || {
  sudo apt-get update
  sudo apt-get install -y g++ make
}
