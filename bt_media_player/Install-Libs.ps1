$baseLocation = Join-Path ([Environment]::GetFolderPath('MyDocuments')) 'Arduino\libraries'
git clone https://github.com/pschatzmann/ESP32-A2DP.git "$baseLocation\ESP32-A2DP"
git clone https://github.com/pschatzmann/arduino-audio-tools.git "$baseLocation\arduino-audio-tools"
