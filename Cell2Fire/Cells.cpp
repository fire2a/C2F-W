// Include classes
#include "Cells.h"
#include "CanadianFBPKernel.h"
#include "KitralKernel.h"
#include "ScottAndBurganKernel.h"
#include "ReadArgs.h"
#include "ReadCSV.h"
#include "Spotting.h"
// Include libraries
#include <algorithm>
#include <cmath>
#include <iostream>
#include <math.h>
#include <random>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <vector>
// #define RAND_MAX 0.5

using namespace std;

/**
 * @brief Constructs a Cell object for the wildfire simulation.
 *
 * Initializes the cell's properties, such as its unique identifier,
 * geographical attributes, fuel type, fire status, and other internal
 * parameters used in the simulation. Validates the cell's area and perimeter
 * consistency during initialization.
 *
 * @param _id The unique identifier for the cell (0 to size of landscape - 1).
 * @param _area The area of the cell.
 * @param _coord The coordinates of the cell, represented as a vector of
 * integers.
 * @param _fType The primary fuel type of the cell (0: NonBurnable, 1: Normal,
 * 2: Burnable).
 * @param _fType2 The secondary fuel type as a descriptive string.
 * @param _perimeter The perimeter of the cell.
 * @param _status The fire status of the cell (0: Available, 1: Burning, 2:
 * Burnt, 3: Firebreak, 4: Non Fuel).
 * @param _realId Alternative identifier of the cell (1 to size of the
 * landscape).
 */
Cells::Cells(int _id,
             double _area,
             std::vector<int> _coord,
             int _fType,
             std::string _fType2,
             double _perimeter,
             int _status,
             int _realId)
{
    // Global "dictionaries" (vectors) for status and types
    // Status: 0: "Available", 1: "Burning", 2: "Burnt", 3: "Firebreak", 4:"Non
    // Fuel"
    this->StatusD[0] = "Available";
    this->StatusD[1] = "Burning";
    this->StatusD[2] = "Burnt";
    this->StatusD[3] = "Firebreak";
    this->StatusD[4] = "Non Fuel";

    // FTypeD: 0: "NonBurnable", 1: "Normal", 2: "Burnable
    this->FTypeD[0] = "NonBurnable";
    this->FTypeD[1] = "Normal";
    this->FTypeD[2] = "Burnable";

    // Initialize fields of the Cell object
    this->id = _id;  // identifier for programming purposes: goes from 0 to size
                     // of landscape-1
    this->area = _area;
    this->coord = _coord;
    this->fType = _fType;
    this->fType2 = _fType2;
    this->perimeter = _perimeter;
    this->status = _status;
    this->realId = _realId;  // real identifier of the landscape (goes from 1 to
                             // the size of the landscape)
    this->_ctr2ctrdist = std::sqrt(this->area);

    if (std::abs(4 * this->_ctr2ctrdist - this->perimeter) > 0.01 * this->perimeter)
    {
        std::cerr << "Cell ID=" << this->id << "Area=" << this->area << "Perimeter=" << this->perimeter << std::endl;
        // maybe raise runtime error
    }

    // Inner fields
    this->gMsgList = std::unordered_map<int, std::vector<int>>();
    this->hPeriod = 0;

    this->fireStarts = 0;
    this->firebreakStarts = 0;
    this->fireStartsSeason = 0;
    this->tYears = 4;

    this->gMsgListSeason = std::unordered_map<int, std::vector<int>>();
    this->fireProgress = std::unordered_map<int, double>();
    this->angleDict = std::unordered_map<int, double>();
    this->ROSAngleDir = std::unordered_map<int, double>();
    this->distToCenter = std::unordered_map<int, double>();
}

/**
 * @brief Initializes fire-related fields for the cell during ignition.
 *
 * Populates the angles and distances to adjacent cells, and initializes the
 * Rate of Spread (ROS) per axis using cell area to compute distances in
 * meters. Initializes the internal dictionaries used for managing fire spread
 * to the cell's neighbors.
 *
 * @param coordCells A 2D vector representing the coordinates of all cells in
 * the landscape.
 * @param availSet A set of available cells that can participate in fire
 * spread.
 * @param cols The number of columns in the grid.
 * @param rows The number of rows in the grid.
 *
 * @return void
 */
void
Cells::initializeFireFields(std::vector<std::vector<int>>& coordCells,
                            // TODO: should probably make a coordinate type
                            std::unordered_set<int>& availSet,
                            int cols,
                            int rows,
                            int spreadRadius)  // WORKING CHECK OK
{
    this->angleDict.clear();
    this->ROSAngleDir.clear();
    this->distToCenter.clear();
    this->fireProgress.clear();

    std::vector<int> adj = adjacentCells(this->realId, rows, cols, spreadRadius);
    const double radToDeg = 180.0 / M_PI;

    for (auto& nb : adj)
    {
        // CP Default value is replaced: None = -1
        // std::cout << "DEBUG1: adjacent: " << nb.second << std::endl;
        if (nb != -1)
        {
            int a = -1 * coordCells[nb - 1][0] + coordCells[this->id][0];
            int b = -1 * coordCells[nb - 1][1] + coordCells[this->id][1];

            // Angle (degrees, w.r.t. E-W, East positive, non-negative). atan2
            // keeps neighbors at the same compass bearing distinct across rings,
            // which the old integer-bucketed scheme could not.
            double angle = std::atan2(-1.0 * b, -1.0 * a) * radToDeg;
            if (angle < 0.0)
            {
                angle += 360.0;
            }
            this->angleDict[nb] = angle;
            if (availSet.find(nb) != availSet.end())
            {
                // ROSAngleDir is keyed by neighbor id; -1 means "not yet set"
                this->ROSAngleDir[nb] = -1;
            }
            this->fireProgress[nb] = 0.0;
            this->distToCenter[nb] = std::sqrt(a * a + b * b) * this->_ctr2ctrdist;
        }
    }
}

/**
 * @brief Calculates the neighboring cells in the grid.
 *
 * Returns the indices of the eight neighboring cells (north, south, east,
 * west, northeast, southeast, southwest, northwest) for the cell in a grid
 * defined by the number of rows and columns. If a neighbor does not exist
 * (e.g., out of bounds), it is marked as -1.
 *
 * @param cell The index of the current cell (1-based index).
 * @param nrows The number of rows in the grid.
 * @param ncols The number of columns in the grid.
 *
 * @return A vector of integers representing the indices of the adjacent cells.
 * Each index corresponds to a neighbor: {west, east, southwest, southeast,
 * south, northwest, northeast, north}. Missing neighbors are represented by
 * -1.
 */
std::vector<int>
adjacentCells(int cell, int nrows, int ncols, int radius)
{
    if (cell <= 0 || cell > nrows * ncols)
    {
        std::vector<int> adjacents;
        return adjacents;
    }
    if (radius < 1)
    {
        radius = 1;
    }
    int row = (cell - 1) / ncols;
    int col = (cell - 1) % ncols;
    std::vector<int> adjacents;
    for (int dr = -radius; dr <= radius; ++dr)
    {
        for (int dc = -radius; dc <= radius; ++dc)
        {
            if (dr == 0 && dc == 0)
            {
                continue;
            }
            int nr = row + dr;
            int nc = col + dc;
            if (nr < 0 || nr >= nrows || nc < 0 || nc >= ncols)
            {
                continue;
            }
            adjacents.push_back(nr * ncols + nc + 1);
        }
    }
    return adjacents;
}

/**
 * @brief Selects the neighbor whose bearing is closest to the wind azimuth.
 *
 * Replaces the old angleToNb[waz] lookup, which assumed a unique neighbor at
 * each integer angle. With a spread radius greater than 1, several neighbors
 * can share a bearing, so the closest-by-angle (then closest-by-distance)
 * neighbor is chosen. Returns this cell's own id when there are no neighbors.
 */
int
Cells::selectHeadCell(double windAzimuth) const
{
    if (this->angleDict.empty())
    {
        return this->realId;
    }
    double target = std::fmod(windAzimuth, 360.0);
    if (target < 0.0)
    {
        target += 360.0;
    }

    int bestNeighbor = this->realId;
    double bestAngleDiff = 1e9;
    double bestDistance = 1e18;
    for (const auto& nbAndAngle : this->angleDict)
    {
        const int nb = nbAndAngle.first;
        const double angle = nbAndAngle.second;
        double diff = std::fabs(angle - target);
        diff = std::min(diff, 360.0 - diff);
        double dist = this->distToCenter.count(nb) ? this->distToCenter.at(nb) : 1e18;

        if (diff < bestAngleDiff || (std::fabs(diff - bestAngleDiff) < 1e-9 && dist < bestDistance))
        {
            bestAngleDiff = diff;
            bestDistance = dist;
            bestNeighbor = nb;
        }
    }
    return bestNeighbor;
}

/*
        New functions for calculating the ROS based on the fire angles
        Distribute the rate of spread (ROS,ros) to the axes given in the
   AngleList. All angles are w.t.r. E-W with East positive and in non-negative
   degrees. Inputs: thetafire: direction of "forward" forward : forward ROS
                        flank: ROS normal to forward (on both sides)
                        back: ROS in the opposide direction of forward
                        AngleList: List of angles for the axes connecting
   centers of interest (might have less than 8 angles) Effect: Populate the
   ROSAngleDir, whose indexes are the angles, with ROS values.

        Returns       void
 */
/**
 *
 * @param thetafire
 * @param forward
 * @param flank
 * @param back
 */
void
Cells::ros_distr_old(double thetafire, double forward, double flank, double back)
{
    // WORKING CHECK OK
    // ROSAngleDir is keyed by neighbor id; look up the bearing via angleDict.
    for (auto& nbRos : this->ROSAngleDir)
    {
        double offset = std::abs(this->angleDict[nbRos.first] - thetafire);

        double base = ((int)(offset)) / 90 * 90;
        double result;

        // Distribute ROS
        if (offset >= 0 && offset <= 90)
        {
            result = this->allocate(offset, 0, forward, flank);
        }
        else if (offset > 90 && offset < 180)
        {
            result = this->allocate(offset, 90, flank, back);
        }
        else if (offset >= 180 && offset <= 270)
        {
            result = this->allocate(offset, 180, back, flank);
        }
        else if (offset > 270 && offset < 360)
        {
            result = this->allocate(offset, 270, flank, forward);
        }
        this->ROSAngleDir[nbRos.first] = result;
    }
}

/**
 * @brief Calculates the radial distance for a given angle in an ellipse
 * defined by its semi-major and semi-minor axes.
 *
 * Computes the distance from the center of an ellipse to its perimeter at a
 * specified angle using the polar equation of an ellipse. The semi-major axis
 * (`a`) and semi-minor axis (`b`) define the ellipse's geometry.
 *
 * @param theta The angle (in degrees) from the ellipse's major axis.
 * @param a The length of the semi-major axis of the ellipse.
 * @param b The length of the semi-minor axis of the ellipse.
 *
 * @return The radial distance from the ellipse's center to its perimeter at
 * the given angle.
 */
// TODO: citation needed
double
Cells::rhoTheta(double theta, double a, double b)
{
    const double pi = 3.141592653589793;

    double c2, e, r1, r2, r;

    c2 = std::pow(a, 2) - std::pow(b, 2);
    e = std::sqrt(c2) / a;

    r1 = a * (1 - std::pow(e, 2));
    r2 = 1 - e * std::cos(theta * pi / 180.0);
    r = r1 / r2;
    return r;
}

/**
 * @brief Distributes the Rate of Spread (ROS) across the cell's neighbors
 * based on fire direction and ellipse geometry.
 *
 * Updates the ROS for each neighbor in the `ROSAngleDir` dictionary using an
 * elliptical model. The ROS is scaled by the elliptical geometry parameters
 * and a factor (`EFactor`), with adjustments based on the fire's heading
 * direction.
 *
 * @param thetafire The direction of the fire's spread (in degrees).
 * @param a The semi-major axis of the ellipse representing fire spread.
 * @param b The semi-minor axis of the ellipse representing fire spread.
 * @param EFactor A scaling factor.
 *
 * @return void
 */
void
Cells::ros_distr_V2(double thetafire, double a, double b, double c, double EFactor)
{

    // Ros allocation for each neighbor inside the dictionary
    // ROSAngleDir is keyed by neighbor id; look up the bearing via angleDict.
    for (auto& nbRos : this->ROSAngleDir)
    {
        double offset = this->angleDict[nbRos.first] - thetafire;

        if (offset < 0)
        {
            offset += 360;
        }
        if (offset > 360)
        {
            offset -= 360;
        }
        this->ROSAngleDir[nbRos.first] = rhoTheta(offset, a, b) * EFactor;
    }
}

double
Cells::allocate(double offset, double base, double ros1, double ros2)
{
    double d = (offset - base) / 90;
    return (1 - d) * ros1 + d * ros2;
}

/**
 * @brief  Calculates the cell's slope effect
 *
 * @param elev_i elevation of burning cell
 * @param elev_j elevation of cell reached by fire
 * @param cellsize side of a cell
 */

float
Cells::slope_effect(float elev_i, float elev_j, int cellsize)
{
    float ps_ij = (elev_j - elev_i) / cellsize;
    float se;
    se = 1. + 0.023322 * ps_ij + 0.00013585 * std::pow(ps_ij, 2);

    return se;
}

/**
 * @brief Manage's the cell's response to being reached by fire.
 *
 * Calculates fire dynamics such as rate of spread (ROS), intensity, flame
 * length, and other metrics based on the simulation's parameters and
 * environmental inputs. It determines if the cell begins to spread fire, if
 * so, messages are sent to neighboring cells. It also logs fire metrics for
 * further analysis.
 *
 * @param period Current simulation period or timestep.
 * @param AvailSet A set of available cells in the simulation (unused in this
 * function, included for compatibility).
 * @param df_ptr Array containing cell-specific environmental and fuel data.
 * @param coef Pointer to a structure containing fuel coefficients used in ROS
 * calculations.
 * @param coordCells A vector of coordinate mappings for the cells.
 * @param Cells_Obj A mapping of cell IDs to their corresponding `Cells`
 * objects.
 * @param args Pointer to a structure containing global simulation arguments
 * and configurations.
 * @param wdf_ptr Pointer to the weather data structure containing wind speed,
 * direction, and other weather variables.
 * @param FSCell A vector to store fire spread information, including source
 * cell, target cell, period, and ROS values.
 * @param crownMetrics A vector to store metrics related to crown fire
 * behavior.
 * @param activeCrown A boolean reference indicating whether crown fire
 * activity is ongoing.
 * @param randomROS A random value applied to ROS calculations when
 * stochasticity is enabled.
 * @param perimeterCells Cell size, perimeter of a cell.
 * @param crownState A vector tracking the crown fire state of each cell.
 * @param crownFraction A vector tracking the fraction of fire in the crown
 * layer for each cell.
 * @param surfFraction A vector tracking the fraction of fire in the surface
 * layer for each cell.
 * @param Intensities A vector tracking the fire intensity for each cell.
 * @param RateOfSpreads A vector tracking the rate of spread for each cell.
 * @param SurfaceFlameLengths A vector tracking the flame length for each cell.
 * @param CrownFlameLengths A vector tracking the crownfire flame length for each cell.
 * @param CrownIntensities A vector tracking the crown fire intensity for each cell.
 * @param MaxFlameLengths A vector tracking the maximum between surface and crown flame lengths.
 *
 * @return A vector of integers representing the list of neighboring cells that
 * should receive a message indicating fire has reached them.
 */

std::vector<int>
Cells::manageFire(int period,
                  std::unordered_set<int>& AvailSet,
                  inputs df_ptr[],
                  fuel_coefs* coef,
                  std::vector<std::vector<int>>& coordCells,
                  std::unordered_map<int, Cells>& Cells_Obj,
                  arguments* args,
                  weatherDF* wdf_ptr,
                  std::vector<double>* FSCell,
                  std::vector<float>* crownMetrics,
                  bool& activeCrown,
                  double randomROS,
                  int perimeterCells,
                  std::vector<int>& crownState,
                  std::vector<float>& crownFraction,
                  std::vector<float>& surfFraction,
                  std::vector<float>& Intensities,
                  std::vector<float>& RateOfSpreads,
                  std::vector<float>& SurfaceFlameLengths,
                  std::vector<float>& CrownFlameLengths,
                  std::vector<float>& CrownIntensities,
                  std::vector<float>& MaxFlameLengths)
{
    // Special flag for repetition (False = -99 for the record)
    int repeat = -99;

    // msg lists contains integers (True = -100)
    std::vector<int> msg_list_aux;
    msg_list_aux.push_back(0);
    std::vector<int> msg_list;

    int head_angle = wdf_ptr->waz - 90;
    if (head_angle < 0)
        head_angle += 360;

    head_angle = std::round(head_angle / 45.0) * 45.0;

    int head_cell = selectHeadCell(head_angle);  // head cell for slope calculation
    if (head_cell <= 0)                       // solve boundaries case
    {
        head_cell = this->realId;  // as it is used only for slope calculation, if
                                   // it is a boundary cell, it uses the
                                   // same
                                   // cell, so it uses a no slope scenario
    }

    // Compute main angle and ROSs: forward, flanks and back
    main_outs mainstruct = {};
    main_outs metrics = {};
    snd_outs sndstruct;
    fire_struc headstruct, backstruct, flankstruct, metrics2;

    // Calculate parameters
    if (args->Simulator == "K")
    {
        calculate_k(&df_ptr[this->realId - 1],
                    &df_ptr[head_cell - 1],
                    perimeterCells,
                    coef,
                    args,
                    &mainstruct,
                    &sndstruct,
                    &headstruct,
                    &flankstruct,
                    &backstruct,
                    activeCrown,
                    wdf_ptr);
    }
    else if (args->Simulator == "S")
    {
        calculate_s(&df_ptr[this->realId - 1],
                    coef,
                    args,
                    &mainstruct,
                    &sndstruct,
                    &headstruct,
                    &flankstruct,
                    &backstruct,
                    activeCrown,
                    wdf_ptr);
    }
    else if (args->Simulator == "C")
    {
        calculate_fbp(
            &df_ptr[this->realId - 1], coef, &mainstruct, &sndstruct, &headstruct, &flankstruct, &backstruct, wdf_ptr);
    }

    else if (args->Simulator == "P")
    {
        calculate_s(&df_ptr[this->realId - 1],
                    coef,
                    args,
                    &mainstruct,
                    &sndstruct,
                    &headstruct,
                    &flankstruct,
                    &backstruct,
                    activeCrown,
                    wdf_ptr);
    }

    /*  ROSs DEBUG!   */
    if (args->verbose)
    {
        std::cout << "*********** ROSs debug ************" << std::endl;
        std::cout << "-------Input Structure--------" << std::endl;
        std::cout << "fueltype: " << df_ptr[this->realId - 1].fueltype << std::endl;
        std::cout << "nfueltype: " << df_ptr[this->realId - 1].nftype << std::endl;

        std::cout << "ps: " << df_ptr[this->realId - 1].ps << std::endl;
        std::cout << "elev: " << df_ptr[this->realId - 1].elev << std::endl;
        std::cout << "cbd: " << df_ptr[this->realId - 1].cbd << std::endl;
        std::cout << "cbh: " << df_ptr[this->realId - 1].cbh << std::endl;
        std::cout << "tree height: " << df_ptr[this->realId - 1].tree_height << std::endl;
        std::cout << "ccf: " << df_ptr[this->realId - 1].ccf << std::endl;
        std::cout << "\n-------Mainout Structure--------" << std::endl;
        std::cout << "rss: " << mainstruct.rss << std::endl;
        std::cout << "angle: " << mainstruct.angle << std::endl;
        std::cout << "fl: " << mainstruct.fl << std::endl;
        std::cout << "fh: " << mainstruct.fh << std::endl;
        std::cout << "a:" << mainstruct.a << std::endl;
        std::cout << "b:" << mainstruct.b << std::endl;
        std::cout << "c:" << mainstruct.c << std::endl;
        std::cout << "covertype: " << mainstruct.covertype << std::endl;
        std::cout << "cros: " << mainstruct.crown << std::endl;
        std::cout << "\n-------Headout Structure--------" << std::endl;
        std::cout << "ros: " << headstruct.ros * args->HFactor << std::endl;
        std::cout << "rss: " << headstruct.rss << std::endl;
        std::cout << "\n------- Flank Structure--------" << std::endl;
        std::cout << "ros: " << flankstruct.ros * args->FFactor << std::endl;
        std::cout << "rss: " << flankstruct.rss << std::endl;
        std::cout << "\n------- Back Structure--------" << std::endl;
        std::cout << "ros: " << backstruct.ros * args->BFactor << std::endl;
        std::cout << "rss: " << backstruct.rss << std::endl;
        std::cout << "\n------- Extra --------" << std::endl;
        std::cout << "lb: " << sndstruct.lb * args->BFactor << std::endl;
        std::cout << "*********** ROSs debug ************" << std::endl;
    }
    /*                         */

    double cartesianAngle = 270 - wdf_ptr->waz;  // - 90;   // CHECK!!!!!
    if (cartesianAngle < 0)
    {
        cartesianAngle += 360;
    }

    // Adjusting from Spanish forests angle
    cartesianAngle = wdf_ptr->waz;
    if (args->Simulator == "S" || args->Simulator == "K")
        cartesianAngle = mainstruct.raz;  // FARSITE/KITRAL: dir. resultante viento+pendiente
    double offset = cartesianAngle + 270;
    cartesianAngle = 360 - (offset >= 360) * (cartesianAngle - 90) - (offset < 360) * offset;
    if (cartesianAngle == 360)
        cartesianAngle = 0;
    if (cartesianAngle < 0)
        cartesianAngle += 360;

    double ROSRV = 0;
    if (args->ROSCV > 0)
    {
        // std::srand(args->seed);
        // std::default_random_engine generator(args->seed);
        // std::normal_distribution<double> distribution(0.0,1.0);
        ROSRV = randomROS;
    }

    // Display if verbose True (ROSs, Main angle, and ROS std (if included))
    if (args->verbose)
    {
        std::cout << "Main Angle (raz): " << wdf_ptr->waz << " Cartesian: " << cartesianAngle << std::endl;
        std::cout << "Front ROS Value: " << headstruct.ros * args->HFactor << std::endl;
        std::cout << "Flanks ROS Value: " << flankstruct.ros * args->FFactor << std::endl;
        std::cout << "Rear ROS Value: " << backstruct.ros * args->BFactor << std::endl;
        std::cout << "Std Normal RV for Stochastic ROS CV: " << ROSRV << std::endl;
    }

    // If cell cannot send (thresholds), then it will be burned out in the main
    // loop
    // Factor de ajuste por tipo de combustible (FARSITE fuel adjustment factor):
    // multiplica el ROS de forma uniforme, sin deformar la elipse. Se aplica tanto al
    // ROS de cabeza que decide si la celda propaga como a la distribucion angular, de
    // modo que un factor de 3 triplique la velocidad en todas las direcciones.
    const double fuelAdj = fuelAdjOf(df_ptr[this->realId - 1].nftype);

    double HROS = (1 + args->ROSCV * ROSRV) * headstruct.ros * args->HFactor * fuelAdj;

    // Extra debug step for sanity checks
    if (args->verbose)
    {
        std::cout << "\nSending message conditions" << std::endl;
        std::cout << "HROS: " << HROS << " Threshold: " << args->ROSThreshold << std::endl;
    }

    // Check thresholds for sending messages
    if (HROS > args->ROSThreshold)
    {
        // True = -100
        repeat = -100;

        if (args->verbose)
        {
            std::cout << "\nRepeat condition: " << repeat << std::endl;
            std::cout << "Cell can send messages" << std::endl;
        }

        // ROS distribution method

        ros_distr_V2(cartesianAngle,
                     mainstruct.a * args->HFactor,
                     mainstruct.b * args->FFactor,
                     mainstruct.c * args->BFactor,
                     args->EFactor * fuelAdj);
        // std::cout << "Sale de Ros Dist" << std::endl;

        // Fire progress using ROS from burning cell, not the neighbors //
        // vector<double> toPop = vector<double>();

        // this is a iterator through the keyset of a dictionary
        for (auto& _angle : this->ROSAngleDir)
        {
            int nb = _angle.first;
            double angle = this->angleDict[nb];
            float ros = (1 + args->ROSCV * ROSRV) * _angle.second;
            float roundedRos = static_cast<float>(std::ceil(ros * 100.0) / 100.0);

            if (std::isnan(ros))
            {
                ros = 1e-4;
            }

            if (args->verbose)
            {
                std::cout << "     (angle, realized ros in m/min): (" << angle << ", " << ros << ")" << std::endl;
            }
            if (args->Simulator == "P")
            {
                // Portugal: mantiene su efecto de pendiente pareado (lineal entre celdas)
                float se = slope_effect(df_ptr[this->realId - 1].elev, df_ptr[nb - 1].elev, this->perimeter / 4.);
                if (args->verbose)
                {
                    std::cout << "Slope effect: " << se << std::endl;
                }
                this->fireProgress[nb] += ros * args->FirePeriodLen * se;  // Updates fire progress
            }
            else
                // S&B (FARSITE): la pendiente ya está en ROS de cabeza + dirección (raz)
                this->fireProgress[nb] += ros * args->FirePeriodLen;

            // If the message arrives to the adjacent cell's center, send a
            // message
            if (this->fireProgress[nb] >= this->distToCenter[nb])
            {
                msg_list.push_back(nb);
                FSCell->push_back(double(this->realId));
                FSCell->push_back(double(nb));
                FSCell->push_back(double(period));
                FSCell->push_back(roundedRos);
                if (args->Simulator == "K")
                {
                    determine_destiny_metrics_k(&df_ptr[int(nb) - 1], coef, args, &metrics);
                }
                else if (args->Simulator == "S")
                {
                    determine_destiny_metrics_s(&df_ptr[int(nb) - 1], coef, args, &metrics, wdf_ptr);
                }
                else if (args->Simulator == "C")
                {
                    determine_destiny_metrics_fbp(&df_ptr[int(nb) - 1], coef, &metrics, &metrics2, wdf_ptr);
                }
                else if (args->Simulator == "P")
                {
                    determine_destiny_metrics_s(&df_ptr[int(nb) - 1], coef, args, &metrics, wdf_ptr);
                }
                crownState[this->realId - 1] = mainstruct.crown;
                crownState[nb - 1] = metrics.crown;
                RateOfSpreads[this->realId - 1] = roundedRos;  // max(roundedRos, RateOfSpreads[this->realId - 1]);
                RateOfSpreads[nb - 1] = roundedRos;
                Intensities[this->realId - 1] = mainstruct.sfi;
                Intensities[nb - 1] = metrics.sfi;
                crownFraction[this->realId - 1] = mainstruct.cfb;
                crownFraction[nb - 1] = metrics.cfb;
                surfFraction[this->realId] = mainstruct.sfc;
                surfFraction[nb] = metrics.sfc;
                SurfaceFlameLengths[this->realId - 1] = mainstruct.fl;
                SurfaceFlameLengths[nb - 1] = metrics.fl;
                if ((args->AllowCROS) && (args->Simulator == "S" || args->Simulator == "P" || args->Simulator == "K"))
                {
                    float comp_zero = 0;
                    MaxFlameLengths[this->realId - 1]
                        = std::max({ mainstruct.crown_flame_length, mainstruct.fl, comp_zero });
                    MaxFlameLengths[nb - 1] = std::max({ metrics.crown_flame_length, metrics.fl, comp_zero });
                    CrownFlameLengths[this->realId - 1] = mainstruct.crown_flame_length;
                    CrownFlameLengths[nb - 1] = metrics.crown_flame_length;
                    CrownIntensities[this->realId - 1] = mainstruct.crown_intensity;
                    CrownIntensities[nb - 1] = metrics.crown_intensity;
                }
                else
                {
                    MaxFlameLengths[this->realId - 1] = mainstruct.fl;
                    MaxFlameLengths[nb - 1] = metrics.fl;
                }

                // cannot mutate ROSangleDir during iteration.. we do it like 10
                // lines down toPop.push_back(angle);
                /*if (verbose) {
                        //fill out this verbose section
                        std::cout << "MSG list" << msg_list << std::endl;
                }*/
            }

            // Info for debugging status of the cell and fire evolution
            if (this->fireProgress[nb] < this->distToCenter[nb] && repeat == -100 && -100 != msg_list_aux[0])
            {
                if (args->verbose)
                {
                    std::cout << "A Repeat = TRUE flag is sent in order to "
                                 "continue with the current fire....."
                              << std::endl;
                    std::cout << "Main workaround of the new sim logic....." << std::endl;
                }
                msg_list_aux[0] = repeat;
            }
        }

        if (args->verbose)
        {
            printf("fireProgress Dict: ");
            for (auto& nb : this->fireProgress)
            {
                std::cout << " " << nb.first << " : " << nb.second;
            }
            std::cout << std::endl;
        }
    }

    // If original is empty (no messages but fire is alive if aux_list is not
    // empty)
    if (msg_list.empty())
    {
        if (msg_list_aux[0] == -100)
        {
            msg_list = msg_list_aux;
        }

        else
        {
            this->status = 2;  // we are done sending messages, call us burned
        }
    }

    if (args->verbose)
    {
        std::cout << " ----------------- End of new manageFire function "
                     "-----------------"
                  << std::endl;
    }
    return msg_list;
}

/**

        Manage fire for BBO tuning version

*/

std::vector<int>
Cells::manageFireBBO(int period,
                     std::unordered_set<int>& AvailSet,
                     inputs* df_ptr,
                     fuel_coefs* coef,
                     std::vector<std::vector<int>>& coordCells,
                     std::unordered_map<int, Cells>& Cells_Obj,
                     arguments* args,
                     weatherDF* wdf_ptr,
                     std::vector<double>* FSCell,
                     std::vector<float>* crownMetrics,
                     bool& activeCrown,
                     double randomROS,
                     int perimeterCells,
                     std::vector<float>& EllipseFactors,
                     std::vector<int>& crownState,
                     std::vector<float>& crownFraction,
                     std::vector<float>& surfFraction,
                     std::vector<float>& Intensities,
                     std::vector<float>& RateOfSpreads,
                     std::vector<float>& FlameLengths)
{
    // Special flag for repetition (False = -99 for the record)
    int repeat = -99;

    // msg lists contains integers (True = -100)
    std::vector<int> msg_list_aux;
    msg_list_aux.push_back(0);
    std::vector<int> msg_list;

    // Compute main angle and ROSs: forward, flanks and back
    main_outs mainstruct, metrics;
    snd_outs sndstruct;
    fire_struc headstruct, backstruct, flankstruct, metrics2;

    // Populate inputs
    int head_cell = selectHeadCell(wdf_ptr->waz);  // head cell for slope calculation
    if (head_cell <= 0)                       // solve boundaries case
    {
        head_cell = this->realId;  // as it is used only for slope calculation, if
                                   // it is a boundary cell, it uses the same
                                   // cell, so it uses a no slope scenario
    }
    // Calculate parameters

    if (args->Simulator == "K")
    {
        calculate_k(&df_ptr[this->realId - 1],
                    &df_ptr[head_cell - 1],
                    perimeterCells,
                    coef,
                    args,
                    &mainstruct,
                    &sndstruct,
                    &headstruct,
                    &flankstruct,
                    &backstruct,
                    activeCrown,
                    wdf_ptr);
    }
    else if (args->Simulator == "S")
    {
        calculate_s(&df_ptr[this->realId - 1],
                    coef,
                    args,
                    &mainstruct,
                    &sndstruct,
                    &headstruct,
                    &flankstruct,
                    &backstruct,
                    activeCrown,
                    wdf_ptr);
    }

    else if (args->Simulator == "C")
    {
        calculate_fbp(
            &df_ptr[this->realId - 1], coef, &mainstruct, &sndstruct, &headstruct, &flankstruct, &backstruct, wdf_ptr);
    }
    else if (args->Simulator == "P")
    {
        calculate_s(&df_ptr[this->realId - 1],
                    coef,
                    args,
                    &mainstruct,
                    &sndstruct,
                    &headstruct,
                    &flankstruct,
                    &backstruct,
                    activeCrown,
                    wdf_ptr);
    }

    /*  ROSs DEBUG!   */
    if (args->verbose)
    {
        std::cout << "*********** ROSs debug ************" << std::endl;
        std::cout << "-------Input Structure--------" << std::endl;
        std::cout << "fueltype: " << df_ptr->fueltype << std::endl;
        std::cout << "ps: " << df_ptr->ps << std::endl;
        std::cout << "saz: " << df_ptr->saz << std::endl;
        std::cout << "cur: " << df_ptr->cur << std::endl;
        std::cout << "elev: " << df_ptr->elev << std::endl;
        std::cout << "\n-------Mainout Structure--------" << std::endl;
        std::cout << "rss: " << mainstruct.rss << std::endl;
        std::cout << "angle: " << mainstruct.angle << std::endl;
        std::cout << "fl: " << mainstruct.fl << std::endl;
        std::cout << "fh: " << mainstruct.fh << std::endl;
        std::cout << "a:" << mainstruct.a << std::endl;
        std::cout << "b:" << mainstruct.b << std::endl;
        std::cout << "c:" << mainstruct.c << std::endl;
        std::cout << "covertype: " << mainstruct.covertype << std::endl;
        std::cout << "cros: " << mainstruct.crown << std::endl;
        std::cout << "\n-------Headout Structure--------" << std::endl;
        std::cout << "ros: " << headstruct.ros * args->HFactor << std::endl;
        std::cout << "rss: " << headstruct.rss << std::endl;
        std::cout << "\n------- Flank Structure--------" << std::endl;
        std::cout << "ros: " << flankstruct.ros * args->FFactor << std::endl;
        std::cout << "rss: " << flankstruct.rss << std::endl;
        std::cout << "\n------- Back Structure--------" << std::endl;
        std::cout << "ros: " << backstruct.ros * args->BFactor << std::endl;
        std::cout << "rss: " << backstruct.rss << std::endl;
        std::cout << "\n------- Extra --------" << std::endl;
        std::cout << "lb: " << sndstruct.lb * args->BFactor << std::endl;
        std::cout << "*********** ROSs debug ************" << std::endl;
    }
    /*                         */

    double cartesianAngle = 270 - wdf_ptr->waz;  // - 90;   // CHECK!!!!!
    if (cartesianAngle < 0)
    {
        cartesianAngle += 360;
    }

    // Adjusting from Spanish forests angle
    cartesianAngle = wdf_ptr->waz;
    if (args->Simulator == "S" || args->Simulator == "K")
        cartesianAngle = mainstruct.raz;  // FARSITE/KITRAL: dir. resultante viento+pendiente
    double offset = cartesianAngle + 270;
    cartesianAngle = 360 - (offset >= 360) * (cartesianAngle - 90) - (offset < 360) * offset;
    if (cartesianAngle == 360)
        cartesianAngle = 0;
    if (cartesianAngle < 0)
        cartesianAngle += 360;

    double ROSRV = 0;
    if (args->ROSCV > 0)
    {
        // std::srand(args->seed);
        // std::default_random_engine generator(args->seed);
        // std::normal_distribution<double> distribution(0.0,1.0);
        ROSRV = randomROS;
    }

    // Display if verbose True (ROSs, Main angle, and ROS std (if included))
    if (args->verbose)
    {
        std::cout << "Main Angle (raz): " << wdf_ptr->waz << " Cartesian: " << cartesianAngle << std::endl;
        std::cout << "Front ROS Value: " << headstruct.ros * EllipseFactors[0] << std::endl;
        std::cout << "Flanks ROS Value: " << flankstruct.ros * EllipseFactors[1] << std::endl;
        std::cout << "Rear ROS Value: " << backstruct.ros * EllipseFactors[2] << std::endl;
        std::cout << "Std Normal RV for Stochastic ROS CV: " << ROSRV << std::endl;
    }

    // If cell cannot send (thresholds), then it will be burned out in the main
    // loop
    double HROS = (1 + args->ROSCV * ROSRV) * headstruct.ros * EllipseFactors[0];

    // Extra debug step for sanity checks
    if (args->verbose)
    {
        std::cout << "\nSending message conditions" << std::endl;
        std::cout << "HROS: " << HROS << " Threshold: " << args->ROSThreshold << std::endl;
    }

    // Check thresholds for sending messages
    if (HROS > args->ROSThreshold)
    {
        // True = -100
        repeat = -100;

        if (args->verbose)
        {
            std::cout << "\nRepeat condition: " << repeat << std::endl;
            std::cout << "Cell can send messages" << std::endl;
        }

        // ROS distribution method
        // ros_distr(mainstruct.raz,  headstruct.ros, flankstruct.ros,
        // backstruct.ros); std::cout << "Entra a Ros Dist" << std::endl;
        /*ros_distr(cartesianAngle,
                                  headstruct.ros * EllipseFactors[0],
                                  flankstruct.ros * EllipseFactors[1],
                                  backstruct.ros * EllipseFactors[2],
                                  EllipseFactors[3]);
        */
        ros_distr_V2(cartesianAngle,
                     mainstruct.a * EllipseFactors[0],
                     mainstruct.b * EllipseFactors[1],
                     mainstruct.c * EllipseFactors[2],
                     EllipseFactors[3]);
        // std::cout << "Sale de Ros Dist" << std::endl;

        // Fire progress using ROS from burning cell, not the neighbors //
        // vector<double> toPop = vector<double>();

        // this is a iterator through the keyset of a dictionary
        for (auto& _angle : this->ROSAngleDir)
        {
            int nb = _angle.first;
            double angle = this->angleDict[nb];
            double ros = (1 + args->ROSCV * ROSRV) * _angle.second;

            if (args->verbose)
            {
                std::cout << "     (angle, realized ros in m/min): (" << angle << ", " << ros << ")" << std::endl;
            }

            // Workaround PeriodLen in 60 minutes
            this->fireProgress[nb] += ros * args->FirePeriodLen;  // Updates fire progress

            // If the message arrives to the adjacent cell's center, send a
            // message
            if (this->fireProgress[nb] >= this->distToCenter[nb])
            {
                msg_list.push_back(nb);
                FSCell->push_back(double(this->realId));
                FSCell->push_back(double(nb));
                FSCell->push_back(double(period));
                FSCell->push_back(ros);
                if (args->Simulator == "K")
                {
                    determine_destiny_metrics_k(&df_ptr[int(nb) - 1], coef, args, &metrics);
                }
                else if (args->Simulator == "S")
                {
                    determine_destiny_metrics_s(&df_ptr[int(nb) - 1], coef, args, &metrics, wdf_ptr);
                }
                else if (args->Simulator == "C")
                {
                    determine_destiny_metrics_fbp(&df_ptr[int(nb) - 1], coef, &metrics, &metrics2, wdf_ptr);
                }
                else if (args->Simulator == "P")
                {
                    determine_destiny_metrics_s(&df_ptr[int(nb) - 1], coef, args, &metrics, wdf_ptr);
                }
                crownState[this->realId - 1] = mainstruct.crown;
                crownState[nb - 1] = metrics.crown;
                RateOfSpreads[this->realId - 1] = double(std::ceil(ros * 100.0) / 100.0);
                RateOfSpreads[nb - 1] = double(std::ceil(ros * 100.0) / 100.0);
                Intensities[this->realId - 1] = mainstruct.sfi;
                Intensities[nb - 1] = metrics.sfi;
                crownFraction[this->realId - 1] = mainstruct.cfb;
                crownFraction[nb - 1] = metrics.cfb;
                surfFraction[this->realId] = mainstruct.sfc;
                surfFraction[nb] = metrics.sfc;
                FlameLengths[this->realId - 1] = mainstruct.fl;
                FlameLengths[nb - 1] = metrics.fl;
                // cannot mutate ROSangleDir during iteration.. we do it like 10
                // lines down toPop.push_back(angle);
                /*if (verbose) {
                        //fill out this verbose section
                        std::cout << "MSG list" << msg_list << std::endl;
                }*/
            }

            // Info for debugging status of the cell and fire evolution
            if (this->fireProgress[nb] < this->distToCenter[nb] && repeat == -100 && -100 != msg_list_aux[0])
            {
                if (args->verbose)
                {
                    std::cout << "A Repeat = TRUE flag is sent in order to "
                                 "continue with the current fire....."
                              << std::endl;
                    std::cout << "Main workaround of the new sim logic....." << std::endl;
                }
                msg_list_aux[0] = repeat;
            }
        }

        if (args->verbose)
        {
            printf("fireProgress Dict: ");
            for (auto& nb : this->fireProgress)
            {
                std::cout << " " << nb.first << " : " << nb.second;
            }
            std::cout << std::endl;
        }
    }

    // If original is empty (no messages but fire is alive if aux_list is not
    // empty)
    if (msg_list.empty())
    {
        if (msg_list_aux[0] == -100)
        {
            msg_list = msg_list_aux;
        }

        else
        {
            this->status = 2;  // we are done sending messages, call us burned
        }
    }

    if (args->verbose)
    {
        std::cout << " ----------------- End of new manageFire function "
                     "-----------------"
                  << std::endl;
    }
    return msg_list;
}

/**
 * @brief Checks if a cell that has been reached by fire begins to burn.
 *
 * If the ROS is above a threshold for burning then the cell ignites.
 *
 * @return	True if the cell starts to burn, False if not.
 *
 * @param period      Current simulation period or time step.
 * @param NMsg        Current simulation year.
 * @param season      int
 * @param df Array containing cell-specific environmental and fuel data.
 * @param coef Pointer to a structure containing fuel coefficients used in ROS
 * calculations.
 * @param args Pointer to a structure containing global simulation arguments
 * and configurations. The ROS threshold should be stored here with the key
 * "ROSThreshold".
 * @param wdf_ptr Pointer to the weather data structure containing wind speed,
 * direction, and other weather variables.
 * @param activeCrown A boolean reference indicating whether crown fire
 * activity is ongoing.
 * @param perimeterCells Cell size, perimeter of a cell.
 */

bool
Cells::get_burned(int period,
                  int season,
                  int NMsg,
                  inputs df[],
                  fuel_coefs* coef,
                  arguments* args,
                  weatherDF* wdf_ptr,
                  bool& activeCrown,
                  int perimeterCells)
{
    if (args->verbose)
    {
        std::cout << "ROS Threshold get_burned method" << std::endl;
        std::cout << "ROSThreshold: " << args->ROSThreshold << std::endl;
    }

    // Structures
    main_outs mainstruct, metrics;
    snd_outs sndstruct;
    fire_struc headstruct, backstruct, flankstruct;

    // Compute main angle and ROSs: forward, flanks and back
    int head_cell = selectHeadCell(wdf_ptr->waz);  // head cell for slope calculation
    if (head_cell <= 0)                       // solve boundaries case
    {
        head_cell = this->realId;  // as it is used only for slope calculation, if
                                   // it is a boundary cell, it uses the same
                                   // cell, so it uses a no slope scenario
    }
    // Calculate parameters
    if (args->Simulator == "K")
    {
        calculate_k(&(df[this->id]),
                    &(df[head_cell - 1]),
                    perimeterCells,
                    coef,
                    args,
                    &mainstruct,
                    &sndstruct,
                    &headstruct,
                    &flankstruct,
                    &backstruct,
                    activeCrown,
                    wdf_ptr);
    }
    else if (args->Simulator == "S")
    {
        calculate_s(&(df[this->id]),
                    coef,
                    args,
                    &mainstruct,
                    &sndstruct,
                    &headstruct,
                    &flankstruct,
                    &backstruct,
                    activeCrown,
                    wdf_ptr);
    }

    else if (args->Simulator == "C")
    {
        calculate_fbp(&df[this->id], coef, &mainstruct, &sndstruct, &headstruct, &flankstruct, &backstruct, wdf_ptr);
    }
    else if (args->Simulator == "P")
    {
        calculate_s(&(df[this->id]),
                    coef,
                    args,
                    &mainstruct,
                    &sndstruct,
                    &headstruct,
                    &flankstruct,
                    &backstruct,
                    activeCrown,
                    wdf_ptr);
    }

    if (args->verbose)
    {
        std::cout << "\nMain Angle :" << wdf_ptr->waz << std::endl;
        std::cout << "Front ROS Value :" << headstruct.ros * args->HFactor << std::endl;
        std::cout << "Flanks ROS Value :" << flankstruct.ros * args->FFactor << std::endl;
        std::cout << "Rear ROS Value :" << backstruct.ros * args->BFactor << std::endl;
    }

    // Check a threshold for the ROS
    if (headstruct.ros * args->HFactor > args->ROSThreshold)
    {
        this->status = 1;
        this->fireStarts = period;
        this->fireStartsSeason = season;
        this->burntP = period;
        return true;
    }
    // Not burned
    return false;
}

/* Old functions
        Returns            void

        Inputs:
        AdjacentCells      dictionary{string:[array integers]}
*/
// void Cells::set_Adj(std::unordered_map<std::string, int> & adjacentCells) {
// // WORKING CHECK OK
//     // TODO: in python, these are pointers, maybe make these pointers too :P
//     this->adjacents = adjacentCells;
// }

/**
 * @brief Sets a cell's fire status (0: Available, 1: Burning, 2: Burnt, 3:
 * Firebreak, 4: Non Fuel).
 * @param status_int Code for new status.
 */
void
Cells::setStatus(int status_int)
{
    this->status = status_int;
}

/**
 * @brief Retrieve the cell's fire status.
 *
 * @return The cell's fire status as a descriptive string.
 */
std::string
Cells::getStatus()
{
    // Return cell's status
    return this->StatusD[this->status];
}

/**
 * @brief Ignites a cell.
 *
 * Sets the following cell's attributes to represent ignition: status,
 * fireStarts, fireStartsSeason, burnt.
 *
 * @param period Current simulation period or timestep.
 * @param df_ptr Array containing cell-specific environmental and fuel data.
 * @param coef Pointer to a structure containing fuel coefficients used in ROS
 * calculations.
 * @param year Current simulation year
 * @param ignitionPoints Vector with ignition point.
 * @param args Pointer to a structure containing global simulation arguments
 * and configurations. The ROS threshold should be stored here with the key
 * "ROSThreshold".
 * @param wdf_ptr Pointer to the weather data structure containing wind speed,
 * direction, and other weather variables.
 * @param activeCrown A boolean reference indicating whether crown fire
 * activity is ongoing.
 * @param perimeterCells size of a cell.
 *
 *
 * @return True if ignition happens, False if not.
 */
bool
Cells::ignition(int period,
                int year,
                std::vector<int>& ignitionPoints,
                inputs* df_ptr,
                fuel_coefs* coef,
                arguments* args,
                weatherDF* wdf_ptr,
                bool& activeCrown,
                int perimeterCells)
{

    // If we have ignition points, update
    if (!ignitionPoints.empty())
    {
        this->status = 1;
        this->fireStarts = period;
        this->fireStartsSeason = year;
        this->burntP = period;

        // An ignition has happened
        return true;
    }
    else
    {
        // Ignites if implied head ros andfire intensity are high enough
        main_outs mainstruct;
        snd_outs sndstruct;
        fire_struc headstruct, backstruct, flankstruct;

        // printf("\nWeather inside ignition:\n");
        // std::cout << "waz: " << wdf_ptr->waz << "  ffmc: " <<    wdf_ptr->ffmc
        // << "  bui: " <<   wdf_ptr->bui << std::endl;

        // Populate inputs
        int head_cell = selectHeadCell(wdf_ptr->waz);  // head cell for slope calculation
        if (head_cell <= 0)                       // solve boundaries case
        {
            head_cell = this->realId;  // as it is used only for slope calculation, if
                                       // it is a boundary cell, it uses the same cell,
                                       // so it uses a no slope scenario
        }
        // Calculate parameters
        if (args->Simulator == "K")
        {
            calculate_k(&df_ptr[this->realId - 1],
                        &df_ptr[head_cell - 1],
                        perimeterCells,
                        coef,
                        args,
                        &mainstruct,
                        &sndstruct,
                        &headstruct,
                        &flankstruct,
                        &backstruct,
                        activeCrown,
                        wdf_ptr);
        }
        else if (args->Simulator == "S")
        {
            calculate_s(&df_ptr[this->realId - 1],
                        coef,
                        args,
                        &mainstruct,
                        &sndstruct,
                        &headstruct,
                        &flankstruct,
                        &backstruct,
                        activeCrown,
                        wdf_ptr);
        }
        else if (args->Simulator == "C")
        {
            calculate_fbp(&df_ptr[this->realId - 1],
                          coef,
                          &mainstruct,
                          &sndstruct,
                          &headstruct,
                          &flankstruct,
                          &backstruct,
                          wdf_ptr);
        }
        else if (args->Simulator == "P")
        {
            calculate_s(&df_ptr[this->realId - 1],
                        coef,
                        args,
                        &mainstruct,
                        &sndstruct,
                        &headstruct,
                        &flankstruct,
                        &backstruct,
                        activeCrown,
                        wdf_ptr);
        }
        if (args->verbose)
        {
            std::cout << "\nIn ignition function" << std::endl;
            std::cout << "Main Angle: " << wdf_ptr->waz << std::endl;
            std::cout << "Front ROS Value: " << headstruct.ros * args->HFactor << std::endl;
            std::cout << "Flanks ROS Value: " << flankstruct.ros * args->FFactor << std::endl;
            std::cout << "Rear ROS Value: " << backstruct.ros * args->BFactor << std::endl;
        }

        // Check a threshold for the ROS
        if (headstruct.ros * args->HFactor > args->ROSThreshold)
        {
            if (args->verbose)
            {
                std::cout << "Head (ROS, FI) values of: (" << headstruct.ros * args->HFactor << ", " << headstruct.fi
                          << ") are enough for ignition" << std::endl;
            }

            this->status = 1;
            this->fireStarts = period;
            this->fireStartsSeason = year;
            this->burntP = period;

            return true;
        }
        return false;
    }
}

/*
        Returns      void
        Inputs
        ID           int
        period       int
*/
void
Cells::firebreak(int id, int period)
{
    // TODO: unused param
    this->status = 3;
    this->firebreakStarts = period;
}

/*
        Returns      void
*/
void
Cells::print_info()
{
    std::cout << "Cell Information" << std::endl;
    std::cout << "ID = " << this->id << std::endl;
    std::cout << "In Forest ID = " << this->realId << std::endl;
    std::cout << "Status = " << this->StatusD[this->status] << std::endl;
    std::cout << "Coordinates: ";
    std::cout << this->coord[0] << " " << this->coord[1] << std::endl;

    std::cout << "Area = " << this->area << std::endl;
    std::cout << "FTypes = " << this->FTypeD[this->fType] << std::endl;
    std::cout << "AdjacentCells:";
    // for (auto & nb : this->adjacents){
    //	std::cout << " " << nb.first << ":" << nb.second;
    // }
    std::cout << std::endl;

    printf("Angle Dict: ");
    for (auto& nb : this->angleDict)
    {
        std::cout << " " << nb.first << " : " << nb.second;
    }
    std::cout << std::endl;

    printf("Ros Angle Dict: ");
    for (auto& nb : this->ROSAngleDir)
    {
        std::cout << " " << nb.first << " : " << nb.second;
    }
    std::cout << std::endl;

    printf("fireProgress Dict: ");
    for (auto& nb : this->fireProgress)
    {
        std::cout << " " << nb.first << " : " << nb.second;
    }
    std::cout << std::endl;

    printf("distToCenter Dict: ");
    for (auto& nb : this->distToCenter)
    {
        std::cout << " " << nb.first << " : " << nb.second;
    }
    std::cout << std::endl;
}
