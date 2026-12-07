#ifndef DATAGENERATOR_H
#define DATAGENERATOR_H

#include "tiffio.h"
#include <algorithm>
#include <array>
#include <cassert>
#include <cmath>
#include <cstdint>
#include <fstream>
#include <iostream>
#include <limits>
#include <memory>
#include <sstream>
#include <string>
#include <unordered_map>
#include <vector>

std::tuple<std::unordered_map<std::string, std::string>,
           std::unordered_map<std::string, std::tuple<float, float, float, float>>>
Dictionary(const std::string& filename);

std::tuple<std::vector<int>, std::vector<std::string>, int, int, float>
ForestGrid(const std::string& filename, const std::unordered_map<std::string, std::string>& Dictionary);

bool fileExists(const std::string& filename);

void DataGrids(const std::string& filename, std::vector<float>& data, int nCells);

// Paisaje cargado en memoria (rasters + tipos de combustible por celda), ~decenas de MB.
// Lo llena GenDataFile y lo consume el constructor de Cell2Fire con --skip-data para
// generar los registros por celda directamente, sin materializar la tabla de texto
// (ni Data.csv en disco ni los cientos de MB de strings): streaming raster -> struct.
struct LandscapeData
{
    std::vector<std::string> GFuelType;
    std::vector<int> GFuelTypeN;
    std::vector<float> Elevation, PS, SAZ, Curing, CBD, CBH, CCF, ProbMap, FMC, TreeHeight;
    bool valid = false;
};
extern LandscapeData g_landscape;

std::vector<std::vector<std::unique_ptr<std::string>>> GenerateDat(const LandscapeData& L,
                                                                   const std::string& InFolder);

void writeDataToFile(const std::vector<std::vector<std::unique_ptr<std::string>>>& dataGrids,
                     const std::string& InFolder);

// Genera la fila (25 campos string) de la celda i, EXACTAMENTE como GenerateDat/Data.csv.
// Reutilizada por GenerateDat (escritura) y por el llenado en memoria (--skip-data),
// de modo que ambos caminos producen registros byte-identicos.
void genDatRow(std::size_t i, const LandscapeData& L, std::vector<std::string>& out);

// writeData=false (--skip-data): no escribe Data.csv; solo deja g_landscape en memoria.
// writeData=true (por defecto): escribe Data.csv como siempre.
void GenDataFile(const std::string& InFolder, const std::string& Simulator, bool writeData);

#endif
