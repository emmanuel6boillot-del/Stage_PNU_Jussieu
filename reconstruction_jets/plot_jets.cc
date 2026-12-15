#include "fastjet/ClusterSequence.hh"
#include "fastjet/PseudoJet.hh"
#include "fastjet/ClusterSequenceArea.hh"
#include "fastjet/contrib/ValenciaPlugin.hh"

#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>
#include <cmath>
#include <algorithm>
#include <array>
#include <cstdint>
#include <limits>

#define STB_IMAGE_WRITE_IMPLEMENTATION
#include "stb_image_write.h"

using namespace std;
using namespace fastjet;
using namespace fastjet::contrib;

// ------------------------------------------------------------
// Image settings
// ------------------------------------------------------------

const int WIDTH  = 1200;
const int HEIGHT = 900;

const int LEFT   = 110;
const int RIGHT  = 40;
const int TOP    = 100;
const int BOTTOM = 100;

const int PLOT_WIDTH  = WIDTH - LEFT - RIGHT;
const int PLOT_HEIGHT = HEIGHT - TOP - BOTTOM;

// RGB image buffer
vector<unsigned char> pixels(WIDTH * HEIGHT * 3, 255);

// ------------------------------------------------------------
// Pixel drawing
// ------------------------------------------------------------

void set_pixel(int x, int y,
               unsigned char r,
               unsigned char g,
               unsigned char b)
{
    if (x < 0 || x >= WIDTH || y < 0 || y >= HEIGHT)
        return;

    int index = 3 * (y * WIDTH + x);

    pixels[index]     = r;
    pixels[index + 1] = g;
    pixels[index + 2] = b;
}

void draw_line(int x0, int y0, int x1, int y1,
               unsigned char r,
               unsigned char g,
               unsigned char b)
{
    int dx = abs(x1 - x0);
    int dy = abs(y1 - y0);

    int sx = (x0 < x1) ? 1 : -1;
    int sy = (y0 < y1) ? 1 : -1;

    int err = dx - dy;

    while (true) {
        set_pixel(x0, y0, r, g, b);

        if (x0 == x1 && y0 == y1)
            break;

        int e2 = 2 * err;

        if (e2 > -dy) {
            err -= dy;
            x0 += sx;
        }

        if (e2 < dx) {
            err += dx;
            y0 += sy;
        }
    }
}

void draw_circle(int cx, int cy, int radius,
                 unsigned char r,
                 unsigned char g,
                 unsigned char b)
{
    for (int dy = -radius; dy <= radius; ++dy) {
        for (int dx = -radius; dx <= radius; ++dx) {
            if (dx * dx + dy * dy <= radius * radius)
                set_pixel(cx + dx, cy + dy, r, g, b);
        }
    }
}

// ------------------------------------------------------------
// Small 5x7 bitmap font
// Supports the characters used in the plot labels.
// ------------------------------------------------------------

array<unsigned char, 7> glyph(char c)
{
    switch (c) {
        case 'A': return {14,17,17,31,17,17,17};
        case 'C': return {14,17,16,16,16,17,14};
        case 'D': return {30,17,17,17,17,17,30};
        case 'E': return {31,16,16,30,16,16,31};
        case 'H': return {17,17,17,31,17,17,17};
        case 'I': return {31,4,4,4,4,4,31};
        case 'J': return {7,2,2,2,18,18,12};
        case 'N': return {17,25,25,21,19,19,17};
        case 'O': return {14,17,17,17,17,17,14};
        case 'P': return {30,17,17,30,16,16,16};
        case 'R': return {30,17,17,30,20,18,17};
        case 'S': return {15,16,16,14,1,1,30};
        case 'T': return {31,4,4,4,4,4,4};
        case 'U': return {17,17,17,17,17,17,14};

        case '0': return {14,17,19,21,25,17,14};
        case '1': return {4,12,4,4,4,4,14};
        case '2': return {14,17,1,2,4,8,31};
        case '3': return {30,1,1,14,1,1,30};
        case '4': return {2,6,10,18,31,2,2};
        case '5': return {31,16,16,30,1,1,30};
        case '6': return {14,16,16,30,17,17,14};
        case '7': return {31,1,2,4,8,8,8};
        case '8': return {14,17,17,14,17,17,14};
        case '9': return {14,17,17,15,1,1,14};

        case '-': return {0,0,0,31,0,0,0};
        case '(': return {2,4,8,8,8,4,2};
        case ')': return {8,4,2,2,2,4,8};
        case '.': return {0,0,0,0,0,12,12};
        case ' ': return {0,0,0,0,0,0,0};

        default:  return {0,0,0,0,0,0,0};
    }
}

void draw_text(int x, int y, const string& text,
               int scale = 2)
{
    int cursor = x;

    for (char c : text) {
        auto rows = glyph(c);

        for (int row = 0; row < 7; ++row) {
            for (int col = 0; col < 5; ++col) {

                if (rows[row] & (1 << (4 - col))) {

                    for (int sy = 0; sy < scale; ++sy) {
                        for (int sx = 0; sx < scale; ++sx) {
                            set_pixel(
                                cursor + col * scale + sx,
                                y + row * scale + sy,
                                0, 0, 0
                            );
                        }
                    }
                }
            }
        }

        cursor += 6 * scale;
    }
}

// ------------------------------------------------------------
// Coordinate transformations
// ------------------------------------------------------------

int eta_to_x(double eta, double eta_min, double eta_max)
{
    double fraction = (eta - eta_min) / (eta_max - eta_min);

    return LEFT + static_cast<int>(fraction * PLOT_WIDTH);
}

int phi_to_y(double phi)
{
    const double PI = acos(-1.0);

    double fraction = (phi + PI) / (2.0 * PI);

    return TOP + PLOT_HEIGHT
           - static_cast<int>(fraction * PLOT_HEIGHT);
}

// ------------------------------------------------------------
// Colour generation: different colour for each jet
// ------------------------------------------------------------

array<unsigned char, 3> jet_colour(unsigned int jet_index)
{
    // A set of visually distinct colours
    static const array<array<unsigned char, 3>, 10> colours = {{
        {{220,  30,  30}},
        {{ 30,  90, 220}},
        {{ 20, 150,  60}},
        {{180,  50, 190}},
        {{230, 130,  20}},
        {{  0, 160, 170}},
        {{150, 100,  30}},
        {{230,  60, 130}},
        {{ 70,  70,  70}},
        {{120, 160,  20}}
    }};

    return colours[jet_index % colours.size()];
}

// ------------------------------------------------------------
// Draw the plot frame, grid and labels
// ------------------------------------------------------------

void draw_axes(double eta_min, double eta_max)
{
    const double PI = acos(-1.0);

    // Grid lines
    for (int i = 0; i <= 10; ++i) {
        int x = LEFT + i * PLOT_WIDTH / 10;

        draw_line(x, TOP, x, TOP + PLOT_HEIGHT,
                  225, 225, 225);
    }

    for (int i = 0; i <= 8; ++i) {
        int y = TOP + i * PLOT_HEIGHT / 8;

        draw_line(LEFT, y, LEFT + PLOT_WIDTH, y,
                  225, 225, 225);
    }

    // Plot border
    draw_line(LEFT, TOP, LEFT + PLOT_WIDTH, TOP, 0, 0, 0);
    draw_line(LEFT, TOP + PLOT_HEIGHT,
              LEFT + PLOT_WIDTH, TOP + PLOT_HEIGHT, 0, 0, 0);

    draw_line(LEFT, TOP, LEFT, TOP + PLOT_HEIGHT, 0, 0, 0);
    draw_line(LEFT + PLOT_WIDTH, TOP,
              LEFT + PLOT_WIDTH, TOP + PLOT_HEIGHT, 0, 0, 0);

    // Tick marks on both axes
    for (int i = 0; i <= 10; ++i) {
        int x = LEFT + i * PLOT_WIDTH / 10;

        draw_line(x, TOP + PLOT_HEIGHT,
                  x, TOP + PLOT_HEIGHT + 8, 0, 0, 0);
    }

    for (int i = 0; i <= 8; ++i) {
        int y = TOP + i * PLOT_HEIGHT / 8;

        draw_line(LEFT - 8, y, LEFT, y, 0, 0, 0);
    }

    // Title and axis labels
    draw_text(LEFT, 25, "JET CONSTITUENTS", 3);
    draw_text(LEFT + PLOT_WIDTH / 2 - 20, HEIGHT - 45, "THETA", 2);
    draw_text(15, TOP + 10, "PHI (RAD)", 1);

    // Numeric phi tick labels: -3, -2, -1, 0, 1, 2, 3
    for (int i = 0; i <= 6; ++i) {
        double phi = -3.0 + i;
        int y = phi_to_y(phi);

        draw_text(LEFT - 45, y - 7,
                  to_string(static_cast<int>(phi)), 1);
    }

    // Small indication of the eta range
    draw_text(LEFT, HEIGHT - 20,
              to_string(static_cast<int>(eta_min)), 1);

    draw_text(LEFT + PLOT_WIDTH - 35, HEIGHT - 20,
              to_string(static_cast<int>(eta_max)), 1);
}

// ------------------------------------------------------------
// Main
// ------------------------------------------------------------

int main(int argc, char* argv[])
{
    if (argc != 2) {
        cerr << "Usage: " << argv[0] << " input_file.txt" << endl;
        return 1;
    }

    string input_filename = argv[1];

    // --------------------------------------------------------
    // 1. Read input four-vectors
    // --------------------------------------------------------

    vector<PseudoJet> particles;

    ifstream input_file(input_filename);

    if (!input_file.is_open()) {
        cerr << "Cannot open input file: "
             << input_filename << endl;
        return 1;
    }

    string line;

    while (getline(input_file, line)) {

        if (line.empty())
            continue;

        stringstream ss(line);
        string part;
        vector<double> values;

        try {
            while (getline(ss, part, ',')) {
                values.push_back(stod(part));
            }
        }
        catch (...) {
            cerr << "Skipping invalid line: " << line << endl;
            continue;
        }

        if (values.size() != 4) {
            cerr << "Skipping invalid four-vector: "
                 << line << endl;
            continue;
        }

        // Input format: E, px, py, pz
        // FastJet format: px, py, pz, E

        particles.emplace_back(
            values[1],
            values[2],
            values[3],
            values[0]
        );
    }

    input_file.close();

    cout << "Read " << particles.size()
         << " input particles." << endl;

    if (particles.empty()) {
        cerr << "No valid particles found." << endl;
        return 1;
    }

    // --------------------------------------------------------
    // 2. Perform FastJet clustering
    // --------------------------------------------------------

    JetDefinition jet_def(ee_genkt_algorithm, 0.3,-1.0f);
    
    // Définition des paramètres : R, beta, gamma
    // double R = 0.7;
    // double beta = 1.0;
    //double gamma = 1.0;
    //ValenciaPlugin * plugin = new ValenciaPlugin(R, beta, gamma);

    //JetDefinition jet_def(plugin); 
    


    // 2. Configurer les ghosts (rapidité max et aire par ghost) si trop faible tendance à décaller le jets vers des phi splus grands
    double ghost_maxrap = 0.5; // Doit couvrir la rapidité de vos particules + R
    int repeat = 1;           // Valeur par défaut
    double ghost_area = 0.0001; // Votre valeur personnalisée (défaut : 0.01)

    GhostedAreaSpec area_spec(ghost_maxrap, repeat, ghost_area);

    // 3. Créer la définition d'aire (active_area ou active_area_explicit_ghosts)
    AreaDefinition area_def(active_area_explicit_ghosts, area_spec);

    // 4. Exécuter le clustering avec ajout automatique des ghosts
    ClusterSequenceArea clust_seq(particles, jet_def, area_def);
    double ptmin = 10^(-5);
    vector<PseudoJet> jets = sorted_by_pt(clust_seq.inclusive_jets(ptmin));

    // Accéder à l'aire d'un jet
    for (const auto& jet : jets) {
        cout << "pT: " << jet.pt() << " | Aire: " << jet.area() << endl;
    }


    cout << "Found " << jets.size() << " jets." << endl;

    // --------------------------------------------------------
    // 3. Collect constituent coordinates
    // --------------------------------------------------------

    struct Point {
        double theta;
        double phi;
    };

    vector<vector<Point>> jet_points;

    double theta_min = numeric_limits<double>::max();
    double theta_max = numeric_limits<double>::lowest();

    for (unsigned int i = 0; i < jets.size(); ++i) {

        vector<PseudoJet> constituents = jets[i].constituents();

        vector<Point> points;

        cout << "Jet " << i
             << " : pt = " << jets[i].perp()
             << ", constituents = " << constituents.size()
             << endl;

        for (const auto& particle : constituents) {

            double theta = 2*atan(exp(particle.eta()));
            double phi = particle.phi_std();

            if (!isfinite(theta) || !isfinite(phi))
                continue;

            points.push_back({theta, phi});

            theta_min = min(theta_min, theta);
            theta_max = max(theta_max, theta);
        }

        jet_points.push_back(points);
    }

    // Handle the case where no valid constituent coordinates exist
    if (theta_min == numeric_limits<double>::max()) {
        theta_min = -5.0;
        theta_max = 5.0;
    }

    // Add a margin around the theta range
    if (theta_max - theta_min < 0.1) {
        theta_min -= 0.5;
        theta_max += 0.5;
    }
    else {
        double margin = 0.05 * (theta_max - theta_min);
        theta_min -= margin;
        theta_max += margin;
    }

    // --------------------------------------------------------
    // 4. Draw axes and constituents
    // --------------------------------------------------------

    draw_axes(theta_min, theta_max);

    for (unsigned int i = 0; i < jet_points.size(); ++i) {

        auto colour = jet_colour(i);

        for (const auto& point : jet_points[i]) {
            double recadrage = 0.6;

            // int x = eta_to_x(point.theta, theta_min, theta_max);
            int x = eta_to_x(point.theta,theta_min-recadrage,theta_max+recadrage);
            int y = phi_to_y(point.phi);

            draw_circle(
                x, y, 0.1,
                colour[0],
                colour[1],
                colour[2]
            );
        }
    }

    // --------------------------------------------------------
    // 5. Save PNG image
    // --------------------------------------------------------

    const char* output_filename = "jets_theta_phi.png";

    int success = stbi_write_png(
        output_filename,
        WIDTH,
        HEIGHT,
        3,
        pixels.data(),
        WIDTH * 3
    );

    if (!success) {
        cerr << "Could not write PNG image." << endl;
        return 1;
    }

    cout << "Plot saved as " << output_filename << endl;

    return 0;
}

// On peut changer beaucoup de paramètres : 
// - le rayon des jets = 0.3 , 
// - ghost_area = 0.005, (en théorie plus c'est petit mieux c'est)
// - ghost_maxrap = 0.4, (> rayon des jets + la rapidité)
// - rayon d'affichage = 1 (4 c'est bien pour avoir un gros affichage, mais pour être précis vaut mieux prendre 0.1)
// - recadrage = 0.8 pour les Zee

// Si prompt IA : permettre de paramétré dans la consoles quittent à laisser des valeurs par défauts, faire un affichage vectorielle, avec des abscisses autres que de vieux arrondies, demander les bonnes valeurs pour r, area, maxrap, ds notre cas (Zee et jets).
