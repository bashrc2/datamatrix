/*********************************************************************
 * Software License Agreement (GPLv3)
 *
 *  Unit tests
 *  Copyright (c) 2025-2026, Bob Mottram
 *  bob@libreserver.org
 *
 *  This program is free software: you can redistribute it and/or modify
 *  it under the terms of the GNU General Public License as published by
 *  the Free Software Foundation, either version 3 of the License, or
 *  (at your option) any later version.
 *
 *  This program is distributed in the hope that it will be useful,
 *  but WITHOUT ANY WARRANTY; without even the implied warranty of
 *  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 *  GNU General Public License for more details.
 *
 *  You should have received a copy of the GNU General Public License
 *  along with this program.  If not, see <https://www.gnu.org/licenses/>.
 *
 *********************************************************************/


#include "datamatrix.h"

int tests_run = 0;

/* All other unit test frameworks are bloat!
   Two-liner originally by Jera Design https://jera.com/techinfo/jtns/jtn002 */
#define mu_assert(message, test) do { if (!(test)) return message; } while (0)
#define mu_run_test(test) do { char *message = test(); tests_run++;     \
        if (message) return message; } while (0)

static char * test_rotate()
{
    printf("test_rotate\n");
    struct grid_2d grid;
    int grid_x, grid_y;
    unsigned char occupancy1[] = {
        1, 0, 1, 0, 1, 0, 1, 0, 1, 0,
        1, 0, 0, 0, 0, 1, 0, 1, 0, 1,
        1, 0, 1, 0, 0, 1, 0, 1, 1, 0,
        1, 1, 0, 0, 1, 0, 0, 1, 0, 1,
        1, 1, 0, 0, 0, 1, 0, 0, 0, 0,
        1, 0, 1, 1, 0, 0, 0, 1, 1, 1,
        1, 0, 0, 1, 1, 0, 0, 0, 0, 0,
        1, 0, 1, 1, 0, 1, 1, 0, 0, 1,
        1, 0, 1, 0, 0, 0, 1, 0, 0, 0,
        1, 1, 1, 1, 1, 1, 1, 1, 1, 1
    };

    unsigned char expected[] = {
        1, 0, 1, 0, 1, 0, 1, 0, 1, 0,
        1, 0, 0, 0, 1, 0, 0, 1, 0, 1,
        1, 0, 0, 0, 1, 0, 1, 1, 1, 0,
        1, 1, 1, 0, 0, 0, 0, 0, 0, 1,
        1, 0, 1, 0, 0, 1, 0, 1, 1, 0,
        1, 0, 0, 1, 0, 0, 1, 0, 0, 1,
        1, 0, 1, 1, 1, 0, 0, 0, 0, 0,
        1, 1, 1, 0, 1, 0, 0, 1, 0, 1,
        1, 0, 0, 0, 0, 1, 1, 0, 0, 0,
        1, 1, 1, 1, 1, 1, 1, 1, 1, 1
    };

    int dimension_x = 10;
    int dimension_y = 10;
    create_grid_from_test_pattern(dimension_x, dimension_y, &grid, occupancy1);

    printf("Not rotated:\n");
    show_grid(&grid);

    rotate_square_grid(&grid);
    printf("Rotated:\n");
    show_grid(&grid);

    for (grid_y = 0; grid_y < dimension_y; grid_y++) {
        for (grid_x = 0; grid_x < dimension_x; grid_x++) {
            if (grid.occupancy[grid_x][grid_y] != expected[grid_y*dimension_x + grid_x]) {
                printf("Not rotated at %d,%d\n", grid_x, grid_y);
            }
            mu_assert("test_rotate incorrect rotation",
                      grid.occupancy[grid_x][grid_y] == expected[grid_y*dimension_x + grid_x]);
        }
    }

    free_grid(&grid);
    return 0;
}

static char * test_decode()
{
    printf("test_decode\n");
    bool human_readable = true;
    int dimension_x, dimension_y;
    struct grid_2d grid, grid2;
    char gs1_url[MAX_DECODE_LENGTH];
    gs1_url[0] = 0;

    char * decode_result =
        (char*)safemalloc((size_t)MAX_DECODE_LENGTH * sizeof(char));
    mu_assert("test_decode decode_result is null",
              decode_result != nullptr);

    unsigned char occupancy1[] = {
        1, 0, 1, 0, 1, 0, 1, 0, 1, 0,
        1, 0, 0, 0, 0, 1, 0, 1, 0, 1,
        1, 0, 1, 0, 0, 1, 0, 1, 1, 0,
        1, 1, 0, 0, 1, 0, 0, 1, 0, 1,
        1, 1, 0, 0, 0, 1, 0, 0, 0, 0,
        1, 0, 1, 1, 0, 0, 0, 1, 1, 1,
        1, 0, 0, 1, 1, 0, 0, 0, 0, 0,
        1, 0, 1, 1, 0, 1, 1, 0, 0, 1,
        1, 0, 1, 0, 0, 0, 1, 0, 0, 0,
        1, 1, 1, 1, 1, 1, 1, 1, 1, 1
    };
    dimension_x = 10;
    dimension_y = 10;
    create_grid_from_test_pattern(dimension_x, dimension_y, &grid, occupancy1);
    show_grid(&grid);
    datamatrix_decode(&grid, 1, &gs1_url[0], decode_result, human_readable);
    mu_assert("test_decode did not decode 1", (int)strlen(decode_result) > 0);
    mu_assert("test_decode bad decode 1", strcmp(decode_result, "123") == 0);

    free_grid(&grid);

    unsigned char occupancy2[] = {
        1, 0, 1, 0, 1, 0, 1, 0, 1, 0, 1, 0,
        1, 0, 1, 1, 0, 0, 1, 1, 0, 0, 1, 1,
        1, 1, 0, 0, 1, 0, 1, 0, 1, 0, 1, 0,
        1, 1, 1, 0, 0, 0, 0, 0, 0, 1, 0, 1,
        1, 0, 0, 1, 0, 0, 1, 1, 0, 0, 1, 0,
        1, 1, 0, 0, 0, 1, 1, 0, 1, 0, 0, 1,
        1, 0, 0, 1, 0, 1, 1, 0, 0, 1, 0, 0,
        1, 1, 0, 0, 1, 1, 0, 0, 1, 1, 0, 1,
        1, 0, 1, 0, 1, 1, 0, 0, 1, 1, 1, 0,
        1, 0, 1, 0, 1, 0, 1, 1, 0, 1, 0, 1,
        1, 1, 1, 0, 0, 1, 1, 1, 1, 0, 1, 0,
        1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1
    };
    dimension_x = 12;
    dimension_y = 12;

    /*
     * Expected translation table
     02 01 02 03 02 06 01 05 01 08 07 02 07 04 07 07 03 01 03 03
     02 02 02 04 02 07 06 01 06 03 06 06 07 05 07 08 03 02 03 04
     03 06 02 05 02 08 06 02 06 04 06 07 08 01 08 03 08 06 03 05
     03 07 05 01 05 03 05 06 06 05 06 08 08 02 08 04 08 07 04 01
     03 08 05 02 05 04 05 07 09 01 09 03 09 06 08 05 08 08 04 02
     04 03 04 06 05 05 05 08 09 02 09 04 09 07 12 01 12 03 12 06
     04 04 04 07 10 01 10 03 10 06 09 05 09 08 12 02 12 04 12 07
     04 05 04 08 10 02 10 04 10 07 11 01 11 03 11 06 12 05 12 08
     01 01 01 03 01 06 10 05 10 08 11 02 11 04 11 07 00 00 00 00
     01 02 01 04 01 07 07 01 07 03 07 06 11 05 11 08 00 00 00 00

     * Current translation table
     02 01 02 03 02 06 01 05 01 08 05 02 05 04 05 07 00 00 00 00
     02 02 02 04 02 07 04 01 04 03 04 06 05 05 05 08 00 00 00 00
     00 00 02 05 02 08 04 02 04 04 04 07 06 01 06 03 06 06 00 00
     00 00 03 01 03 03 03 06 04 05 04 08 06 02 06 04 06 07 00 00
     00 00 03 02 03 04 03 07 07 01 07 03 07 06 06 05 06 08 00 00
     00 00 00 00 03 05 03 08 07 02 07 04 07 07 10 01 10 03 10 06
     00 00 00 00 08 01 08 03 08 06 07 05 07 08 10 02 10 04 10 07
     00 00 00 00 08 02 08 04 08 07 09 01 09 03 09 06 10 05 10 08
     01 01 01 03 01 06 08 05 08 08 09 02 09 04 09 07 00 00 00 00
     01 02 01 04 01 07 05 01 05 03 05 06 09 05 09 08 00 00 00 00

     * Expected codeword pattern

     XX     XX    XX    XX    XX    XX
     XX
     XX  01 01 02 02 02 03 03 03 00 00  XX
     XX  01 01 01 04 04 03 03 03 00 00
     XX  01 01 01 04 04 04 09 09 00 00  XX
     XX  00 05 05 04 04 04 09 09 09 06
     XX  00 05 05 05 08 08 09 09 09 06  XX
     XX  06 05 05 05 08 08 08 0a 0a 06
     XX  06 06 07 07 08 08 08 0a 0a 0a  XX
     XX  06 06 07 07 07 0b 0b 0a 0a 0a
     XX  02 02 07 07 07 0b 0b 0b 00 00  XX
     XX  02 02 02 03 03 0b 0b 0b 00 00
     XX
     XXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXX
    */

    create_grid_from_test_pattern(dimension_x, dimension_y, &grid2, occupancy2);
    show_grid(&grid2);
    datamatrix_decode(&grid2, 1, &gs1_url[0], decode_result, human_readable);
    mu_assert("test_decode did not decode 2", (int)strlen(decode_result) > 0);
    mu_assert("test_decode bad decode 2", strcmp(decode_result, "Test") == 0);

    free(decode_result);
    free_grid(&grid2);
    return 0;
}

static char * test_gs1_decode()
{
    printf("test_gs1_decode\n");
    bool human_readable = true;
    int dimension_x, dimension_y;
    struct grid_2d grid, grid2;
    char gs1_url[MAX_DECODE_LENGTH];
    gs1_url[0] = 0;

    char * decode_result =
        (char*)safemalloc((size_t)MAX_DECODE_LENGTH * sizeof(char));
    mu_assert("test_gs1_decode decode_result is null", decode_result != nullptr);

    /* example from GS1 General Specifications */
    unsigned char occupancy1[] = {
        1,0,1,0,1,0,1,0,1,0,1,0,1,0,1,0,1,0,1,0,
        1,1,0,0,1,0,0,0,1,1,0,1,0,0,0,0,0,1,1,1,
        1,0,0,0,1,1,0,0,0,1,0,0,0,1,0,1,0,1,0,0,
        1,0,1,1,0,1,1,1,0,0,0,1,0,0,0,0,0,0,0,1,
        1,1,1,1,0,0,1,0,0,1,0,1,0,1,1,1,1,0,1,0,
        1,0,0,1,0,1,0,1,1,0,0,0,0,1,0,1,0,0,0,1,
        1,0,0,1,0,1,0,0,1,0,1,0,0,0,0,1,1,1,0,0,
        1,0,0,1,0,0,0,0,0,0,1,1,1,0,0,1,0,0,0,1,
        1,1,0,0,0,1,0,0,1,1,0,1,0,1,1,1,0,1,0,0,
        1,1,0,1,1,1,1,1,0,1,0,0,0,0,1,0,0,1,0,1,
        1,0,0,1,1,0,1,0,0,1,0,1,0,1,0,1,1,0,0,0,
        1,0,1,0,0,0,0,0,0,0,1,0,0,0,1,1,1,0,1,1,
        1,0,1,1,0,0,1,1,0,1,0,0,0,1,1,0,1,1,0,0,
        1,1,0,1,1,1,0,0,0,0,1,0,1,1,0,0,1,1,1,1,
        1,1,1,1,1,1,1,0,0,0,0,0,0,0,0,0,0,1,1,0,
        1,1,0,1,0,0,0,1,0,1,0,0,1,1,1,0,1,0,0,1,
        1,1,0,0,0,1,0,1,0,0,0,0,0,1,1,1,0,1,1,0,
        1,1,0,1,1,1,1,1,1,1,0,1,0,1,0,1,1,1,0,1,
        1,0,0,0,1,0,1,1,1,0,0,1,0,1,0,0,1,0,1,0,
        1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,
    };
    dimension_x = 20;
    dimension_y = 20;
    create_grid_from_test_pattern(dimension_x, dimension_y, &grid, occupancy1);
    show_grid(&grid);
    datamatrix_decode(&grid, 1, &gs1_url[0], decode_result, human_readable);
    mu_assert("test_gs1_decode no decode 1", (int)strlen(decode_result) > 0);
    printf("%s\n", decode_result);
    mu_assert("test_gs1_decode incorrect GS1 result 1", strcmp(decode_result,
                  "STANDARD: GS1\nGTIN-13: 00068780000108\nCOUNTRY: GS1 US, Code 006\nGTIN CHECK DIGIT: PASS\nPACK DATE: 31 Dec 2030\nBATCH/LOT: ABC123") == 0);

    free_grid(&grid);

    /* try with gs1 digital link url */
    decode_result[0] = 0;
    decode_strcat(&gs1_url[0], "https://test.domain");
    create_grid_from_test_pattern(dimension_x, dimension_y, &grid2, occupancy1);
    show_grid(&grid2);
    datamatrix_decode(&grid2, 1, &gs1_url[0], decode_result, human_readable);
    mu_assert("test_gs1_decode no decode 2", (int)strlen(decode_result) > 0);
    printf("%s\n", decode_result);
    mu_assert("test_gs1_decode incorrect GS1 result 2", strcmp(decode_result,
                  "https://test.domain/01/00068780000108/13/301231/10/ABC123") == 0);

    free_grid(&grid2);

    free(decode_result);
    return 0;
}

static char * test_strcat()
{
    printf("test_strcat\n");
    char initial_string[32];
    strcpy(initial_string, "First string");
    mu_assert("test_strcat First string",
              strcmp(initial_string, "First string") == 0);
    decode_strcat(initial_string, " second string");
    mu_assert("test_strcat First string second string",
              strcmp(initial_string, "First string second string") == 0);
    decode_strcat_char(initial_string, ' ');
    decode_strcat_char(initial_string, 'a');
    decode_strcat_char(initial_string, 'b');
    decode_strcat_char(initial_string, 'c');
    mu_assert("test_strcat First string second string abc",
              strcmp(initial_string, "First string second string abc") == 0);
    return 0;
}

static char * test_condense()
{
    printf("test_condense\n");
    int dimension_x, dimension_y, grid_x, grid_y;
    int condensed_dimension_x, condensed_dimension_y;
    struct grid_2d grid;

    char * decode_result =
        (char*)safemalloc((size_t)MAX_DECODE_LENGTH * sizeof(char));
    mu_assert("test_condense decode_result is null", decode_result != nullptr);
    free(decode_result);

    unsigned char occupancy[] = {
        1,0,1,0,1,0,1,0,1,0,1,0,1,0,1,0,1,0,1,0,1,0,1,0,1,0,1,0,1,0,1,0,1,0,1,0,1,0,1,0,1,0,1,0,
        1,0,0,1,0,1,0,0,1,0,0,0,0,1,0,1,1,0,0,1,0,1,1,0,1,1,0,0,1,1,1,1,1,1,1,1,1,1,1,0,0,0,1,1,
        1,0,0,1,0,0,1,0,1,0,1,0,0,1,0,0,0,0,1,1,0,0,1,0,1,1,1,0,0,0,0,0,1,1,1,0,1,1,1,1,1,1,0,0,
        1,1,1,1,1,1,1,0,0,0,1,0,0,1,1,1,1,1,1,1,0,1,1,0,0,1,1,0,0,1,0,0,0,0,1,1,1,1,1,1,0,1,1,1,
        1,1,0,0,0,1,1,0,1,0,1,1,0,1,1,1,0,0,1,1,0,0,1,1,1,1,0,1,1,0,1,1,0,0,0,0,0,0,0,1,0,1,1,0,
        1,1,0,0,1,1,1,0,1,1,0,0,1,1,1,1,1,0,0,1,1,1,1,0,0,0,1,0,0,1,1,1,0,1,1,1,1,1,1,1,0,1,1,1,
        1,0,1,1,0,0,0,1,0,1,0,0,1,1,1,1,1,1,1,1,1,0,1,0,1,0,0,0,1,0,0,1,1,0,1,1,0,0,1,1,1,1,1,0,
        1,0,1,0,1,0,1,1,0,1,1,0,1,1,1,0,0,0,1,0,1,1,1,1,0,0,1,1,0,0,0,0,0,0,0,0,1,1,0,1,1,1,1,1,
        1,1,0,0,1,1,1,1,1,0,0,0,0,0,1,1,1,0,0,1,1,0,1,1,1,1,0,1,1,0,1,1,1,1,1,1,1,1,0,1,1,1,1,0,
        1,0,1,0,1,1,0,0,1,1,0,1,0,1,1,1,1,1,1,1,0,1,1,0,0,0,1,1,0,0,1,0,1,1,0,0,0,0,0,0,0,1,1,1,
        1,1,1,1,1,1,0,1,1,1,0,0,0,1,1,1,0,1,0,0,0,0,1,1,0,0,1,0,0,0,1,1,1,1,0,0,1,0,0,1,1,1,1,0,
        1,1,1,1,0,0,0,1,1,0,0,0,0,0,0,0,1,1,0,1,1,1,1,0,0,1,1,0,1,1,1,1,1,1,1,0,1,0,1,0,1,0,1,1,
        1,1,1,1,0,1,1,1,1,1,1,0,1,1,0,0,0,1,1,1,0,0,1,0,0,1,0,1,1,0,1,0,0,1,1,1,0,0,1,0,0,0,1,0,
        1,1,1,1,0,1,1,0,1,1,0,0,0,1,0,1,1,1,1,1,0,1,1,0,1,0,1,1,0,1,0,1,1,0,1,0,0,0,0,1,1,0,1,1,
        1,1,1,0,0,0,0,0,1,0,0,0,1,1,1,1,1,0,1,1,0,0,1,0,1,0,0,0,1,0,0,1,0,0,1,0,1,0,0,1,0,0,0,0,
        1,0,1,1,0,1,1,0,1,0,0,0,0,0,0,0,0,0,1,1,0,1,1,1,0,1,1,0,1,0,1,0,1,1,0,1,1,1,0,0,0,1,1,1,
        1,0,1,1,0,0,0,0,1,1,1,1,0,0,0,0,1,1,0,1,1,0,1,1,1,1,0,1,1,0,0,1,0,0,0,1,0,0,0,0,0,0,1,0,
        1,1,1,1,0,1,1,1,1,1,0,0,1,0,1,0,0,0,0,1,1,1,1,0,0,0,0,1,0,1,0,1,1,1,1,0,1,0,1,1,0,1,1,1,
        1,0,0,1,1,1,1,1,0,0,0,1,1,0,1,0,1,1,0,1,0,0,1,1,0,0,1,1,1,0,1,1,0,0,1,1,1,1,1,0,1,0,0,0,
        1,1,0,0,0,1,0,1,1,0,1,1,1,1,1,1,0,0,0,0,0,1,1,1,1,0,0,1,1,0,0,0,0,1,1,0,0,0,0,0,0,1,1,1,
        1,0,0,1,1,0,0,1,1,0,0,1,0,1,1,0,1,0,1,1,0,0,1,0,0,1,0,0,0,1,1,1,1,0,0,0,1,0,0,1,0,1,1,0,
        1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,
        1,0,1,0,1,0,1,0,1,0,1,0,1,0,1,0,1,0,1,0,1,0,1,0,1,0,1,0,1,0,1,0,1,0,1,0,1,0,1,0,1,1,1,0,
        1,0,1,0,1,0,1,0,1,1,0,1,0,1,1,0,0,1,1,0,1,1,1,1,0,0,0,0,0,1,1,0,0,0,1,1,1,0,1,0,1,1,0,1,
        1,0,0,1,1,0,1,1,1,1,0,1,0,1,1,1,1,0,1,1,0,0,1,0,0,1,1,1,1,1,0,0,1,0,0,0,0,0,1,0,1,1,0,0,
        1,0,0,1,1,1,0,1,1,0,1,0,1,0,0,1,0,0,0,1,1,1,1,0,0,1,1,1,0,0,0,1,1,1,0,0,1,1,0,0,0,1,0,1,
        1,1,1,0,0,0,0,1,0,0,0,1,0,0,0,0,1,1,0,1,1,0,1,0,1,0,1,0,0,0,1,0,0,1,0,1,0,0,1,0,0,1,0,0,
        1,0,0,1,1,0,1,1,1,1,1,0,1,1,0,1,1,0,1,0,0,1,1,1,0,0,1,0,1,0,1,0,1,1,1,1,1,1,0,1,0,0,0,1,
        1,1,1,0,0,0,1,1,1,0,0,1,1,0,1,0,1,0,1,1,0,0,1,0,1,0,0,1,1,0,1,0,0,1,0,0,1,1,0,0,1,0,0,0,
        1,1,0,0,0,1,0,0,0,1,0,0,1,1,0,1,1,0,1,1,1,1,1,0,0,0,0,1,0,0,1,1,0,0,0,0,0,1,1,0,1,1,0,1,
        1,1,1,0,1,1,1,1,1,0,0,1,1,1,1,0,0,0,1,1,1,1,1,1,1,1,1,1,0,0,0,0,0,1,0,0,0,1,1,1,0,0,1,0,
        1,1,1,0,1,1,1,1,1,0,0,0,1,0,0,1,0,0,1,1,1,1,1,0,0,0,1,0,1,0,1,1,1,1,0,1,1,0,0,1,1,0,0,1,
        1,1,1,0,1,1,1,1,1,1,0,1,0,1,0,1,0,1,0,0,1,1,1,1,1,0,0,1,1,0,0,1,1,1,0,1,0,0,0,1,0,0,0,0,
        1,0,0,0,0,1,1,1,1,0,0,1,0,1,1,0,0,1,0,1,1,1,1,0,0,0,1,1,1,1,0,1,0,0,1,1,0,0,1,0,1,1,0,1,
        1,0,0,0,0,1,0,1,0,0,0,0,1,0,0,0,0,0,0,0,0,0,1,1,1,0,0,0,0,0,0,1,0,1,1,0,0,0,1,0,0,0,1,0,
        1,0,1,0,0,1,1,1,0,0,0,1,1,1,0,1,1,0,1,1,1,1,1,0,0,1,0,1,1,0,1,0,0,0,1,0,0,1,0,1,1,0,0,1,
        1,1,1,0,0,0,1,1,1,0,0,0,1,1,1,0,1,1,1,1,1,0,1,0,0,0,0,0,1,1,1,1,0,0,1,0,0,1,1,0,1,0,0,0,
        1,1,0,1,0,0,1,1,1,0,0,1,1,0,0,0,0,0,0,1,1,1,1,0,0,1,1,0,1,0,1,0,1,1,0,0,1,1,1,1,0,1,1,1,
        1,1,1,0,1,1,1,1,0,1,1,0,0,0,1,1,1,0,1,1,1,0,1,0,0,1,1,1,0,0,0,1,0,0,1,1,1,0,0,0,1,0,1,0,
        1,1,1,0,1,1,1,0,0,1,1,0,0,0,1,0,1,1,1,1,1,1,1,0,1,1,1,0,0,1,1,0,1,0,0,0,1,1,0,1,0,0,1,1,
        1,0,1,0,1,0,1,0,1,1,0,1,0,0,1,0,1,0,0,0,1,1,1,1,1,0,0,0,0,0,0,0,0,0,1,0,1,0,1,0,1,0,0,0,
        1,1,1,0,0,0,1,0,1,0,1,1,1,1,0,1,0,1,1,0,0,1,1,1,1,0,0,0,0,1,1,1,0,1,1,0,0,0,1,0,1,0,1,1,
        1,1,0,0,1,1,1,1,1,0,0,1,1,1,1,1,0,1,1,1,1,1,1,0,0,1,0,0,0,0,1,0,0,1,0,0,0,1,1,0,0,0,1,0,
        1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1
    };

    unsigned char condensed[] = {
        1,0,1,0,1,0,1,0,1,0,1,0,1,0,1,0,1,0,1,0,1,0,1,0,1,0,1,0,1,0,1,0,1,0,1,0,1,0,1,0,1,0,
        1,0,0,1,0,1,0,0,1,0,0,0,0,1,0,1,1,0,0,1,0,0,1,1,0,0,1,1,1,1,1,1,1,1,1,1,1,0,0,0,1,1,
        1,0,0,1,0,0,1,0,1,0,1,0,0,1,0,0,0,0,1,1,0,0,1,1,1,0,0,0,0,0,1,1,1,0,1,1,1,1,1,1,0,0,
        1,1,1,1,1,1,1,0,0,0,1,0,0,1,1,1,1,1,1,1,0,0,0,1,1,0,0,1,0,0,0,0,1,1,1,1,1,1,0,1,1,1,
        1,1,0,0,0,1,1,0,1,0,1,1,0,1,1,1,0,0,1,1,0,1,1,1,0,1,1,0,1,1,0,0,0,0,0,0,0,1,0,1,1,0,
        1,1,0,0,1,1,1,0,1,1,0,0,1,1,1,1,1,0,0,1,1,0,0,0,1,0,0,1,1,1,0,1,1,1,1,1,1,1,0,1,1,1,
        1,0,1,1,0,0,0,1,0,1,0,0,1,1,1,1,1,1,1,1,1,0,1,0,0,0,1,0,0,1,1,0,1,1,0,0,1,1,1,1,1,0,
        1,0,1,0,1,0,1,1,0,1,1,0,1,1,1,0,0,0,1,0,1,1,0,0,1,1,0,0,0,0,0,0,0,0,1,1,0,1,1,1,1,1,
        1,1,0,0,1,1,1,1,1,0,0,0,0,0,1,1,1,0,0,1,1,1,1,1,0,1,1,0,1,1,1,1,1,1,1,1,0,1,1,1,1,0,
        1,0,1,0,1,1,0,0,1,1,0,1,0,1,1,1,1,1,1,1,0,0,0,0,1,1,0,0,1,0,1,1,0,0,0,0,0,0,0,1,1,1,
        1,1,1,1,1,1,0,1,1,1,0,0,0,1,1,1,0,1,0,0,0,1,0,0,1,0,0,0,1,1,1,1,0,0,1,0,0,1,1,1,1,0,
        1,1,1,1,0,0,0,1,1,0,0,0,0,0,0,0,1,1,0,1,1,0,0,1,1,0,1,1,1,1,1,1,1,0,1,0,1,0,1,0,1,1,
        1,1,1,1,0,1,1,1,1,1,1,0,1,1,0,0,0,1,1,1,0,0,0,1,0,1,1,0,1,0,0,1,1,1,0,0,1,0,0,0,1,0,
        1,1,1,1,0,1,1,0,1,1,0,0,0,1,0,1,1,1,1,1,0,0,1,0,1,1,0,1,0,1,1,0,1,0,0,0,0,1,1,0,1,1,
        1,1,1,0,0,0,0,0,1,0,0,0,1,1,1,1,1,0,1,1,0,0,1,0,0,0,1,0,0,1,0,0,1,0,1,0,0,1,0,0,0,0,
        1,0,1,1,0,1,1,0,1,0,0,0,0,0,0,0,0,0,1,1,0,1,0,1,1,0,1,0,1,0,1,1,0,1,1,1,0,0,0,1,1,1,
        1,0,1,1,0,0,0,0,1,1,1,1,0,0,0,0,1,1,0,1,1,1,1,1,0,1,1,0,0,1,0,0,0,1,0,0,0,0,0,0,1,0,
        1,1,1,1,0,1,1,1,1,1,0,0,1,0,1,0,0,0,0,1,1,0,0,0,0,1,0,1,0,1,1,1,1,0,1,0,1,1,0,1,1,1,
        1,0,0,1,1,1,1,1,0,0,0,1,1,0,1,0,1,1,0,1,0,1,0,0,1,1,1,0,1,1,0,0,1,1,1,1,1,0,1,0,0,0,
        1,1,0,0,0,1,0,1,1,0,1,1,1,1,1,1,0,0,0,0,0,1,1,0,0,1,1,0,0,0,0,1,1,0,0,0,0,0,0,1,1,1,
        1,0,0,1,1,0,0,1,1,0,0,1,0,1,1,0,1,0,1,1,0,0,0,1,0,0,0,1,1,1,1,0,0,0,1,0,0,1,0,1,1,0,
        1,0,1,0,1,0,1,0,1,1,0,1,0,1,1,0,0,1,1,0,1,1,0,0,0,0,0,1,1,0,0,0,1,1,1,0,1,0,1,1,0,1,
        1,0,0,1,1,0,1,1,1,1,0,1,0,1,1,1,1,0,1,1,0,0,0,1,1,1,1,1,0,0,1,0,0,0,0,0,1,0,1,1,0,0,
        1,0,0,1,1,1,0,1,1,0,1,0,1,0,0,1,0,0,0,1,1,0,0,1,1,1,0,0,0,1,1,1,0,0,1,1,0,0,0,1,0,1,
        1,1,1,0,0,0,0,1,0,0,0,1,0,0,0,0,1,1,0,1,1,0,1,0,1,0,0,0,1,0,0,1,0,1,0,0,1,0,0,1,0,0,
        1,0,0,1,1,0,1,1,1,1,1,0,1,1,0,1,1,0,1,0,0,1,0,0,1,0,1,0,1,0,1,1,1,1,1,1,0,1,0,0,0,1,
        1,1,1,0,0,0,1,1,1,0,0,1,1,0,1,0,1,0,1,1,0,0,1,0,0,1,1,0,1,0,0,1,0,0,1,1,0,0,1,0,0,0,
        1,1,0,0,0,1,0,0,0,1,0,0,1,1,0,1,1,0,1,1,1,0,0,0,0,1,0,0,1,1,0,0,0,0,0,1,1,0,1,1,0,1,
        1,1,1,0,1,1,1,1,1,0,0,1,1,1,1,0,0,0,1,1,1,1,1,1,1,1,0,0,0,0,0,1,0,0,0,1,1,1,0,0,1,0,
        1,1,1,0,1,1,1,1,1,0,0,0,1,0,0,1,0,0,1,1,1,0,0,0,1,0,1,0,1,1,1,1,0,1,1,0,0,1,1,0,0,1,
        1,1,1,0,1,1,1,1,1,1,0,1,0,1,0,1,0,1,0,0,1,1,1,0,0,1,1,0,0,1,1,1,0,1,0,0,0,1,0,0,0,0,
        1,0,0,0,0,1,1,1,1,0,0,1,0,1,1,0,0,1,0,1,1,0,0,0,1,1,1,1,0,1,0,0,1,1,0,0,1,0,1,1,0,1,
        1,0,0,0,0,1,0,1,0,0,0,0,1,0,0,0,0,0,0,0,0,1,1,0,0,0,0,0,0,1,0,1,1,0,0,0,1,0,0,0,1,0,
        1,0,1,0,0,1,1,1,0,0,0,1,1,1,0,1,1,0,1,1,1,0,0,1,0,1,1,0,1,0,0,0,1,0,0,1,0,1,1,0,0,1,
        1,1,1,0,0,0,1,1,1,0,0,0,1,1,1,0,1,1,1,1,1,0,0,0,0,0,1,1,1,1,0,0,1,0,0,1,1,0,1,0,0,0,
        1,1,0,1,0,0,1,1,1,0,0,1,1,0,0,0,0,0,0,1,1,0,0,1,1,0,1,0,1,0,1,1,0,0,1,1,1,1,0,1,1,1,
        1,1,1,0,1,1,1,1,0,1,1,0,0,0,1,1,1,0,1,1,1,0,0,1,1,1,0,0,0,1,0,0,1,1,1,0,0,0,1,0,1,0,
        1,1,1,0,1,1,1,0,0,1,1,0,0,0,1,0,1,1,1,1,1,0,1,1,1,0,0,1,1,0,1,0,0,0,1,1,0,1,0,0,1,1,
        1,0,1,0,1,0,1,0,1,1,0,1,0,0,1,0,1,0,0,0,1,1,1,0,0,0,0,0,0,0,0,0,1,0,1,0,1,0,1,0,0,0,
        1,1,1,0,0,0,1,0,1,0,1,1,1,1,0,1,0,1,1,0,0,1,1,0,0,0,0,1,1,1,0,1,1,0,0,0,1,0,1,0,1,1,
        1,1,0,0,1,1,1,1,1,0,0,1,1,1,1,1,0,1,1,1,1,0,0,1,0,0,0,0,1,0,0,1,0,0,0,1,1,0,0,0,1,0,
        1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1
    };

    dimension_x = 44;
    dimension_y = 44;
    create_grid_from_test_pattern(dimension_x, dimension_y, &grid, occupancy);
    condense_data_blocks(&grid, true);

    condensed_dimension_x = 42;
    condensed_dimension_y = 42;

    mu_assert("test_condense incorrect grid X dimension",
              grid.dimension_x == condensed_dimension_x);
    mu_assert("test_condense incorrect grid Y dimension",
              grid.dimension_y == condensed_dimension_y);

    for (grid_y = 0; grid_y < condensed_dimension_y; grid_y++) {
        for (grid_x = 0; grid_x < condensed_dimension_x; grid_x++) {
            if (grid.occupancy[grid_x][grid_y] != condensed[grid_y*condensed_dimension_y + grid_x]) {
                printf("Grid coord: %d,%d\n", grid_x, grid_y);
            }
            mu_assert("test_consense incorrect condense",
                      grid.occupancy[grid_x][grid_y] == condensed[grid_y*condensed_dimension_y + grid_x]);
        }
    }

    grid.dimension_x = dimension_x;
    grid.dimension_y = dimension_y;

    free_grid(&grid);
    return 0;
}

static char * test_iso15434_translate()
{
    printf("test_iso15434_translate\n");
    char format_code[3];
    char test_data[MAX_DECODE_LENGTH];
    char iso15434_uii[MAX_DECODE_LENGTH];
    char * result;
    bool debug = true;

    format_code[0] = 0;
    test_data[0] = 0;
    iso15434_uii[0] = 0;

    decode_strcat(&format_code[0], "06");
    decode_strcat(&test_data[0], "9S12345");

    result = iso15434_translate_data_qualifier(&test_data[0], 0,
             (int)strlen(&test_data[0]),
             &iso15434_uii[0],
             &format_code[0],
             debug);
    if (result != nullptr) {
        mu_assert("test_iso15434_translate incorrect result 1",
                  strcmp(result, "PACKAGE ID: 12345") == 0);
        free(result);
        mu_assert("test_iso15434_translate UII 1",
                  strcmp(&iso15434_uii[0], "12345") == 0);
    }

    format_code[0] = 0;
    test_data[0] = 0;
    iso15434_uii[0] = 0;

    decode_strcat(&format_code[0], "12");
    decode_strcat(&test_data[0], "PNO 987654");

    result = iso15434_translate_data_qualifier(&test_data[0], 0,
             (int)strlen(&test_data[0]),
             &iso15434_uii[0],
             &format_code[0],
             debug);
    if (result != nullptr) {
        mu_assert("test_iso15434_translate incorrect result 2",
                  strcmp(result, "PART NUMBER: 987654") == 0);
        free(result);
        mu_assert("test_iso15434_translate incorrect UII 2",
                  strcmp(&iso15434_uii[0], "987654") == 0);
    }

    format_code[0] = 0;
    test_data[0] = 0;
    iso15434_uii[0] = 0;

    decode_strcat(&format_code[0], "05");
    decode_strcat(&test_data[0], "8002268435460012427936");

    result = iso15434_translate_data_qualifier(&test_data[0], 0,
             (int)strlen(&test_data[0]),
             &iso15434_uii[0],
             &format_code[0],
             debug);
    mu_assert("test_iso15434_translate result is null", result != nullptr);
    mu_assert("test_iso15434_translate incorrect result 3",
              strcmp(result, "MOBILE TEL NO: 268435460012427936") == 0);
    free(result);
    mu_assert("test_iso15434_translate incorrect UII 3",
              strcmp(&iso15434_uii[0], "268435460012427936") == 0);
    return 0;
}

static char * test_hibc_translate()
{
    printf("test_hibc_translate\n");
    char test_data[MAX_DECODE_LENGTH];
    char hibc_result[MAX_DECODE_LENGTH];

    test_data[0] = 0;
    hibc_result[0] = 0;
    decode_strcat(&test_data[0], "+A99912345/$$52001510X3/16D20111212/S77DEFG457");
    hibc_semantics(&test_data[0], &hibc_result[0], 1);
    printf("%s\n", &hibc_result[0]);
    mu_assert("test_hibc_translate incorrect decode 1",
              strcmp(&hibc_result[0],
                     "STANDARD: HIBC\nLABELER ID: A999\nPRODUCT ID: 1234\nUNIT OF MEASURE: 5\nEXPIRY: 2020 DAY 015\nLOT NUMBER: 10X3\nMANUFACTURE DATE YYYYMMDD: 12 Dec 2011\nSUPPLIER SERIAL NUMBER: 77DEFG457\n") == 0);

    test_data[0] = 0;
    hibc_result[0] = 0;
    decode_strcat(&test_data[0], "+A99912345/$10X3/16D20111231/14D20200131");
    hibc_semantics(&test_data[0], &hibc_result[0], 1);
    printf("%s\n", &hibc_result[0]);
    mu_assert("test_hibc_translate incorrect decode 2",
              strcmp(&hibc_result[0],
                     "STANDARD: HIBC\nLABELER ID: A999\nPRODUCT ID: 1234\nUNIT OF MEASURE: 5\nLOT NUMBER: 10X3\nMANUFACTURE DATE YYYYMMDD: 31 Dec 2011\nEXPIRATION DATE YYYYMMDD: 31 Jan 2020\n") == 0);
    return 0;
}

static char * test_hibc_check_character()
{
    mu_assert("test_hibc_check_character failed",
              hibc_check_character("+A123BJC5D6E71") == 'G');
    return 0;
}

static char * test_gs1_currency()
{
    printf("test_gs1_currency\n");
    int application_identifier = 3910;
    char data_str1[] = "978123";
    char * result1 = get_currency_value(application_identifier, data_str1);
    mu_assert("test_gs1_currency result1 is null", result1 != nullptr);
    printf("%s\n", result1);
    mu_assert("test_gs1_currency 1", strcmp(result1, "123.00 Euro") == 0);
    free(result1);

    application_identifier = 3911;
    char data_str2[] = "7101231";
    char * result2 = get_currency_value(application_identifier, data_str2);
    mu_assert("test_gs1_currency result2 is null", result2 != nullptr);
    printf("%s\n", result2);
    mu_assert("test_gs1_currency 2", strcmp(result2, "123.10 Rand") == 0);
    free(result2);

    application_identifier = 3912;
    char data_str3[] = "71012325";
    char * result3 = get_currency_value(application_identifier, data_str3);
    mu_assert("test_gs1_currency result3 is null", result3 != nullptr);
    printf("%s\n", result3);
    mu_assert("test_gs1_currency 3", strcmp(result3, "123.25 Rand") == 0);
    free(result3);
    return 0;
}

static char * test_gs1_decimal()
{
    printf("test_gs1_decimal\n");
    int application_identifier = 3920;
    char data_str1[] = "12345";
    char * result1 = get_decimal_value(application_identifier, data_str1);
    mu_assert("test_gs1_decimal result1 is null", result1 != nullptr);
    printf("%s\n", result1);
    mu_assert("test_gs1_decimal 1", strcmp(result1, "12345.00") == 0);
    free(result1);

    application_identifier = 3921;
    char data_str2[] = "1234567";
    char * result2 = get_decimal_value(application_identifier, data_str2);
    mu_assert("test_gs1_decimal result2 is null", result2 != nullptr);
    printf("%s\n", result2);
    mu_assert("test_gs1_decimal 2", strcmp(result2, "123456.70") == 0);
    free(result2);

    application_identifier = 3922;
    char data_str3[] = "1234567";
    char * result3 = get_decimal_value(application_identifier, data_str3);
    mu_assert("test_gs1_decimal result3 is null", result3 != nullptr);
    printf("%s\n", result3);
    mu_assert("test_gs1_decimal 3", strcmp(result3, "12345.67") == 0);
    free(result3);
    return 0;
}

static char * test_gs1_country()
{
    printf("test_gs1_country\n");
    char data_str1[] = "764";
    char * result1 = get_country(data_str1);
    mu_assert("test_gs1_country result1 is null", result1 != nullptr);
    printf("%s\n", result1);
    mu_assert("test_gs1_country 1", strcmp(result1, "Thailand") == 0);
    free(result1);

    char data_str2[] = "826ABCD";
    char * result2 = get_country(data_str2);
    mu_assert("test_gs1_country result2 is null", result2 != nullptr);
    printf("%s\n", result2);
    mu_assert("test_gs1_country 2", strcmp(result2, "United Kingdom ABCD") == 0);
    free(result2);
    return 0;
}

static char * test_gs1_company_prefix()
{
    printf("test_gs1_company_prefix\n");
    char data_str1[] = "0002";
    char * result1 = get_gs1_company_prefix(data_str1);
    mu_assert("test_gs1_company_prefix result1 is null", result1 != nullptr);
    printf("%s\n", result1);
    mu_assert("test_gs1_company_prefix 1",
              strcmp(result1, "GS1 US, Code 0002") == 0);
    free(result1);

    char data_str2[] = "622";
    char * result2 = get_gs1_company_prefix(data_str2);
    mu_assert("test_gs1_company_prefix result2 is null", result2 != nullptr);
    printf("%s\n", result2);
    mu_assert("test_gs1_company_prefix 2",
              strcmp(result2, "GS1 Egypt") == 0);
    free(result2);

    char data_str3[] = "705";
    char * result3 = get_gs1_company_prefix(data_str3);
    mu_assert("test_gs1_company_prefix result3 is null", result3 != nullptr);
    printf("%s\n", result3);
    mu_assert("test_gs1_company_prefix 3",
              strcmp(result3, "GS1 Norway, Code 705") == 0);
    free(result3);
    return 0;
}

static char * test_date_conversion()
{
    printf("test_date_conversion\n");
    char * id_human_readable1 = "YYYYDDMM";
    char * id_value1 = "20250407";
    char * result1 = data_id_convert_date(id_human_readable1, id_value1);
    mu_assert("test_date_conversion result1 is null", result1 != nullptr);
    printf("%s\n", result1);
    free(result1);
    return 0;
}

static char * test_gs1_issn()
{
    printf("test_gs1_issn\n");
    char data_str1[] = "1234567059";
    char * result1 = get_issn(data_str1);
    mu_assert("test_gs1_issn result1 is null", result1 != nullptr);
    printf("%s\n", result1);
    mu_assert("test_gs1_issn incorrect ISSN",
              strcmp(result1, "ISSN: 1234-5679\nVARIANT: 05\nCHECK DIGIT: 9") == 0);
    free(result1);
    return 0;
}

static char * test_multiply_abs()
{
    clock_t begin, end;
    double time_spent;
    int v = 1;

    /* is multiply or abs faster? */
    begin = clock();
    for (int i = 0; i < 1000000000; i++) v = SQUARE(30);
    end = clock();
    time_spent = (double)(end - begin) / CLOCKS_PER_SEC;
    printf("\nmultiply %lf\n", time_spent);

    begin = clock();
    for (int i = 0; i < 1000000000; i++) v = ABS(-30);
    end = clock();
    time_spent = (double)(end - begin) / CLOCKS_PER_SEC;
    printf("abs %lf\n", time_spent);
    mu_assert("test_multiply_abs failed", v != 1);

    return 0;
}

static char * test_gtin_check_digit()
{
    char gtin13_1[] = "890613400002";
    mu_assert("test_gtin_check_digit 1", (int)strlen(gtin13_1) == 12);
    int check_digit = get_gtin_check_digit(gtin13_1, 0);
    printf("\nGTIN-13: %s check digit %d\n", gtin13_1, check_digit);
    mu_assert("test_gtin_check_digit 2", check_digit == 7);

    char gtin13_2[] = "520123400000";
    mu_assert("test_gtin_check_digit 3", (int)strlen(gtin13_2) == 12);
    check_digit = get_gtin_check_digit(gtin13_2, 0);
    printf("GTIN-13: %s check digit %d\n", gtin13_2, check_digit);
    mu_assert("test_gtin_check_digit 4", check_digit == 1);

    char gtin13_3[] = "407007196707";
    mu_assert("test_gtin_check_digit 5", (int)strlen(gtin13_3) == 12);
    check_digit = get_gtin_check_digit(gtin13_3, 0);
    printf("GTIN-13: %s check digit %d\n", gtin13_3, check_digit);
    mu_assert("test_gtin_check_digit 6", check_digit == 2);

    char gtin13_4[] = "841056400625";
    mu_assert("test_gtin_check_digit 7", (int)strlen(gtin13_4) == 12);
    check_digit = get_gtin_check_digit(gtin13_4, 0);
    printf("GTIN-13: %s check digit %d\n", gtin13_4, check_digit);
    mu_assert("test_gtin_check_digit 8", check_digit == 7);
    return 0;
}

static char * test_sscc_check_digit()
{
    char sscc_1[] = "0718908562723189";
    mu_assert("test_sscc_check_digit 1", (int)strlen(sscc_1) == 16);
    int check_digit = get_gtin_check_digit(sscc_1, 0);
    printf("\nSSCC: %s check digit %d\n", sscc_1, check_digit);
    mu_assert("test_sscc_check_digit 2", check_digit == 6);

    char sscc_2[] = "5060292004000079";
    mu_assert("test_sscc_check_digit 3", (int)strlen(sscc_2) == 16);
    check_digit = get_gtin_check_digit(sscc_2, 0);
    printf("SSCC: %s check digit %d\n", sscc_2, check_digit);
    mu_assert("test_sscc_check_digit 4", check_digit == 2);
    return 0;
}

static char * test_package_type()
{
    char * package_code1 = "1W";
    char * description = get_package_type(package_code1);
    mu_assert("test_package_type 1", description != nullptr);
    printf("%s\n", description);
    mu_assert("test_package_type 2",
              strstr(description, "Drum, wooden") != nullptr);
    return 0;
}

static char * test_meat_cut()
{
    char * unece_code1 = "10164300153201040050";
    mu_assert("test_meat_cut 1", (int)strlen(unece_code1) == 20);
    char * description = get_meat_cut(unece_code1);
    printf("\nMeat cut:\n%s\n", description);
    mu_assert("test_meat_cut 2",
              strstr(description, "SPECIES: Bovine (Beef)") != nullptr);
    mu_assert("test_meat_cut 3",
              strstr(description, "PROD CODE: Brisket") != nullptr);
    mu_assert("test_meat_cut 4",
              strstr(description, "REFRIGERATION: CHILLED") != nullptr);
    mu_assert("test_meat_cut 5",
              strstr(description, "BOVINE CATEGORY: STEER AND/OR HEIFER") != nullptr);
    mu_assert("test_meat_cut 6",
              strstr(description, "PRODUCTION SYSTEM: ORGANIC") != nullptr);
    mu_assert("test_meat_cut 7",
              strstr(description, "FEEDING SYSTEM: FORAGE FED") != nullptr);
    mu_assert("test_meat_cut 8",
              strstr(description, "SLAUGHTER SYSTEM: CONVENTIONAL") != nullptr);
    mu_assert("test_meat_cut 9",
              strstr(description, "POST-SLAUGHTER PROCESSING: NOT SPECIFIED") != nullptr);
    mu_assert("test_meat_cut 10",
              strstr(description, "FAT THICKNESS: 3MM") != nullptr);
    mu_assert("test_meat_cut 11",
              strstr(description, "BOVINE QUALITY SYSTEM: NOT SPECIFIED") != nullptr);
    mu_assert("test_meat_cut 12",
              strstr(description, "WEIGHT RANGE: NOT SPECIFIED") != nullptr);
    mu_assert("test_meat_cut 13",
              strstr(description, "PACKING: CUTS - VACUUM PACKED") != nullptr);
    mu_assert("test_meat_cut 14",
              strstr(description, "CONFORMITY: NOT SPECIFIED") != nullptr);
    free(description);
    return 0;
}

static char * test_north_american_coupon()
{
    char company_prefix_code[4];
    company_prefix_code[0] = 0;

    /* 10 Appendix C example 1 */
    char * coupon1 = "81101061414165432131501101201211014092110256100126663101231";
    char * description = get_north_american_coupon(&coupon1[4],
                         &company_prefix_code[0]);
    mu_assert("test_north_american_coupon 1", description != nullptr);
    printf("\nExample 1\n%s\n", description);
    mu_assert("test_north_american_coupon 2",
              strstr(description, "EXPIRATION DATE: 31 Dec 2010") != nullptr);
    mu_assert("test_north_american_coupon 3",
              strstr(description, "COMPANY: 0012666") != nullptr);
    mu_assert("test_north_american_coupon 4",
              strstr(description, "DATA FIELD 2 - THIRD QUALIFYING PURCHASE: 2") != nullptr);
    mu_assert("test_north_american_coupon 5",
              strstr(description, "PRIMARY PURCHASE FAMILY CODE: 120") != nullptr);
    mu_assert("test_north_american_coupon 6",
              strstr(description, "OFFER CODE: 654321") != nullptr);
    mu_assert("test_north_american_coupon 7",
              strstr(description, "SAVE VALUE: 150") != nullptr);
    mu_assert("test_north_american_coupon 8",
              strstr(description, "THIRD PURCHASE FAMILY CODE: 256") != nullptr);
    free(description);

    char * coupon2 = "8110106141410012342501106501013085093101231";
    description = get_north_american_coupon(&coupon2[4],
                                            &company_prefix_code[0]);
    mu_assert("test_north_american_coupon 9", description != nullptr);
    printf("\nExample 2\n%s\n", description);
    mu_assert("test_north_american_coupon 10",
              strstr(description, "OFFER CODE: 001234") != nullptr);
    mu_assert("test_north_american_coupon 11",
              strstr(description, "SAVE VALUE: 50") != nullptr);
    mu_assert("test_north_american_coupon 12",
              strstr(description, "PRIMARY PURCHASE FAMILY CODE: 650") != nullptr);
    mu_assert("test_north_american_coupon 13",
              strstr(description, "SECOND PURCHASE FAMILY CODE: 850") != nullptr);
    mu_assert("test_north_american_coupon 14",
              strstr(description, "EXPIRATION DATE: 31 Dec 2010") != nullptr);
    free(description);

    char * coupon3 = "8110106141410012471011076011110850921108609310123191000";
    description = get_north_american_coupon(&coupon3[4],
                                            &company_prefix_code[0]);
    mu_assert("test_north_american_coupon 15", description != nullptr);
    printf("\nExample 3\n%s\n", description);
    mu_assert("test_north_american_coupon 16",
              strstr(description, "SAVE VALUE: 0") != nullptr);
    mu_assert("test_north_american_coupon 17",
              strstr(description, "OFFER CODE: 001247") != nullptr);
    mu_assert("test_north_american_coupon 18",
              strstr(description, "PRIMARY PURCHASE FAMILY CODE: 760") != nullptr);
    mu_assert("test_north_american_coupon 19",
              strstr(description, "SECOND PURCHASE FAMILY CODE: 850") != nullptr);
    mu_assert("test_north_american_coupon 20",
              strstr(description, "THIRD PURCHASE FAMILY CODE: 860") != nullptr);
    mu_assert("test_north_american_coupon 21",
              strstr(description, "EXPIRATION DATE: 31 Dec 2010") != nullptr);
    mu_assert("test_north_american_coupon 22",
              strstr(description, "ONE QUALIFYING PURCHASE ITEM IS FREE") != nullptr);
    mu_assert("test_north_american_coupon 23",
              strstr(description, "APPLIES TO PRIMARY QUALIFYING ITEM") != nullptr);
    mu_assert("test_north_american_coupon 24",
              strstr(description, "NOT A STORE COUPON") != nullptr);
    free(description);

    char * coupon4 =
        "8110106141411234562891101201212085010048000214025610048000310123191000";
    description = get_north_american_coupon(&coupon4[4],
                                            &company_prefix_code[0]);
    mu_assert("test_north_american_coupon 25", description != nullptr);
    printf("\nExample 4\n%s\n", description);
    mu_assert("test_north_american_coupon 26",
              strstr(description, "OFFER CODE: 123456") != nullptr);
    mu_assert("test_north_american_coupon 27",
              strstr(description, "SAVE VALUE: 89") != nullptr);
    mu_assert("test_north_american_coupon 28",
              strstr(description, "PRIMARY PURCHASE FAMILY CODE: 120") != nullptr);
    mu_assert("test_north_american_coupon 29",
              strstr(description, "SECOND PURCHASE FAMILY CODE: 850") != nullptr);
    mu_assert("test_north_american_coupon 30",
              strstr(description, "THIRD PURCHASE FAMILY CODE: 256") != nullptr);
    mu_assert("test_north_american_coupon 31",
              strstr(description, "EXPIRATION DATE: 31 Dec 2010") != nullptr);
    free(description);

    char * coupon5 =
        "81101061414154321031501101201211014092110256100126663101231";
    description = get_north_american_coupon(&coupon5[4],
                                            &company_prefix_code[0]);
    mu_assert("test_north_american_coupon 32", description != nullptr);
    printf("\nExample 5\n%s\n", description);
    mu_assert("test_north_american_coupon 33",
              strstr(description, "OFFER CODE: 543210") != nullptr);
    mu_assert("test_north_american_coupon 34",
              strstr(description, "SAVE VALUE: 150") != nullptr);
    mu_assert("test_north_american_coupon 35",
              strstr(description, "PRIMARY PURCHASE FAMILY CODE: 120") != nullptr);
    mu_assert("test_north_american_coupon 36",
              strstr(description, "SECOND PURCHASE FAMILY CODE: 140") != nullptr);
    mu_assert("test_north_american_coupon 37",
              strstr(description, "THIRD PURCHASE FAMILY CODE: 256") != nullptr);
    mu_assert("test_north_american_coupon 38",
              strstr(description, "EXPIRATION DATE: 31 Dec 2010") != nullptr);
    free(description);

    char * coupon6 = "8110106141416543213500110000310123196000";
    description = get_north_american_coupon(&coupon6[4],
                                            &company_prefix_code[0]);
    mu_assert("test_north_american_coupon 39", description != nullptr);
    printf("\nExample 6\n%s\n", description);
    mu_assert("test_north_american_coupon 40",
              strstr(description, "OFFER CODE: 654321") != nullptr);
    mu_assert("test_north_american_coupon 41",
              strstr(description, "SAVE VALUE: 500") != nullptr);
    mu_assert("test_north_american_coupon 42",
              strstr(description, "EXPIRATION DATE: 31 Dec 2010") != nullptr);
    free(description);
    return 0;
}

static char * test_check_characters()
{
    char check_character_pair[3];
    char * data_str1 = "1987654Ad4X4bL5ttr2310c";
    calc_check_character(data_str1, 0, &check_character_pair[0]);
    mu_assert("test_check_characters failed",
              strcmp(&check_character_pair[0], "2K") == 0);
    return 0;
}

static char * test_production_method()
{
    char * description = get_production_method("02");
    mu_assert("test_production_method description is null",
              description != nullptr);
    mu_assert("test_production_method failed",
              strstr(description, "CAUGHT IN FRESH WATER") != nullptr);
    free(description);
    return 0;
}

static char * test_fishing_gear_type()
{
    char * description = get_fishing_gear_type("07.3");
    mu_assert("test_fishing_gear_type description is null",
              description != nullptr);
    mu_assert("test_fishing_gear_type failed",
              strcmp("Encircling gillnets", description) == 0);
    free(description);
    return 0;
}

static char * test_aquatic_species()
{
    char * description = get_aquatic_species("USB");
    mu_assert("test_aquatic_species description is null 1",
              description != nullptr);
    mu_assert("test_aquatic_species 1",
              strcmp("Ballan wrasse", description) == 0);
    free(description);

    description = get_aquatic_species("CTC");
    mu_assert("test_aquatic_species description is null 2",
              description != nullptr);
    mu_assert("test_aquatic_species 2",
              strcmp("Common cuttlefish", description) == 0);
    free(description);

    description = get_aquatic_species("LEM");
    mu_assert("test_aquatic_species description is null 3",
              description != nullptr);
    mu_assert("test_aquatic_species 3",
              strcmp("Lemon sole", description) == 0);
    free(description);

    description = get_aquatic_species("NEP");
    mu_assert("test_aquatic_species description is null 4",
              description != nullptr);
    mu_assert("test_aquatic_species 4",
              strcmp("Norway lobster", description) == 0);
    free(description);
    return 0;
}

static char * test_fishing_area()
{
    char * description = get_fishing_area("27.2.a.2");
    mu_assert("test_fishing_area 1", description != nullptr);
    mu_assert("test_fishing_area 2",
              strstr(description, "Norwegian Sea Non-NEAFC Regulatory Area") != nullptr);
    free(description);

    description = get_fishing_area("27.3.c.22");
    mu_assert("test_fishing_area 3", description != nullptr);
    mu_assert("test_fishing_area 4",
              strstr(description, "Belt Sea") != nullptr);
    free(description);

    description = get_fishing_area("27.5.b.2");
    mu_assert("test_fishing_area 5", description != nullptr);
    mu_assert("test_fishing_area 6",
              strstr(description, "Faroe Bank") != nullptr);
    free(description);

    description = get_fishing_area("27.14.b");
    mu_assert("test_fishing_area 7", description != nullptr);
    mu_assert("test_fishing_area 8",
              strstr(description, "Southeast Greenland") != nullptr);
    free(description);

    description = get_fishing_area("88.3");
    mu_assert("test_fishing_area 9", description != nullptr);
    mu_assert("test_fishing_area 10",
              strstr(description, "Bellingshausen Sea") != nullptr);
    free(description);
    return 0;
}

static char * run_mu_tests()
{
    mu_run_test(test_strcat);
    mu_run_test(test_decode);
    mu_run_test(test_gs1_decode);
    mu_run_test(test_condense);
    mu_run_test(test_rotate);
    mu_run_test(test_iso15434_translate);
    mu_run_test(test_hibc_translate);
    mu_run_test(test_gs1_currency);
    mu_run_test(test_gs1_decimal);
    mu_run_test(test_gs1_country);
    mu_run_test(test_gs1_company_prefix);
    mu_run_test(test_date_conversion);
    mu_run_test(test_gs1_issn);
    mu_run_test(test_multiply_abs);
    mu_run_test(test_gtin_check_digit);
    mu_run_test(test_sscc_check_digit);
    mu_run_test(test_package_type);
    mu_run_test(test_meat_cut);
    mu_run_test(test_north_american_coupon);
    mu_run_test(test_check_characters);
    mu_run_test(test_production_method);
    mu_run_test(test_fishing_gear_type);
    mu_run_test(test_aquatic_species);
    mu_run_test(test_fishing_area);
    mu_run_test(test_hibc_check_character);
    return 0;
}

void run_all_tests()
{
    char *result = run_mu_tests();
    printf("\n%d tests run\n", tests_run);
    if (result != 0) {
        printf("%s\n", result);
    }
    else {
        printf("All tests complete\n");
    }
}
