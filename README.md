# BlenderDS

A small Blender for your Nintendo 3DS. It runs on the 3DS itself: no phone, no
second app, no computer. Make simple 3D scenes with cubes, spheres, cones and
planes, then save them to the SD card.

![BlenderDS](docs/qr-cia.png)

![The 3D view](docs/preview.png)

## What it does

- A 3D view on the top screen with a grid, a light and a moving camera.
- Cube, sphere, cone and plane shapes.
- 8 colours and a solid or wireframe view.
- Move, add, delete and change objects with the buttons on the bottom screen.
- Save and load one scene on the SD card.

It works on **Old 3DS, Old 3DS XL, 2DS, New 3DS, New 3DS XL and New 2DS XL**.

## Install

You need custom firmware (Luma3DS) and [FBI](https://github.com/Steveice10/FBI).
The release has two files. Both install with FBI from a QR code.

### The CIA (easy)

The CIA gets a Home Menu icon, a banner and a start sound.

1. Start **FBI**.
2. Go to **Remote Install**, then **Scan QR Code**.
3. Scan the QR code in `docs/qr-cia.png` (also at the top of this page).
4. Say yes. FBI downloads `BlenderDS.cia` and installs it.
5. Close FBI and start **BlenderDS** from the Home Menu.

The QR code points at:

```
https://github.com/wgsgmilo-bit/BlenderDS/releases/latest/download/BlenderDS.cia
```

### The 3DSX file

Use this one with the Homebrew Launcher, for example when the CIA does not
install.

1. Start **FBI**, then **Remote Install**, then **Scan QR Code**.
2. Scan the QR code in `docs/qr-3dsx.png`.
3. Start **BlenderDS** from the Homebrew Launcher.

The QR code points at:

```
https://github.com/wgsgmilo-bit/BlenderDS/releases/latest/download/BlenderDS.3dsx
```

## Controls

| Input | Action |
| --- | --- |
| Circle Pad | Turn the camera around the scene |
| D-pad up / down | Move the selected object up and down |
| D-pad left / right | Move the selected object left and right |
| L / R | Move the camera away or near |
| A | Add an object |
| B | Delete the selected object |
| X | Change the colour |
| Y | Change the shape |
| SELECT | Solid or wireframe |
| START | Quit |

The bottom screen has nine buttons: **ADD**, **DELETE**, **SHAPE**, **COLOR**,
**WIRE**, **RESET**, **SAVE**, **LOAD** and **VIEW**. Touch them with the stylus.
The line under the buttons shows the last action.

## Save file

The scene is saved in `sdmc:/3ds/BlenderDS/scene.txt`. It is a plain text file,
one object per line: shape, position, rotation, scale and colour. You can copy it
out with the SD card.

## Build the 3DS app

Install devkitPro with the 3DS packages, then:

```sh
export DEVKITPRO=/opt/devkitpro
export DEVKITARM=$DEVKITPRO/devkitARM
cd 3ds
make
```

This writes `3ds/BlenderDS.3dsx`.

For the `.cia` you also need [makerom](https://github.com/3DSGuy/Project_CTR/releases)
and [bannertool](https://github.com/Epicpkmn11/bannertool/releases):

```sh
cd 3ds
make cia MAKEROM=/path/to/makerom BANNERTOOL=/path/to/bannertool
```

This writes `3ds/BlenderDS.cia`, with the icon `3ds/icon.png`, the banner
`3ds/banner.png` and the start sound `3ds/banner.wav`.

## Notes

- The banner start sound is an original chime made for this project. It is not a
  Nintendo sound.
- The Blender name and logo belong to the Blender Foundation. This is a fan
  project, not affiliated with the Blender Foundation.

## License

MIT. See `LICENSE`.
