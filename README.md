# Cell2Fire-World (C2F-W)

[![build & test debian-stable](https://github.com/fire2a/C2F-W/actions/workflows/build-debian-stable.yml/badge.svg)](https://github.com/fire2a/C2F-W/actions/workflows/build-debian-stable.yml)
[![build & test manylinux & ubuntu-jammy](https://github.com/fire2a/C2F-W/actions/workflows/build-manylinux.yml/badge.svg)](https://github.com/fire2a/C2F-W/actions/workflows/build-manylinux.yml)
[![build & test windows](https://github.com/fire2a/C2F-W/actions/workflows/build-windows.yml/badge.svg)](https://github.com/fire2a/C2F-W/actions/workflows/build-windows.yml)
[![build macos all](https://github.com/fire2a/C2F-W/actions/workflows/build-macos.yml/badge.svg)](https://github.com/fire2a/C2F-W/actions/workflows/build-macos.yml)
[![release](https://github.com/fire2a/C2F-W/actions/workflows/release.yml/badge.svg)](https://github.com/fire2a/C2F-W/actions/workflows/release.yml)
![License](https://img.shields.io/github/license/fire2a/C2F-W.svg)

**A large-scale, fast, parallel (C++) cellular-automaton wildfire-spread simulator — with a friendly QGIS interface.**

> **C2F-W v2.0** — dynamic engine only, with BEHAVE-aligned crown-fire physics, landscape barriers
> (rivers / roads / firebreaks) with breaching and spotting, and a `--skip-data` memory optimization.
> See [Scientific highlights](#scientific-highlights-2026).

<p align="center">
  <img src="output/example-scar.png" alt="Cell2Fire-W: simulated fire, its scar and the growth propagation tree" width="640">
</p>

### Lead developer & maintainer

**Cell2Fire-W (C2F-W) is developed and maintained by [Dr. Jaime Carrasco-Barra](https://github.com/jaimecarrasco)** — Universidad Tecnológica Metropolitana (UTEM) and Instituto Sistemas Complejos de Ingeniería (ISCI), Chile.

C2F-W is the actively developed member of the Cell2Fire simulator family. It builds on the original [Cell2Fire](https://github.com/cell2fire/Cell2Fire) model by Cristóbal Pais, Jaime Carrasco, David L. Martell, Andrés Weintraub, [David L. Woodruff](https://github.com/DLWoodruff), et al.

**Scientific collaborators:** Dr. José Ramón González-Olabarría, Dr. Jordi García-Gonzalo and Dr(c). Felipe Ulloa-Fierro — [Forest Science and Technology Centre of Catalonia (CTFC), Spain](https://www.ctfc.cat/en/personal24_lindet.php?id=19); Dr. Miguel Castillo — [Laboratorio de Incendios Forestales, Facultad de Ciencias Forestales y de la Conservación de la Naturaleza, Universidad de Chile](https://forestal.uchile.cl/investigacion/Programas-y-laboratorios/laboratorio-de-incendios-forestales/equipo-de-investigacion); Dr. Horacio Gilabert — [Facultad de Agronomía e Ingeniería Forestal, Pontificia Universidad Católica de Chile](https://agronomia.uc.cl/academico/horacio-gilabert/), and Dr. Fulgecio Lisón — [Departamento de Ecología e Hidrología,  Universidad de Murcia](https://portalinvestigacion.um.es/investigadores/457653/detalle).

See [Authors & contributing](#authors--contributing).

## Fire behavior systems

C2F-W simulates fire spread under four fire behaviour prediction systems (or kernels):

* **Scott & Burgan** (US standard fuel models) — `--sim S` · formerly [C2F+S&B](https://github.com/fire2a/C2FSB)
* **KITRAL** (Chile) — `--sim K` · formerly [C2F+K](https://github.com/fire2a/C2FK)
* **Canadian Forest Fire Behaviour Prediction (FBP)** — `--sim C` · original [Cell2Fire](https://github.com/cell2fire/Cell2Fire)
* **Portugal** — `--sim P`

As in Cell2Fire: i) the landscape is a grid where every cell has the same size and carries the information needed to
simulate fire spread (fuel type, elevation, slope, ignition probability, among others); ii) parallel computation allows
large-scale simulations in short times; iii) fire spread within each cell is assumed elliptical; and iv) it includes
statistical, graphical and spatial-analysis features to display and analyse projected fire growth.

## Scientific highlights (2026)

This release aligns the fire-behaviour physics with the reference systems and adds performance work:

- **Active crown-fire rate of spread à la BEHAVE** (Rothermel 1991; Scott & Reinhardt 2001). The active crown ROS is
  `3.34 x R(reference fuel)` evaluated with the site conditions, the 10 m wind reduced to midflame by a fixed 0.4 crown
  WAF and **no slope effect**:
  - *Scott & Burgan*: uses the **real Fuel Model 10** (Anderson 1982) through the Rothermel engine, replacing a previous
    uncited rational fit.
  - *KITRAL*: uses the **PL04** model (*Pinus radiata*) **without the slope term**, consistent with BehavePlus.
  - The previous formulations are kept behind `--legacy-crown-ros`.
- **Landscape barriers and management** driven by vector layers: rivers / roads / firebreaks as barriers, with
  probabilistic **breaching** (`--breach-factor`) and **spotting** (`--spot-factor`) so fire can cross them, plus
  silvicultural **treatments** and solar/topographic moisture shading (`--fmc-shading`).
- **Memory/disk optimization** `--skip-data`: builds the per-cell table directly in memory instead of writing/reading
  `Data.csv`, cutting load-time RAM and speeding start-up, with bit-identical results.

See the scientific formulation of every kernel in [`docs/`](docs/), and the paper
[Carrasco-Barra et al. (2026)](https://doi.org/10.1016/j.envsoft.2025.107009).

## Hands-on notebooks (Colab)

Interactive, zero-install notebooks — each one builds the engine in the cloud, no local setup needed:

| Notebook | What it covers | Open |
|---|---|---|
| **Tutorial** | Guided tour: install, a single simulation, moisture scenarios, an interactive ignition map, burn-probability maps, and vector inputs & barriers. | [![Colab](https://colab.research.google.com/assets/colab-badge.svg)](https://colab.research.google.com/github/fire2a/C2F-W/blob/main/notebooks/Cell2Fire_Tutorial.ipynb) |
| **Interactive demo** | Click a point on the map to ignite and watch the fire spread. | [![Colab](https://colab.research.google.com/assets/colab-badge.svg)](https://colab.research.google.com/github/fire2a/C2F-W/blob/main/notebooks/Cell2Fire_Interactive_Demo.ipynb) |
| **Chile · Río Claro** | A real Chilean case (El Portillo, 2021): can the fire cross the river? Barrier vs breaching/spotting, validated against the observed scar (IoU). | [![Colab](https://colab.research.google.com/assets/colab-badge.svg)](https://colab.research.google.com/github/fire2a/C2F-W/blob/main/notebooks/Cell2Fire_Chile_RioClaro.ipynb) |
| **Validation · Belgium** | Validation against real Belgian wildfires with the Jaccard / IoU index. | [![Colab](https://colab.research.google.com/assets/colab-badge.svg)](https://colab.research.google.com/github/fire2a/C2F-W/blob/main/notebooks/Cell2Fire_Validation_Belgium.ipynb) |

See [`notebooks/`](notebooks/) for details.

## Documentation

Installation, usage and specifications are in the friendly manual:
**[fire2a.github.io/docs](https://fire2a.github.io/docs/)** · [manual en español](https://fire2a.github.io/documentacion/)

# Usage (TL;DR)

- [Easy](https://fire2a.github.io/docs/docs/qgis-toolbox/README.html#usage-alternatives): use through the QGIS desktop
  application
- [Moderate: CLI](#moderate-cli): download a release or get the container
- [Collaborative](#collaborative): clone & [compile](https://fire2a.github.io/docs/docs/Cell2Fire/README.html)

# Output examples

## Previncat's Zone 60 (Catalonian instance): forest and a simulated fire spread with its corresponding scar and growth propagation tree.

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

    - Fuel model: `Kitral`, `Scott&Burgan`, `FBP-Canada`, or `Portugal` (--sim <K|S|C|P>)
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
Cell2Fire[.exe|Debian.boookworm|...] --input-instance-folder </path/to/instance> --output-folder </path/to/empty/results> --sim <K|S|C|P> --nthreads 16 > log.txt

# example
Cell2Fire --final-grid --output-messages --out-ros --sim S --nsims 2 --seed 123 --nthreads 3 --fmc 66 --scenario 2 --cros --weather rows --input-instance-folder /tmp/processing_cdcCGk/Vilopriu_2013 --output-folder /tmp/processing_cdcCGk/Vilopriu_2013/results | tee log.txt

# check the results: to convert to tiff or see the results in QGIS, use the plugin
```

#### Spread neighborhood radius (`--SpreadRad`)
`--SpreadRad` controls how far a burning cell can send spread messages in one neighborhood-layer definition:

- `--SpreadRad 1` (default): immediate neighborhood (legacy behavior)
- `--SpreadRad 2`: includes one additional ring of neighbors
- in general, interior cells have `(2n+1)^2 - 1` candidate neighbors for radius `n`

The spread model keeps the original assumption that outgoing spread from a source cell `i` uses the ROS computed at source cell `i` for all candidate destination cells.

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

## Authors & contributing

**Cell2Fire-W is developed and maintained by Dr. Jaime Carrasco-Barra** (UTEM · ISCI, Chile), who leads the design and
implementation of the C2F-W extensions: the KITRAL, Scott & Burgan and Portugal kernels, the BEHAVE-aligned crown-fire
physics, the landscape barriers, the risk metrics and the QGIS-toolbox integration.

**Project collaborators** include **José Ramón González-Olabarría** and **Jordi García-Gonzalo** (Forest Science and
Technology Centre of Catalonia, CTFC, Spain), together with researchers at the University of Chile, UTEM and ISCI.

C2F-W builds on the original **Cell2Fire** model by Cristóbal Pais, Jaime Carrasco, David L. Martell, Andrés Weintraub
and David L. Woodruff (see [How to cite](#how-to-cite)), and on contributions from the Fire Advanced Analytics
([fire2a](https://github.com/fire2a)) community.

Contributions are welcome: fork the repository, create a feature branch, and open a pull request. For questions or
collaboration, open an [issue](https://github.com/fire2a/C2F-W/issues).

# How to cite

If you use this software, please cite the extensions paper and the original Cell2Fire model:

> Carrasco-Barra, J., et al. (2026). *New extensions of Cell2Fire software for fire risk analysis and evaluation in
> Chilean forests.* Environmental Modelling & Software, 203, 107009. https://doi.org/10.1016/j.envsoft.2025.107009

> González-Olabarría, J.R., Carrasco-Barra, J., Pais, C., Garcia-Gonzalo, J., Palacios-Meneses, D., Mahaluf-Recasens, R., &
> Weintraub, A. (2023). *A fire spread simulator to support tactical management decisions for Mediterranean landscapes.*
> Frontiers in Forests and Global Change, 6, 1071484. https://doi.org/10.3389/ffgc.2023.1071484

> Pais, C., Carrasco-Barra, J., Martell, D.L., Weintraub, A., Woodruff, D.L. (2021). *Cell2Fire: A Cell-Based Forest Fire
> Growth Model to Support Strategic Landscape Management Planning.* Frontiers in Forests and Global Change, 4, 692706.
> https://doi.org/10.3389/ffgc.2021.692706

# Selected applications & related work

Cell2Fire / C2F-W has been used in a range of fire-management and landscape-planning studies:

> Carrasco-Barra, J., Gonzalez-Olabarria, J.R., Palacios, D., Mahaluf, R., Garcia-Gonzalo, J., & Weintraub, A. (2025).
> *Multicriteria Firebreak Planning for Protecting Ecological and Cultural Values under Wildfire Risk: A Case Study in
> Catalonia.* Environmental and Sustainability Indicators, 100956. https://doi.org/10.1016/j.indic.2025.100956

> Carrasco-Barra, J., Mahaluf, R., Lisón, F., Pais, C., Miranda, A., de la Barra, F., & Weintraub, A. (2023). *A firebreak
> placement model for optimizing biodiversity protection at landscape scale.* Journal of Environmental Management, 342,
> 118087. https://doi.org/10.1016/j.jenvman.2023.118087

> Ulloa-Fierro, F., Álvarez-Miranda, E., Salgado-Rojas, J., González-Olabarría, J.R., Garcia-Gonzalo, J.,
> Matus-Olivares, C., & Carrasco-Barra, J. (2026). *A Bayesian-optimised network interdiction heuristic for firebreak
> placement under stochastic wildfire spread.* Ecological Informatics, 104104. https://doi.org/10.1016/j.ecoinf.2026.104104

> Murray, L., Castillo, T., de Diego, I.M., Weber, R., González, J.R., García-Gonzalo, J., & Carrasco-Barra, J. (2025).
> *Deep reinforcement learning for optimal firebreak placement in forest fire prevention.* Applied Soft Computing,
> 113043. https://doi.org/10.1016/j.asoc.2025.113043

> Pais, C., Carrasco-Barra, J., Moudio, P.E., & Shen, Z.J.M. (2021). *Downstream protection value: Detecting critical zones for
> effective fuel-treatment under wildfire risk.* Computers & Operations Research, 131, 105252.
> https://doi.org/10.1016/j.cor.2021.105252


# Acknowledgements

The development of Cell2Fire-W has been supported by:

- **ANID / FONDEF IDEA** ID20i10137 — *Diseño de paisajes resistentes a incendios forestales integrando modelos de
  simulación, optimización e inteligencia artificial* (2020–2023).
- **ANID / FONDEF IT** IT23I0109 — *Escalamiento de un sistema para el diseño de paisajes resistentes a incendios
  forestales* (2023–2025).
- **ANID / FONDECYT Postdoctoral** — *Reinforcement Learning System to Design Fire-Resistant Landscapes.*
- **EU Horizon 2020 — FIRE-RES** (2021–2025), *Preventing and fighting extreme wildfires with the integration and
  demonstration of innovative means.*
- **EU H2020-MSCA-RISE — DecisionES** (2021–2025) and **SUFORUN** (H2020-MSCA-RISE-2015).
- **UTEM** — PFI 2026 (PFI26-01) and IDeA I+D & Creación 2023.
- **Instituto Sistemas Complejos de Ingeniería (ISCI, ANID)** and the **Forest Science and Technology Centre of
  Catalonia (CTFC)**, Spain.

# License

Distributed under the **GNU General Public License v3.0** (see `LICENSE`).
