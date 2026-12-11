<p align="center">
  <a href="https://github.com/gokberkozcicek/qcf/releases/download/v1.0.0/QCF-1.0.0-setup.exe">
    <img src="https://img.shields.io/badge/%E2%AC%87%20Download-QCF%201.0.0%20for%20Windows-2ea44f?style=for-the-badge" alt="Download QCF 1.0.0 for Windows" height="48">
  </a>
  <br>
  <sub>Windows 10/11, 64-bit · no administrator rights needed · <a href="https://github.com/gokberkozcicek/qcf/releases">all releases</a></sub>
</p>

# QCF – Quick Cold Forging

**QCF is a free Windows program for designing cold forging sequences.** Lay out the stations of a part quickly, from the cut-off to the finished shape, and check that the volume is kept from station to station.

Each station is a stack of simple sections (cylinder, truncated cone, pointed cone, cone with tip, hexagonal prism with chamfers and fillets). Every station has three groups: the **Work piece**, the **Punch** and the **Die**. Punch and die sections are cut out of the work piece, so what you see is the real formed part. All stations are shown side by side in 3D, with section views, top views, dimensions and volume charts.

![Section view of a hex nut sequence](docs/gifs/section-view.gif)

---

## Features

### Model punch and die shapes, then move sections between groups

Add a section to the Punch or Die group from the right-click menu, and it is cut out of the work piece right away. Drag a section within its group, onto another group (Work piece / Punch / Die) or onto another station. Hold **Ctrl** while dropping to copy it instead of moving it.

![Punch modelling and drag and drop between groups](docs/gifs/punch-modelling-and-drag-drop.gif)

### Change dimensions directly in the 3D view

Select one section and drag its handles to change a dimension; the value is shown while you drag. After the drag, type an exact value in the box and press **Enter** (Esc closes the box). Every value is also editable in the **Properties** panel: width across flats, height, rotation, edge radius, overlap into the previous section, and taper or fillet at the top and bottom ends.

![Changing dimensions with the handles](docs/gifs/handle-drag-dimensions.gif)

### Match Volume

Cold forging keeps the volume, so QCF checks it for you. **Match Volume** takes a master and a slave station; the slave's top work piece section gets the height that gives the master's volume. The **Volume Charts** panel shows the volume of every station and its difference from station 0, so a station that gains or loses material stands out at once.

![Match Volume dialog and volume charts](docs/gifs/match-volume.gif)

### Transfer type between stations

Each station has a **Transfer to next station** setting: **Direct** (straight arrow) or **Rotate** (curved arrow, the part is turned over on the way to the next station). Set it from the Transfer group of the ribbon or in the Properties panel.

![Changing the transfer type](docs/gifs/change-transfer-type.gif)

### Transition Simulation

Watch the part travel from one station to another. Pick the **From** and **To** stations, or step through the transfers with **Back / Next**; pause, replay and change the speed with the slider. The status line tells you how many stations the part passed and whether it arrives upside down.

![Transition simulation](docs/gifs/transition-simulation.gif)

### And also

- **Section View**: parts cut in half, with top views and dimensions; **Volume Text** and **Dimensions** overlays.
- **Multi-selection**: select several items and set a shared value on all of them at once.
- **Undo / Redo**, several projects open in tabs, **Renumber Stations**, **Move Up / Move Down**.
- **Export STEP**: one part per station, the work piece after the cut.
- **Examples**: ready-made projects (Hex bolt, Hex nut, Bushing) to start from.
- **Quick Tour** in the Help group explains every mouse action and shortcut.

---

## Mouse and keyboard

| Action | What it does |
|---|---|
| Left drag | Rotate the view |
| Middle drag / Shift + left drag | Pan |
| Mouse wheel / right drag | Zoom |
| Right click | Zoom Fit |
| Click on a part | Select that section (in the tree too) |
| Ctrl + click | Add to or remove from the selection |
| Ctrl + N / O / S | New / Open / Save |
| Ctrl + Z / Ctrl + Y | Undo / Redo |
| Alt + Up / Alt + Down | Move the selected station or section up / down |
| Ctrl + Tab | Next project tab |

---

## Built with

Qt, Open CASCADE and VTK.

## Building from source

Open `QCF/QCF.sln` in Visual Studio, or build with CMake: see [cmake/README.md](cmake/README.md) for the libraries and the steps.

## License

QCF is released under the [MIT License](LICENSE). The libraries it uses keep their own licenses; see [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md).

## Support and contact

QCF is free. If you find it useful, give the project a ⭐ on GitHub or [make a donation](https://github.com/sponsors/gokberkozcicek).

**Developer:** Burak Gökberk Özçiçek

**Requests and suggestions:** open an issue on [GitHub](https://github.com/gokberkozcicek/qcf/issues) or write an email to:

<img src="docs/contact.png" alt="Email address of the developer" width="204">
