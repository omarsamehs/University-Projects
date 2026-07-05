#define GL_SILENCE_DEPRECATION
#include <GLUT/glut.h>
#include <iostream>
#include <fstream>
#include <vector>
#include <string>

int main() {
    const int ROWS = 10;
    const int COLS = 10;

    std::string filename;
    std::cout << "Enter input filename (e.g. image.txt): ";
    std::cin >> filename;

    std::ifstream in(filename);
    if (!in) {
        std::cerr << "ERROR: Cannot open file '" << filename << "'\n";
        return 1;
    }

    // 1) Read 10x10 binary image
    std::vector<std::vector<int>> img(ROWS, std::vector<int>(COLS, 0));
    for (int i = 0; i < ROWS; ++i) {
        for (int j = 0; j < COLS; ++j) {
            if (!(in >> img[i][j])) {
                std::cerr << "ERROR: Not enough data in file.\n";
                return 1;
            }
            if (img[i][j] != 0 && img[i][j] != 1) {
                std::cerr << "ERROR: File must contain only 0s and 1s.\n";
                return 1;
            }
        }
    }

    // 2) Prepare ASCII canvas for contour: (2*ROWS-1) x (2*COLS-1)
    int outRows = 2 * ROWS - 1;
    int outCols = 2 * COLS - 1;
    std::vector<std::string> canvas(outRows, std::string(outCols, '0'));



    // 3) Marching Squares: process each cell
    for (int i = 0; i < ROWS - 1; ++i) {
        for (int j = 0; j < COLS - 1; ++j) {
            int tl = img[i][j];
            int tr = img[i][j + 1];
            int bl = img[i + 1][j];
            int br = img[i + 1][j + 1];

            bool top    = (tl != tr);  // crossing on top edge?
            bool bottom = (bl != br);  // crossing on bottom edge?
            bool left   = (tl != bl);  // crossing on left edge?
            bool right  = (tr != br);  // crossing on right edge?

            if (!top && !bottom && !left && !right) {
                continue; // no contour in this cell
            }

            // Map edges to positions in the output (1 = contour, 0 = background)
            if (top) {
                int r = 2 * i;
                int c = 2 * j + 1;
                canvas[r][c] = '1';
            }
            if (bottom) {
                int r = 2 * i + 2;
                int c = 2 * j + 1;
                canvas[r][c] = '1';
            }
            if (left) {
                int r = 2 * i + 1;
                int c = 2 * j;
                canvas[r][c] = '1';
            }
            if (right) {
                int r = 2 * i + 1;
                int c = 2 * j + 2;
                canvas[r][c] = '1';
            }


            // If more than one edge, mark cell center
            // If more than one edge, also mark the cell center as contour
            int edges = (top ? 1 : 0) + (bottom ? 1 : 0) +
                        (left ? 1 : 0) + (right ? 1 : 0);
            if (edges >= 2) {
                int r = 2 * i + 1;
                int c = 2 * j + 1;
                canvas[r][c] = '1';
            }

        }
    }

    // 4) Print resulting contour
    std::cout << "\nResulting contour (0/1 binary image):\n\n";
    for (int r = 0; r < outRows; ++r) {
        std::cout << canvas[r] << '\n';
    }

    return 0;
}

