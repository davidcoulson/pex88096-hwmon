# pex88096-hwmon

Linux driver that reads the die temperature of a Broadcom PEX88096 PCIe switch and shows it in `sensors`. It comes as a Debian DKMS package, so it is rebuilt when the kernel is upgraded, as long as the matching kernel headers are installed (the `linux-headers-amd64` package takes care of that).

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

Download the `.deb` from [Releases](https://github.com/davidcoulson/pex88096-hwmon/releases), or build it yourself with `./build.sh`. Then:

```
sudo apt install linux-headers-amd64 ./pex88096-hwmon-dkms_*_all.deb
sensors
```

If the package installs but there is no reading, `sudo dmesg | grep pex88096` and `dkms status` show why.

Remove it with `sudo apt remove pex88096-hwmon-dkms`.

## Risks

Broadcom does not document this sensor publicly. The driver opens the switch's diagnostic register window for about 0.2 seconds per reading, changes one sensor register and puts it back. It cannot coordinate with the switch's own firmware or another management tool using the same window. Use it at your own risk.

To keep this small, it takes at most one reading every 30 seconds. If it cannot confirm that it restored the switch's settings, it stops reading. If they really were left changed, reloading the module does not help: it refuses to take readings until a reboot or power cycle resets the switch.

It also refuses to run if something else has already changed the sensor register or opened the diagnostic window.

## Test

`test/sim.sh` runs the sampling code against a simulated switch with faults injected: the switch going silent, or an address write getting lost, at every step of a reading. It needs only gcc, no hardware, and it does not cover loading, unloading or suspend.

## Credits

The driver was written by [RiversJin](https://github.com/RiversJin/nixos/blob/19be9d101312c4fa2e0f3a677b7f5c1ccc724ac6/packages/pex88096-hwmon/pex88096_hwmon.c), with the sensor sequence from Meta's OpenBMC. The first commit here holds the original file unchanged; the second adds safety fixes, the Debian package and the test.

GPL-2.0-only, see [LICENSE](LICENSE).
