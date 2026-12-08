# Cell2Fire-World (C2F-W)

[![build & test debian-stable](https://github.com/fire2a/C2F-W/actions/workflows/build-debian-stable.yml/badge.svg)](https://github.com/fire2a/C2F-W/actions/workflows/build-debian-stable.yml)
[![build & test manylinux & ubuntu-jammy](https://github.com/fire2a/C2F-W/actions/workflows/build-manylinux.yml/badge.svg)](https://github.com/fire2a/C2F-W/actions/workflows/build-manylinux.yml)
[![build & test windows](https://github.com/fire2a/C2F-W/actions/workflows/build-windows.yml/badge.svg)](https://github.com/fire2a/C2F-W/actions/workflows/build-windows.yml)
[![build macos all](https://github.com/fire2a/C2F-W/actions/workflows/build-macos.yml/badge.svg)](https://github.com/fire2a/C2F-W/actions/workflows/build-macos.yml)
[![release](https://github.com/fire2a/C2F-W/actions/workflows/release.yml/badge.svg)](https://github.com/fire2a/C2F-W/actions/workflows/release.yml)
![License](https://img.shields.io/github/license/fire2a/C2F-W.svg)

A big-scale, grid, forest fire simulator; parallel and fast (c++) nevertheless with a friendly graphical user interface
for QGIS.

> **C2F-W v3.0** — dynamic engine only, with BEHAVE-aligned crown-fire physics and a `--skip-data` memory optimization. See [Scientific highlights](#scientific-highlights-2026).

_Originally forked from [Cell2Fire](https://github.com/cell2fire/Cell2Fire), thanks to the work of Cristobal Pais, Jaime
Carrasco, David Martell, [David L. Woodruff](https://github.com/DLWoodruff), Andres Weintraub, et al._

This fire spread simulator, supports 3 fire models:

* Kitral, formerly: [C2F+K](https://github.com/fire2a/C2FK)
* Scott&Burgan, formerly [C2F+S&B](https://github.com/fire2a/C2FSB)
* Canadian Forest Fire Behavior Prediction System, OG [Cell2Fire](https://github.com/cell2fire/Cell2Fire)

As Cell2Fire: i) the landscape is characterized as a grid, in which every cell has the same size, and the necessary
information to simulate fire spread, i.e. fuel type, elevation and ignition probability, among others; ii) exploits
parallel computation methods which allows users to run large-scale simulations in short periods of time; iii) the fires
spread within each cell is assumed to be elliptical; and iv) it includes powerful statistical, graphical output, and
spatial analysis features to facilitate the display and analysis of projected fire growth.

## Scientific highlights (2026)

This release aligns the fire-behavior physics with the reference systems and adds performance work:

- **Active crown-fire rate of spread à la BEHAVE** (Rothermel 1991; Scott & Reinhardt 2001). The active crown ROS is
  `3.34 x R(reference fuel)` evaluated with the site conditions, the 10 m wind reduced to midflame by a fixed 0.4 crown
  WAF and **no slope effect**:
  - *Scott & Burgan*: uses the **real Fuel Model 10** (Anderson 1982) through the Rothermel engine, replacing a previous
    uncited rational fit.
  - *KITRAL*: uses the **PL04** model (*Pinus radiata*) **without the slope term**, consistent with BehavePlus.
  - The previous formulations are kept behind `--legacy-crown-ros`.
- **Memory/disk optimization** `--skip-data`: builds the per-cell table directly in memory instead of writing/reading
  `Data.csv`, cutting load-time RAM by ~2/3 and speeding start-up, with bit-identical results.
- Barrier and management extensions documented in Carrasco-Barra et al. (2026): breaching (`--breach-factor`),
  spotting (`--spot-factor`), rivers/roads/firebreaks as barriers, and silvicultural treatments.

See the scientific formulation of every kernel in `docs/`.


Installation, usage, specifications available by [reading the friendly manual here](https://fire2a.github.io/docs/).

[O leyendo el manual acá](https://fire2a.github.io/documentacion/)

# Usage (TL;DR)

- [Easy](https://fire2a.github.io/docs/docs/qgis-toolbox/README.html#usage-alternatives): Use through QGIS desktop
  application
- [Moderate: CLI](#moderate-cli): Download a release or get the container
- [Collaborative](##collaborative): Clone & [compile](https://fire2a.github.io/docs/docs/Cell2Fire/README.html)

# Output examples

## Previncat's Zone 60 (Catalonian Instance): forest and a simulated fire spread with its corresponding scar and growth propagation tree.

![Example-Instance_Scar](output/example-scar.png)

## Risk metrics: Burn Probability (BP), Betweenness Centrality (BC), Downstream Protection Value (DPV), and Growth Propagation Tree (GPT).

![Example-Risk_Metrics](output/example-metrics.png)

## Easy: Graphical User Interface for QGIS

1. Install QGIS >= LTR version
2. Add [this](https://fire2a.github.io/fire-analytics-qgis-processing-toolbox-plugin/plugins.xml) as plugin server repo
   in QGIS
3. Pip install python dependendiencies to use other related algorithms such as risk metrics and landscape decision
   optimization
4. Install the plugin from the QGIS plugin manager
5. Use the plugin from the processing toolbox: Use the instance downloader to get ready instance, and then simulate your
   first wildfire!

Full guide, how to [fire2a.io/docs](https://fire2a.github.io/docs/)
Plugin
repo: [fire2a/fire-analytics-qgis-processing-toolbox-plugin](https://github.com/fire2a/fire-analytics-qgis-processing-toolbox-plugin)
repo

## Moderate: CLI

### Get a Release

Go to releases (right vertical tab bar):

1. Download the latest (non-draft) release version of the binary, choose platform:

    - Microsoft Windows (10 or 11) also includes .dll dependencies  
      `Cell2FireW_v<x.y.z>-Windows-x86_64-binary.zip`
    - Linux, targeting distribution-codename and dependent runtime libraries:  
      `Cell2FireW_v<x.y.z>-Debian.trixie.x86_64-binary.zip` needs `apt install libtiff6 libgomp1`  
      `Cell2FireW_v<x.y.z>-Ubuntu.jammy.x86_64-binary.zip` needs `apt install libtiff5 libstdc++6 libgomp1 libgcc1`
    - Most other linuxes, no dependencies. _Although it may not run parallel!_  
      `Cell2FireW_v<x.y.z>-manylinux-x86_64-binary.zip`
    - Contains them all and more, is meant for the QGIS plugin    
      `Cell2FireW_v<x.y.z>.zip`

2. Jumpstart into downloading a prepared instance, choosing:

    - Fuel model: `Kitral`, `Scott&Burgan`, or `FBP-Canada` (--sim <K|S|C>)
    - Raster format: GeoTiff`.tif` or AIIGrid`.asc`

3. Open a terminal, type the following:

```bash
# [once] make it executable
chmod +x </path/to/Cell2FireW/binary>/Cell2Fire[.suffix]
# [optional] make it accessible from other directories
export PATH=$PATH:/path/to/Cell2FireW/binar/Cell2Fire[.suffix]

# needs an empty directory to store the results
mkdir results 

# run idea
Cell2Fire[.exe|Debian.boookworm|...] --input-instance-folder </path/to/instance> --output-folder </path/to/empty/results> --sim <K|S|C> --nthreads 16 > log.txt

# example
Cell2Fire --final-grid --output-messages --out-ros --sim S --nsims 2 --seed 123 --nthreads 3 --fmc 66 --scenario 2 --cros --weather rows --input-instance-folder /tmp/processing_cdcCGk/Vilopriu_2013 --output-folder /tmp/processing_cdcCGk/Vilopriu_2013/results | tee log.txt

# check the results: to convert to tiff or see the results in QGIS, use the plugin
```

### Containerized
TL;DR:
```bash
podman build -t cell2fire -f container/Containerfile .
mkdir results
podman run -v $(pwd):/mnt cell2fire \
    --input-instance-folder /mnt/data/ScottAndBurgan/Vilopriu_2013-tif \
    --output-folder /mnt/results \
    --nsims 3 --sim S \
    --output-messages --ignitionsLog | tee results/log.txt
rm -r results/*
```

[More options and tutorial here](container/README.md)

## Collaborative

Compile it

```bash
# dependencies
sudo apt install g++ libboost-random-dev libtiff-dev
# or brew
brew install gcc@12 libomp boost libtiff # llvm ?

# fork & clone 
git clone git@github.com:<YOU>/C2F-W.git
cd C2F-W/Cell2Fire

# compile
make 
# there area other makefiles for other platforms, e.g. makefile.macos

# [optional] copies Cell2Fire to /usr/local/bin
sudo make install  
```

Other platform details at `.github/workflows/build-*.yml` and `makefile.*`


# How to cite

If you use this software, please cite the extensions paper and the original Cell2Fire model:

> Carrasco-Barra, J., et al. (2026). *New extensions of Cell2Fire software for fire risk analysis and evaluation in
> Chilean forests.* Environmental Modelling & Software, 203, 107009. https://doi.org/10.1016/j.envsoft.2025.107009

> Pais, C., Carrasco, J., Martell, D.L., Weintraub, A., Woodruff, D.L. (2021). *Cell2Fire: A Cell-Based Forest Fire
> Growth Model to Support Strategic Landscape Management Planning.* Frontiers in Forests and Global Change, 4, 692706.
> https://doi.org/10.3389/ffgc.2021.692706

# License

Distributed under the **GNU General Public License v3.0** (see `LICENSE`).
