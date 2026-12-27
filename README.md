# pex88096-hwmon

Linux driver that reads the die temperature of a Broadcom PEX88096 PCIe switch and shows it in `sensors`. It comes as a Debian DKMS package, so it is rebuilt when the kernel is upgraded.

```
pex88096-pci-3200
PEX88096 die:  +65.7°C
```

## Hardware

It only binds to the switch's management endpoint: PCI ID `1000:c010`, subsystem `1000:00b2`, revision B0. Check for it with:

```
lspci -nn -d 1000:c010
```

Tested on one card, on Debian 13 with kernel 6.12.122.

## Install

```
sudo apt install dkms dpkg-dev linux-headers-amd64
./build.sh
sudo apt install ./pex88096-hwmon-dkms_*_all.deb
sensors
```

Remove it with `sudo apt remove pex88096-hwmon-dkms`.

## Risks

Broadcom does not document this sensor publicly. The driver opens the switch's diagnostic register window for about 0.2 seconds per reading, changes one sensor register and puts it back. It cannot coordinate with the switch's own firmware or another management tool using the same window. Use it at your own risk.

To keep this small, it takes at most one reading every 30 seconds. If it cannot confirm that it restored the switch's settings, it stops reading until the module is reloaded.

## Test

`test/sim.sh` runs the sampling code against a simulated switch with faults injected. It needs only gcc, no hardware.

## Credits

The driver was written by [RiversJin](https://github.com/RiversJin/nixos/blob/19be9d101312c4fa2e0f3a677b7f5c1ccc724ac6/packages/pex88096-hwmon/pex88096_hwmon.c), with the sensor sequence from Meta's OpenBMC. The first commit here holds the original file unchanged; the second adds safety fixes, the Debian package and the test.

GPL-2.0-only, see [LICENSE](LICENSE).
