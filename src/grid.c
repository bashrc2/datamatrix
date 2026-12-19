/*********************************************************************
 * Software License Agreement (GPLv3)
 *
 *  Grid fitting functions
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

/**
 * \brief returns the grid cell width
 * \param grid grid object
 * \return cell width
 */
float get_cell_width(struct grid_2d * grid)
{
    float longest_side =
        get_longest_side(grid->perimeter.x0, grid->perimeter.y0,
                         grid->perimeter.x1, grid->perimeter.y1,
                         grid->perimeter.x2, grid->perimeter.y2,
                         grid->perimeter.x3, grid->perimeter.y3);
    if (grid->dimension_x > grid->dimension_y) {
        return longest_side / (float)grid->dimension_x;
    }
    return longest_side / (float)grid->dimension_y;
}

/**
 * \brief samples a number of pixels for a grid cell within a thresholded image
 *        and returns the number of white pixels in the cell
 * \param mono_img mono binary image array
 * \param width width of the image
 * \param height height of the image
 * \param x x coordinate within the image to sample around
 * \param y y coordinate within the image to sample around
 * \param sampling_radius the radius within which to sample
 * \param samples the number of pixels sampled
 * \param image_data image within which to draw for debugging purposes
 * \param draw_cell Set to true if the cell is to be drawn for debugging
 * \param full_sample whether to sample all cell pixels
 * \return number of white (occupied) pixels
 */
static int cell_sample_solid(const unsigned char mono_img[],
                             const int image_width, const int image_height,
                             const int x, const int y, const int sampling_radius,
                             int * samples,
                             unsigned char image_data[],
                             const bool draw_cell,
                             const bool full_sample)
{
    int sample_x, sample_y, n, hits = 0;
    int min_x = x - sampling_radius;
    int min_y = y - sampling_radius;
    int max_x = x + sampling_radius;
    int max_y = y + sampling_radius;

    if (min_x < 0) min_x = 0;
    if (min_y < 0) min_y = 0;
    if (max_x >= image_width) max_x = image_width-1;
    if (max_y >= image_height) max_y = image_height-1;

    *samples = 0;
    for (sample_y = min_y; sample_y <= max_y; sample_y++) {
        n = sample_y*image_width + min_x;
        for (sample_x = min_x; sample_x <= max_x; sample_x++, n++) {
            /* sample some pixels at this location */
            if (mono_img[n] > 0) {
                hits++;
                if (draw_cell) {
                    image_data[n*3] = 0;
                    image_data[n*3+1] = 255;
                    image_data[n*3+2] = 0;
                }
                if (!full_sample) return hits;
            }
            *samples = *samples + 1;
        }
    }
    return hits;
}

/**
 * \brief samples a number of pixels in a ring pattern for a grid cell within
 *        a thresholded image and returns the number of white pixels in the
 *        cell. Ring sampling is useful because under some illumination types
 *        part surface markings may appear as "donuts" or "O" shapes.
 * \param mono_img mono binary image array
 * \param width width of the image
 * \param height height of the image
 * \param x x coordinate within the image to sample around
 * \param y y coordinate within the image to sample around
 * \param sampling_radius the radius within which to sample
 * \param samples the number of pixels sampled
 * \param image_data image within which to draw for debugging purposes
 * \param draw_cell Set to true if the cell is to be drawn for debugging
 * \param full_sample whether to sample all cell pixels
 * \return number of white (occupied) pixels
 */
static int cell_sample_ring(const unsigned char mono_img[],
                            const int image_width, const int image_height,
                            const int x, const int y, const int sampling_radius,
                            int * samples,
                            unsigned char image_data[],
                            const bool draw_cell,
                            const bool full_sample)
{
    int sample_x, sample_y, n1, n2, hits = 0;
    int tx = x - sampling_radius;
    int ty = y - sampling_radius;
    int bx = x + sampling_radius;
    int by = y + sampling_radius;

    /* for computational efficiency we actually sample a square shape */
    if (tx < 0) tx = 0;
    if (ty < 0) ty = 0;
    if (bx >= image_width-1) bx = image_width-1;
    if (by >= image_height-1) by = image_height-1;

    *samples = 0;

    /* horizontal sides of the square */
    n1 = ty*image_width + tx;
    n2 = by*image_width + tx;
    for (sample_x = tx; sample_x <= bx; sample_x++, n1++, n2++) {
        if (mono_img[n1] > 0) {
            hits++;
            if (draw_cell) {
                image_data[n1*3] = 0;
                image_data[n1*3+1] = 255;
                image_data[n1*3+2] = 0;
            }
            if (!full_sample) return hits;
        }
        if (mono_img[n2] > 0) {
            hits++;
            if (draw_cell) {
                image_data[n1*3] = 0;
                image_data[n1*3+1] = 255;
                image_data[n1*3+2] = 0;
            }
            if (!full_sample) return hits;
        }
        *samples = *samples + 1;
    }

    /* vertical sides of the square */
    for (sample_y = ty; sample_y <= by; sample_y++) {
        n1 = sample_y*image_width + tx;
        if (mono_img[n1] > 0) {
            hits++;
            if (draw_cell) {
                image_data[n1*3] = 0;
                image_data[n1*3+1] = 255;
                image_data[n1*3+2] = 0;
            }
            if (!full_sample) return hits;
        }
        n1 = sample_y*image_width + bx;
        if (mono_img[n1] > 0) {
            hits++;
            if (draw_cell) {
                image_data[n1*3] = 0;
                image_data[n1*3+1] = 255;
                image_data[n1*3+2] = 0;
            }
            if (!full_sample) return hits;
        }
        *samples = *samples + 1;
    }

    return hits;
}

/**
 * \brief returns a probability that a given perimeter side described by a
 *        line is the timing border at a given frequency
 * \param mono_img mono image array
 * \param width width of the image
 * \param height height of the image
 * \param tx start x coordinate for the perimeter side
 * \param ty start y coordinate for the perimeter side
 * \param bx end x coordinate for the perimeter side
 * \param by end y coordinate for the perimeter side
 * \param frequency the timing border frequency to be checked
 * \param sampling_radius radius of pixels to be checked at each location in the frequency
 * \param debug set to true if in debug mode
 * \param image_data colour image array
 * \param debug_frequency set to 1 to show the pixels being checked within the colour image
 * \param sampling pattern The cell sampling pattern, solid or ring
 * \return probability that a timing border exists at this frequency
 */
static int get_timing_prob_side(unsigned char mono_img[],
                                int width, int height,
                                float tx, float ty,
                                float bx, float by,
                                int frequency,
                                int sampling_radius,
                                const bool debug,
                                unsigned char image_data[],
                                int debug_frequency,
                                unsigned char sampling_pattern)
{
    float dx = bx - tx;
    float dy = by - ty;
    int i, x, y, expected, prob=0, samples=0;
    int cell_prob, previous_cell_prob=0;
    bool draw_cell;

    for (i = 0; i < frequency; i++) {
        expected = (i % 2) * 255;
        x = (int)(tx + (((float)i + 0.5f) * dx / (float)frequency));
        y = (int)(ty + (((float)i + 0.5f) * dy / (float)frequency));
        cell_prob = 0;

        draw_cell = false;
        if ((debug) && (frequency == debug_frequency)) {
            draw_cell = true;
        }

        /* sample pixels around (x,y) */
        if (sampling_pattern == SAMPLING_PATTERN_SOLID) {
            cell_prob = cell_sample_solid(mono_img,
                                          width, height,
                                          x, y, sampling_radius,
                                          &samples,
                                          image_data, draw_cell,
                                          true);
        }
        else {
            cell_prob = cell_sample_ring(mono_img,
                                         width, height,
                                         x, y, sampling_radius,
                                         &samples,
                                         image_data, draw_cell,
                                         true);
        }
        if (expected == 0) cell_prob = samples - cell_prob;

        prob += cell_prob*previous_cell_prob;
        previous_cell_prob = cell_prob;
    }

    if (samples == 0) return 0;
    return (int)(prob * 5000 / (samples*frequency));
}

/**
 * \brief returns a probability in the range 0-10000 for the existence of
 *        timing border at the given frequency.
 *        Here we check three corners - an "L" shape - which the timing borders
 *        are expected to appear in
 * \param mono_img mono image array
 * \param width width of the image
 * \param height height of the image
 * \param corner_x x coordinate of the corner to be checked (mid point of the "L" shape)
 * \param corner_y y coordinate of the corner to be checked (mid point of the "L" shape)
 * \param prev_corner_x x coordinate of the previous corner to be checked
 *                      (first point of the "L" shape)
 * \param prev_corner_y y coordinate of the previous corner to be checked
 *                      (first point of the "L" shape)
 * \param next_corner_x x coordinate of the next corner to be checked
 *                      (last point of the "L" shape)
 * \param next_corner_y y coordinate of the next corner to be checked
 *                      (last point of the "L" shape)
 * \param frequency the timing border frequency to be checked
 * \param frequency2 the second timing border frequency to be checked
 * \param sampling_radius radius of pixels to be checked at each location in the frequency
 * \param debug set to true if in debug mode
 * \param image_data colour image array
 * \param debug_frequency set to 1 to show the pixels being checked within the colour image
 * \return probability that the given corner is the timing border
 */
static int get_timing_prob(unsigned char mono_img[],
                           int width, int height,
                           float corner_x, float corner_y,
                           float prev_corner_x, float prev_corner_y,
                           float next_corner_x, float next_corner_y,
                           int frequency, int frequency_shortest,
                           int sampling_radius,
                           const bool debug,
                           unsigned char image_data[],
                           int debug_frequency)
{
    int frequency1 = frequency;
    int frequency2 = frequency;

    if (frequency_shortest < frequency) {
        /* rectangular shape */
        float dx1 = corner_x - prev_corner_x;
        float dy1 = corner_y - prev_corner_y;
        float dist1_sqr = dx1*dx1 + dy1*dy1;
        float dx2 = corner_x - next_corner_x;
        float dy2 = corner_y - next_corner_y;
        float dist2_sqr = dx2*dx2 + dy2*dy2;
        if (dist1_sqr > dist2_sqr) {
            frequency1 = frequency;
            frequency2 = frequency_shortest;
        }
        else {
            frequency1 = frequency_shortest;
            frequency2 = frequency;
        }
    }

    int prob = 0;
    for (unsigned char sampling_pattern = SAMPLING_PATTERN_SOLID;
            sampling_pattern <= SAMPLING_PATTERN_RING; sampling_pattern++) {
        prob += get_timing_prob_side(mono_img, width, height,
                                     corner_x, corner_y,
                                     prev_corner_x, prev_corner_y,
                                     frequency1, sampling_radius,
                                     debug, image_data,
                                     debug_frequency,
                                     sampling_pattern);
        prob += get_timing_prob_side(mono_img, width, height,
                                     corner_x, corner_y,
                                     next_corner_x, next_corner_y,
                                     frequency2, sampling_radius,
                                     debug, image_data,
                                     debug_frequency,
                                     sampling_pattern);
    }
    return prob;
}

/**
 * \brief detects the timing border for a square NxN datamatrix
 * \param mono_img mono image array
 * \param width width of the image
 * \param height height of the image
 * \param minimum_grid_dimension minimum grid dimension
 * \param maximum_grid_dimension maximum grid dimension
 * \param perimeter_x0 first perimeter x coord
 * \param perimeter_y0 first perimeter y coord
 * \param perimeter_x1 second perimeter x coord
 * \param perimeter_y1 second perimeter y coord
 * \param perimeter_x2 third perimeter x coord
 * \param perimeter_y2 third perimeter y coord
 * \param perimeter_x3 fourth perimeter x coord
 * \param perimeter_y3 fourth perimeter y coord
 * \param threshold minimum threshold for probable timing border
 * \param side_length length of perimeter sides in the square
 * \param sampling_radius radius of pixels to be checked at each location in the frequency
 * \param debug set to true if in debug mode
 * \param image_data colour image array
 * \param debug_frequency set to 1 to show the pixels being checked within the colour image
 * \return the most likely timing border frequency
 */
static int detect_timing_pattern_square(unsigned char mono_img[],
                                        int width, int height,
                                        int minimum_grid_dimension,
                                        int maximum_grid_dimension,
                                        float perimeter_x0, float perimeter_y0,
                                        float perimeter_x1, float perimeter_y1,
                                        float perimeter_x2, float perimeter_y2,
                                        float perimeter_x3, float perimeter_y3,
                                        int threshold, float side_length,
                                        int sampling_radius,
                                        const bool debug,
                                        unsigned char image_data[],
                                        int debug_frequency)
{
    float pitch, half_pitch, centre_x, centre_y, vertex_x, vertex_y, dx, dy;
    int side, corner, index, freq, prob, max_prob=0, probable_frequency=-1;
    float timing_perimeter_x0, timing_perimeter_y0;
    float timing_perimeter_x1, timing_perimeter_y1;
    float timing_perimeter_x2, timing_perimeter_y2;
    float timing_perimeter_x3, timing_perimeter_y3;
    float x0, y0, x1, y1, x2, y2, fraction;
    const int * valid_squares = get_valid_squares();

    get_centroid(perimeter_x0, perimeter_y0,
                 perimeter_x1, perimeter_y1,
                 perimeter_x2, perimeter_y2,
                 perimeter_x3, perimeter_y3,
                 &centre_x, &centre_y);

    for (index = 0; index < NO_OF_VALID_SQUARES; index++) {
        freq = valid_squares[index];
        if ((freq < minimum_grid_dimension) ||
                (freq > maximum_grid_dimension)) continue;
        pitch = side_length / (float)freq;
        half_pitch = pitch / 2;
        /* make a shrunken perimeter half the pitch smaller */
        for (side = 0; side < 4; side++) {
            switch(side) {
            case 0: {
                vertex_x = perimeter_x0;
                vertex_y = perimeter_y0;
                break;
            }
            case 1: {
                vertex_x = perimeter_x1;
                vertex_y = perimeter_y1;
                break;
            }
            case 2: {
                vertex_x = perimeter_x2;
                vertex_y = perimeter_y2;
                break;
            }
            case 3: {
                vertex_x = perimeter_x3;
                vertex_y = perimeter_y3;
                break;
            }
            }
            dx = vertex_x - centre_x;
            dy = vertex_y - centre_y;
            fraction = half_pitch / HYPOT(dx, dy);
            switch(side) {
            case 0: {
                timing_perimeter_x0 = vertex_x - (dx*fraction);
                timing_perimeter_y0 = vertex_y - (dy*fraction);
                break;
            }
            case 1: {
                timing_perimeter_x1 = vertex_x - (dx*fraction);
                timing_perimeter_y1 = vertex_y - (dy*fraction);
                break;
            }
            case 2: {
                timing_perimeter_x2 = vertex_x - (dx*fraction);
                timing_perimeter_y2 = vertex_y - (dy*fraction);
                break;
            }
            case 3: {
                timing_perimeter_x3 = vertex_x - (dx*fraction);
                timing_perimeter_y3 = vertex_y - (dy*fraction);
                break;
            }
            }
        }
        /* test each corner for a timing pattern */
        for (corner = 0; corner < 4; corner++) {
            switch(corner) {
            case 0: {
                x0 = timing_perimeter_x3;
                y0 = timing_perimeter_y3;
                x1 = timing_perimeter_x0;
                y1 = timing_perimeter_y0;
                x2 = timing_perimeter_x1;
                y2 = timing_perimeter_y1;
                break;
            }
            case 1: {
                x0 = timing_perimeter_x0;
                y0 = timing_perimeter_y0;
                x1 = timing_perimeter_x1;
                y1 = timing_perimeter_y1;
                x2 = timing_perimeter_x2;
                y2 = timing_perimeter_y2;
                break;
            }
            case 2: {
                x0 = timing_perimeter_x1;
                y0 = timing_perimeter_y1;
                x1 = timing_perimeter_x2;
                y1 = timing_perimeter_y2;
                x2 = timing_perimeter_x3;
                y2 = timing_perimeter_y3;
                break;
            }
            case 3: {
                x0 = timing_perimeter_x2;
                y0 = timing_perimeter_y2;
                x1 = timing_perimeter_x3;
                y1 = timing_perimeter_y3;
                x2 = timing_perimeter_x0;
                y2 = timing_perimeter_y0;
                break;
            }
            }
            prob = get_timing_prob(mono_img, width, height,
                                   x1, y1, x0, y0, x2, y2,
                                   freq, freq, sampling_radius,
                                   debug, image_data,
                                   debug_frequency);
            if ((prob > threshold) && (prob > max_prob)) {
                max_prob = prob;
                probable_frequency = freq;
            }
        }
    }
    return probable_frequency;
}

/**
 * \brief detects the timing border for a rectangular datamatrix
 * \param mono_img mono image array
 * \param width width of the image
 * \param height height of the image
 * \param minimum_grid_dimension minimum grid dimension
 * \param maximum_grid_dimension maximum grid dimension
 * \param perimeter_x0 first perimeter x coord
 * \param perimeter_y0 first perimeter y coord
 * \param perimeter_x1 second perimeter x coord
 * \param perimeter_y1 second perimeter y coord
 * \param perimeter_x2 third perimeter x coord
 * \param perimeter_y2 third perimeter y coord
 * \param perimeter_x3 fourth perimeter x coord
 * \param perimeter_y3 fourth perimeter y coord
 * \param threshold minimum threshold for probable timing border
 * \param side_length length of perimeter sides in the square
 * \param sampling_radius radius of pixels to be checked at each location in the frequency
 * \param debug set to true if in debug mode
 * \param image_data colour image array
 * \param debug_frequency set to 1 to show the pixels being checked within the colour image
 * \return the most likely timing border frequency
 */
static int detect_timing_pattern_rectangular(unsigned char mono_img[],
        const int width, const int height,
        const int minimum_grid_dimension,
        const int maximum_grid_dimension,
        const float perimeter_x0,
        const float perimeter_y0,
        const float perimeter_x1,
        const float perimeter_y1,
        const float perimeter_x2,
        const float perimeter_y2,
        const float perimeter_x3,
        const float perimeter_y3,
        const int threshold, const float side_length,
        const int sampling_radius,
        const bool debug,
        unsigned char image_data[],
        const int debug_frequency)
{
    float pitch, half_pitch, centre_x, centre_y, vertex_x, vertex_y, dx, dy;
    int side, corner, index, freq, freq_shortest, prob, max_prob=0;
    int probable_frequency=-1;
    float timing_perimeter_x0, timing_perimeter_y0;
    float timing_perimeter_x1, timing_perimeter_y1;
    float timing_perimeter_x2, timing_perimeter_y2;
    float timing_perimeter_x3, timing_perimeter_y3;
    float x0, y0, x1, y1, x2, y2, fraction;
    const int * valid_rectangles = get_valid_rectangles();

    get_centroid(perimeter_x0, perimeter_y0,
                 perimeter_x1, perimeter_y1,
                 perimeter_x2, perimeter_y2,
                 perimeter_x3, perimeter_y3,
                 &centre_x, &centre_y);

    for (index = 0; index < NO_OF_VALID_RECTANGLES; index++) {
        /* frequency of the longest side */
        freq = valid_rectangles[index*2+1];
        if ((freq < minimum_grid_dimension) ||
                (freq > maximum_grid_dimension)) continue;
        freq_shortest = valid_rectangles[index*2];
        pitch = side_length / (float)freq;
        half_pitch = pitch / 2;
        /* make a shrunken perimeter half the pitch smaller */
        for (side = 0; side < 4; side++) {
            switch(side) {
            case 0: {
                vertex_x = perimeter_x0;
                vertex_y = perimeter_y0;
                break;
            }
            case 1: {
                vertex_x = perimeter_x1;
                vertex_y = perimeter_y1;
                break;
            }
            case 2: {
                vertex_x = perimeter_x2;
                vertex_y = perimeter_y2;
                break;
            }
            case 3: {
                vertex_x = perimeter_x3;
                vertex_y = perimeter_y3;
                break;
            }
            }
            dx = vertex_x - centre_x;
            dy = vertex_y - centre_y;
            fraction = half_pitch / HYPOT(dx, dy);
            switch(side) {
            case 0: {
                timing_perimeter_x0 = vertex_x - (dx*fraction);
                timing_perimeter_y0 = vertex_y - (dy*fraction);
                break;
            }
            case 1: {
                timing_perimeter_x1 = vertex_x - (dx*fraction);
                timing_perimeter_y1 = vertex_y - (dy*fraction);
                break;
            }
            case 2: {
                timing_perimeter_x2 = vertex_x - (dx*fraction);
                timing_perimeter_y2 = vertex_y - (dy*fraction);
                break;
            }
            case 3: {
                timing_perimeter_x3 = vertex_x - (dx*fraction);
                timing_perimeter_y3 = vertex_y - (dy*fraction);
                break;
            }
            }
        }
        /* test each corner for a timing pattern */
        for (corner = 0; corner < 4; corner++) {
            switch(corner) {
            case 0: {
                x0 = timing_perimeter_x3;
                y0 = timing_perimeter_y3;
                x1 = timing_perimeter_x0;
                y1 = timing_perimeter_y0;
                x2 = timing_perimeter_x1;
                y2 = timing_perimeter_y1;
                break;
            }
            case 1: {
                x0 = timing_perimeter_x0;
                y0 = timing_perimeter_y0;
                x1 = timing_perimeter_x1;
                y1 = timing_perimeter_y1;
                x2 = timing_perimeter_x2;
                y2 = timing_perimeter_y2;
                break;
            }
            case 2: {
                x0 = timing_perimeter_x1;
                y0 = timing_perimeter_y1;
                x1 = timing_perimeter_x2;
                y1 = timing_perimeter_y2;
                x2 = timing_perimeter_x3;
                y2 = timing_perimeter_y3;
                break;
            }
            case 3: {
                x0 = timing_perimeter_x2;
                y0 = timing_perimeter_y2;
                x1 = timing_perimeter_x3;
                y1 = timing_perimeter_y3;
                x2 = timing_perimeter_x0;
                y2 = timing_perimeter_y0;
                break;
            }
            }
            prob = get_timing_prob(mono_img, width, height,
                                   x1, y1, x0, y0, x2, y2,
                                   freq, freq_shortest, sampling_radius,
                                   debug, image_data,
                                   debug_frequency);
            if ((prob > threshold) && (prob > max_prob)) {
                max_prob = prob;
                probable_frequency = freq;
            }
        }
    }
    return probable_frequency;
}

/**
 * \brief returns the probable frequency of the timing border
 * \param mono_img mono image array
 * \param width width of the image
 * \param height height of the image
 * \param minimum_grid_dimension minimum grid dimension
 * \param maximum_grid_dimension maximum grid dimension
 * \param perimeter_x0 first perimeter x coord
 * \param perimeter_y0 first perimeter y coord
 * \param perimeter_x1 second perimeter x coord
 * \param perimeter_y1 second perimeter y coord
 * \param perimeter_x2 third perimeter x coord
 * \param perimeter_y2 third perimeter y coord
 * \param perimeter_x3 fourth perimeter x coord
 * \param perimeter_y3 fourth perimeter y coord
 * \param sampling_radius radius of pixels to be checked at each location in the frequency
 * \param debug set to true if in debug mode
 * \param image_data colour image array
 * \param debug_frequency set to 1 to show the pixels being checked within the colour image
 * \return the most likely timing border frequency
 */
int detect_timing_pattern(unsigned char mono_img[],
                          const int width, const int height,
                          const int minimum_grid_dimension,
                          const int maximum_grid_dimension,
                          const float perimeter_x0, const float perimeter_y0,
                          const float perimeter_x1, const float perimeter_y1,
                          const float perimeter_x2, const float perimeter_y2,
                          const float perimeter_x3, const float perimeter_y3,
                          const int sampling_radius,
                          const bool debug,
                          unsigned char image_data[],
                          const int debug_frequency)
{
    int threshold = 0;
    float longest_side = get_longest_side(perimeter_x0, perimeter_y0,
                                          perimeter_x1, perimeter_y1,
                                          perimeter_x2, perimeter_y2,
                                          perimeter_x3, perimeter_y3);
    float shortest_side = get_longest_side(perimeter_x0, perimeter_y0,
                                           perimeter_x1, perimeter_y1,
                                           perimeter_x2, perimeter_y2,
                                           perimeter_x3, perimeter_y3);
    if (longest_side < 1) return -1;
    float aspect_ratio = shortest_side * 100 / longest_side;
    if ((aspect_ratio > 90) && (aspect_ratio < 110)) {
        /* square */
        return detect_timing_pattern_square(mono_img, width, height,
                                            minimum_grid_dimension,
                                            maximum_grid_dimension,
                                            perimeter_x0, perimeter_y0,
                                            perimeter_x1, perimeter_y1,
                                            perimeter_x2, perimeter_y2,
                                            perimeter_x3, perimeter_y3,
                                            threshold, longest_side,
                                            sampling_radius,
                                            debug, image_data,
                                            debug_frequency);
    }
    else {
        /* rectangle */
        return detect_timing_pattern_rectangular(mono_img, width, height,
                minimum_grid_dimension,
                maximum_grid_dimension,
                perimeter_x0, perimeter_y0,
                perimeter_x1, perimeter_y1,
                perimeter_x2, perimeter_y2,
                perimeter_x3, perimeter_y3,
                threshold, longest_side,
                sampling_radius,
                debug, image_data,
                debug_frequency);
    }
    return -1;
}

/**
 * \brief fills in any missing fixed pattern after orientation
 * \param grid grid object
 */
static void complete_fixed_pattern(struct grid_2d * grid)
{
    int grid_x, grid_y;
    bool expected;
    int damage=0, timing_border_damage=0;
    int fixed_pattern_cells=0;
    int timing_border_cells=0;

    /* solid border */
    for (grid_y = grid->dimension_y-1; grid_y >= 0; grid_y--) {
        if (!grid->occupancy[0][grid_y]) damage++;
        grid->occupancy[0][grid_y] = true;
        fixed_pattern_cells++;
    }
    for (grid_x = grid->dimension_x-1; grid_x >= 0; grid_x--) {
        if (!grid->occupancy[grid_x][grid->dimension_y-1]) damage++;
        grid->occupancy[grid_x][grid->dimension_y-1] = true;
        fixed_pattern_cells++;
    }

    /* timing border */
    for (grid_y = grid->dimension_y-1; grid_y >= 0; grid_y--) {
        expected = false;
        if (grid_y % 2 == 1) expected = true;
        if (grid->occupancy[grid->dimension_x-1][grid_y] != expected) {
            damage++;
            timing_border_damage++;
        }
        grid->occupancy[grid->dimension_x-1][grid_y] = expected;
        fixed_pattern_cells++;
        timing_border_cells++;
    }
    for (grid_x = grid->dimension_x-1; grid_x >= 0; grid_x--) {
        expected = false;
        if (1 - (grid_x % 2) == 1) expected = true;
        if (grid->occupancy[grid_x][0] != expected) {
            damage++;
            timing_border_damage++;
        }
        grid->occupancy[grid_x][0] = expected;
        fixed_pattern_cells++;
        timing_border_cells++;
    }

    /* QUALITY METRIC: fixed pattern damage as a percentage */
    grid->fixed_pattern_damage =
        (unsigned char)(damage * 100 / fixed_pattern_cells);
    /* QUALITY METRIC: clock track regularity as a percentage */
    grid->clock_track_regularity =
        (unsigned char)(timing_border_damage*100/timing_border_cells);
}

/**
 * \brief square grids can have ambiguous orientation, so rotating sometimes
 *        achieves a decode
 * \param grid grid object
 */
void rotate_square_grid(struct grid_2d * grid)
{
    int grid_x, grid_y, grid_y2;

    if ((grid->dimension_x != grid->dimension_y)) return;

    for (grid_y = grid->dimension_y-1; grid_y >= 0; grid_y--) {
        grid_y2 = grid->dimension_y-1-grid_y;
        for (grid_x = grid->dimension_x-1; grid_x >= 0; grid_x--) {
            grid->occupancy_buffer[grid_x][grid_y] = grid->occupancy[grid_x][grid_y2];
            grid->damage_buffer[grid_y*grid->dimension_x + grid_x] =
                grid->damage[grid_y2*grid->dimension_x + grid_x];
        }
    }

    for (grid_y = grid->dimension_y-1; grid_y >= 0; grid_y--) {
        grid_y2 = grid->dimension_y-1-grid_y;
        for (grid_x = grid->dimension_x-1; grid_x >= 0; grid_x--) {
            grid->occupancy[grid_x][grid_y2] = grid->occupancy_buffer[grid_y][grid_x];
            grid->damage[grid_y2*grid->dimension_x + grid_x] =
                grid->damage_buffer[grid_x*grid->dimension_x + grid_y];
        }
    }
    grid->rotated = true;
}

/**
 * \brief flips and/or mirrors the grid to get it into a standard orientation for decoding
 * \param grid grid object
 */
static void orient_grid(struct grid_2d * grid)
{
    int n, n2, grid_x, grid_y, left_hits=0, right_hits=0, top_hits=0, bottom_hits=0;
    bool * temp;

    /* keep a copy of the original damage pattern for use when displaying
       damage in an image */
    for (grid_y = 0; grid_y < grid->dimension_y; grid_y++) {
        n = grid_y * grid->dimension_x;
        for (grid_x = 0; grid_x < grid->dimension_x; grid_x++, n++) {
            grid->original_damage[n] = grid->damage[n];
        }
    }

    for (grid_y = 0; grid_y < grid->dimension_y; grid_y++) {
        if (grid->occupancy[0][grid_y]) left_hits++;
        if (grid->occupancy[grid->dimension_x-1][grid_y]) right_hits++;
    }
    if (right_hits > left_hits) {
        /* mirror */
        grid->mirrored = true;
        temp = (bool*)safemalloc((size_t)grid->dimension_x *
                                 sizeof(bool));
        if (temp != nullptr) {
            /* mirror occupancy */
            for (grid_y = 0; grid_y < grid->dimension_y; grid_y++) {
                for (grid_x = 0; grid_x < grid->dimension_x; grid_x++) {
                    temp[grid_x] = grid->occupancy[grid_x][grid_y];
                }
                n2 = grid->dimension_x - 1;
                for (grid_x = 0; grid_x < grid->dimension_x; grid_x++, n2--) {
                    grid->occupancy[grid_x][grid_y] = temp[n2];
                }
            }
            /* mirror damage */
            for (grid_y = 0; grid_y < grid->dimension_y; grid_y++) {
                n = grid_y * grid->dimension_x;
                for (grid_x = 0; grid_x < grid->dimension_x; grid_x++, n++) {
                    temp[grid_x] = grid->damage[n];
                }
                n = grid_y * grid->dimension_x;
                n2 = grid->dimension_x - 1;
                for (grid_x = 0; grid_x < grid->dimension_x; grid_x++, n++, n2--) {
                    grid->damage[n] = temp[n2];
                }
            }
            free(temp);
        }
    }

    for (grid_x = 0; grid_x < grid->dimension_x; grid_x++) {
        if (grid->occupancy[grid_x][0]) top_hits++;
        if (grid->occupancy[grid_x][grid->dimension_y-1]) bottom_hits++;
    }
    if (top_hits > bottom_hits) {
        /* flip */
        grid->flipped = true;
        temp = (bool*)safemalloc((size_t)grid->dimension_y *
                                 sizeof(bool));
        if (temp != nullptr) {
            /* flip occupancy */
            for (grid_x = 0; grid_x < grid->dimension_x; grid_x++) {
                for (grid_y = 0; grid_y < grid->dimension_y; grid_y++) {
                    temp[grid_y] = grid->occupancy[grid_x][grid_y];
                }
                n2 = grid->dimension_y - 1;
                for (grid_y = 0; grid_y < grid->dimension_y; grid_y++, n2--) {
                    grid->occupancy[grid_x][grid_y] = temp[n2];
                }
            }
            /* flip damage */
            for (grid_x = 0; grid_x < grid->dimension_x; grid_x++) {
                for (grid_y = 0; grid_y < grid->dimension_y; grid_y++) {
                    n = grid_y*grid->dimension_x + grid_x;
                    temp[grid_y] = grid->damage[n];
                }
                for (grid_y = 0; grid_y < grid->dimension_y; grid_y++) {
                    n = grid_y*grid->dimension_x + grid_x;
                    grid->damage[n] = temp[grid->dimension_y - 1 - grid_y];
                }
            }
            free(temp);
        }
    }
}

/**
 * \brief creates a grid object with various arrays used for decoding
 * \param dimension_x x dimension of the grid
 * \param dimension_y y dimension of the grid
 * \param grid grid object
 */
static void create_grid_base(const int dimension_x, const int dimension_y,
                             struct grid_2d * grid)
{
    /* m_NN */
    const int max_bits = 256;
    int grid_x;

    grid->dimension_x = dimension_x;
    grid->dimension_y = dimension_y;

    /* orientation of the occupancy/damage arrays */
    grid->rotated = false;
    grid->mirrored = false;
    grid->flipped = false;

    /* percent of fixed pattern damage */
    grid->fixed_pattern_damage = 0;

    /* not a GS1 datamatrix */
    grid->gs1_datamatrix = false;

    /* generate the grid cells and initialise them to zero */
    grid->occupancy = (bool**)safemalloc((size_t)dimension_x *
                                         sizeof(bool*));
    for (grid_x = 0; grid_x < dimension_x; grid_x++) {
        grid->occupancy[grid_x] =
            (bool *)safemalloc((size_t)dimension_y *
                               sizeof(bool));
        memset(grid->occupancy[grid_x], false,
               (size_t)dimension_y * sizeof(unsigned char));
    }

    /* generate the grid buffer cells and initialise them to zero */
    grid->occupancy_buffer =
        (bool**)safemalloc((size_t)dimension_x * sizeof(bool*));
    for (grid_x = 0; grid_x < dimension_x; grid_x++) {
        grid->occupancy_buffer[grid_x] =
            (bool *)safemalloc((size_t)dimension_y * sizeof(bool));
        memset(grid->occupancy_buffer[grid_x], false,
               (size_t)dimension_y * sizeof(bool));
    }

    /* generate the damaged cells and initialise them to zero */
    grid->damage = (unsigned char*)safemalloc((size_t)(dimension_x * dimension_x) *
                   sizeof(unsigned char));
    memset(grid->damage, 0,
           (size_t)(dimension_x * dimension_y) * sizeof(unsigned char));

    /* generate original damaged cells for use when drawing damage in an image */
    grid->original_damage = (unsigned char*)safemalloc((size_t)(dimension_x *
                            dimension_x) *
                            sizeof(unsigned char));
    memset(grid->original_damage, 0,
           (size_t)(dimension_x * dimension_y) * sizeof(unsigned char));

    /* generate the damaged cells buffer and initialise them to zero */
    grid->damage_buffer = (unsigned char*)safemalloc((size_t)(dimension_x *
                          dimension_x) *
                          sizeof(unsigned char));
    memset(grid->damage_buffer, 0,
           (size_t)(dimension_x * dimension_y) * sizeof(unsigned char));

    /* erasures */
    grid->erasures = (int*)safemalloc((size_t)(MAX_GRID_DIMENSION *
                                      MAX_GRID_DIMENSION) * sizeof(int));

    /* codeword array, cleared to zero */
    grid->codeword = (unsigned char*)safemalloc((size_t)MAX_CODEWORDS *
                     sizeof(unsigned char));
    memset(grid->codeword, 0, (size_t)MAX_CODEWORDS * sizeof(unsigned char));

    /* codeword pattern array, cleared to zero */
    grid->codeword_pattern = (int**)safemalloc((size_t)dimension_x * sizeof(int*));
    for (grid_x = 0; grid_x < dimension_x; grid_x++) {
        grid->codeword_pattern[grid_x] =
            (int *)safemalloc((size_t)dimension_y * sizeof(int));
        memset(grid->codeword_pattern[grid_x], 0,
               (size_t)dimension_y * sizeof(int));
    }

    grid->corrected_codewords =
        (unsigned char*)safemalloc((size_t)MAX_CODEWORDS * sizeof(unsigned char));
    memset(grid->corrected_codewords, 0,
           (size_t)MAX_CODEWORDS * sizeof(unsigned char));

    grid->data_bytes = (unsigned char*)safemalloc((size_t)8 * sizeof(unsigned char));

    grid->m_Pp = (int*)safemalloc((size_t)max_bits * sizeof(int));

    /* index->polynomial form conversion table */
    grid->m_alpha_to = (int*)safemalloc((size_t)max_bits * sizeof(int));

    /* Polynomial->index form conversion table */
    grid->m_index_of = (int*)safemalloc((size_t)max_bits * sizeof(int));

    /* Generator polynomial g(x)  index form */
    grid->m_Gg = (int*)safemalloc((size_t)max_bits * sizeof(int));

    grid->m_taltab = (unsigned char*)safemalloc((size_t)max_bits *
                     sizeof(unsigned char));

    grid->m_tal1tab = (unsigned char*)safemalloc((size_t)max_bits *
                      sizeof(unsigned char));

    grid->data = (int*)safemalloc((size_t)max_bits * sizeof(int));

    grid->lambda = (int*)safemalloc((size_t)max_bits * sizeof(int));

    grid->s = (int*)safemalloc((size_t)max_bits * sizeof(int));

    grid->b = (int*)safemalloc((size_t)max_bits * sizeof(int));

    grid->t = (int*)safemalloc((size_t)max_bits * sizeof(int));

    grid->omega = (int*)safemalloc((size_t)max_bits * sizeof(int));

    grid->root = (int*)safemalloc((size_t)max_bits * sizeof(int));

    grid->reg = (int*)safemalloc((size_t)max_bits * sizeof(int));

    grid->loc = (int*)safemalloc((size_t)max_bits * sizeof(int));
}

/**
 * \brief create a grid from an occupancy pattern.
 *        This is used by unit testing
 * \param dimension_x x dimension of the grid
 * \param dimension_y y dimension of the grid
 * \param grid grid object
 * \param occupancy grid occupancy array of boolean values to be inserted
 */
void create_grid_from_pattern(const int dimension_x, const int dimension_y,
                              struct grid_2d * grid,
                              const bool occupancy[])
{
    int grid_x, grid_y;

    create_grid_base(dimension_x, dimension_y, grid);

    for (grid_y = 0; grid_y < grid->dimension_y; grid_y++) {
        for (grid_x = 0; grid_x < grid->dimension_x; grid_x++) {
            grid->occupancy[grid_x][grid_y] = occupancy[grid_y*dimension_x + grid_x];
        }
    }
    orient_grid(grid);
    complete_fixed_pattern(grid);
}

/**
 * \brief create a grid from an occupancy pattern.
 *        This is used by unit testing
 * \param dimension_x x dimension of the grid
 * \param dimension_y y dimension of the grid
 * \param grid grid object
 * \param occupancy grid occupancy array of 0 and 1 values to be inserted
 */
void create_grid_from_test_pattern(const int dimension_x, const int dimension_y,
                                   struct grid_2d * grid,
                                   const unsigned char occupancy[])
{
    int grid_x, grid_y;

    create_grid_base(dimension_x, dimension_y, grid);

    for (grid_y = 0; grid_y < grid->dimension_y; grid_y++) {
        for (grid_x = 0; grid_x < grid->dimension_x; grid_x++) {
            grid->occupancy[grid_x][grid_y] = false;
            if (occupancy[grid_y*dimension_x + grid_x] == 1) {
                grid->occupancy[grid_x][grid_y] = true;
            }
        }
    }
    orient_grid(grid);
    complete_fixed_pattern(grid);
}

/**
 * \brief create a new grid with the given dimensions
 * \param dimension_x x dimension of the grid
 * \param dimension_y y dimension of the grid
 * \param perimeter_x0 first perimeter x coord
 * \param perimeter_y0 first perimeter y coord
 * \param perimeter_x1 second perimeter x coord
 * \param perimeter_y1 second perimeter y coord
 * \param perimeter_x2 third perimeter x coord
 * \param perimeter_y2 third perimeter y coord
 * \param perimeter_x3 fourth perimeter x coord
 * \param perimeter_y3 fourth perimeter y coord
 * \param mono_img mono binary image array
 * \param width width of the image
 * \param height height of the image
 * \param sampling_radius the radius of pixels to sample for each grid cell
 * \param sampling_pattern solid or ring sampling
 * \param grid grid object
 */
void create_grid(const int dimension_x, const int dimension_y,
                 const float perimeter_x0,
                 const float perimeter_y0,
                 const float perimeter_x1,
                 const float perimeter_y1,
                 const float perimeter_x2,
                 const float perimeter_y2,
                 const float perimeter_x3,
                 const float perimeter_y3,
                 const unsigned char mono_img[],
                 const int image_width, const int image_height,
                 int sampling_radius,
                 const int sampling_pattern,
                 struct grid_2d * grid)
{
    int grid_x, grid_y, hits, samples=0;
    int occupancy_threshold, damage_threshold;
    float horizontal_dx1, horizontal_dy1, horizontal_dx2, horizontal_dy2;
    float horizontal_x1, horizontal_y1, horizontal_x2, horizontal_y2;
    float vertical_dx1, vertical_dy1, vertical_dx2, vertical_dy2;
    float vertical_x1, vertical_y1, vertical_x2, vertical_y2;
    float xi=0, yi=0, grid_pos_x, grid_pos_y, mult_x, mult_y;

    grid->perimeter.x0 = perimeter_x0;
    grid->perimeter.y0 = perimeter_y0;
    grid->perimeter.x1 = perimeter_x1;
    grid->perimeter.y1 = perimeter_y1;
    grid->perimeter.x2 = perimeter_x2;
    grid->perimeter.y2 = perimeter_y2;
    grid->perimeter.x3 = perimeter_x3;
    grid->perimeter.y3 = perimeter_y3;
    grid->dimension_x = dimension_x;
    grid->dimension_y = dimension_y;

    create_grid_base(dimension_x, dimension_y, grid);

    if (sampling_radius < 1) sampling_radius = 1;
    occupancy_threshold = 0;
    damage_threshold = occupancy_threshold;

    horizontal_dx1 = grid->perimeter.x3 - grid->perimeter.x0;
    horizontal_dy1 = grid->perimeter.y3 - grid->perimeter.y0;
    horizontal_dx2 = grid->perimeter.x2 - grid->perimeter.x1;
    horizontal_dy2 = grid->perimeter.y2 - grid->perimeter.y1;

    vertical_dx1 = grid->perimeter.x1 - grid->perimeter.x0;
    vertical_dy1 = grid->perimeter.y1 - grid->perimeter.y0;
    vertical_dx2 = grid->perimeter.x2 - grid->perimeter.x3;
    vertical_dy2 = grid->perimeter.y2 - grid->perimeter.y3;

    for (grid_y = 0; grid_y < grid->dimension_y; grid_y++) {
        /* horizontal line */
        grid_pos_y = (float)grid_y + 0.5f;
        mult_y = grid_pos_y / (float)grid->dimension_y;
        horizontal_x1 = grid->perimeter.x0 + (horizontal_dx1 * mult_y);
        horizontal_y1 = grid->perimeter.y0 + (horizontal_dy1 * mult_y);
        horizontal_x2 = grid->perimeter.x1 + (horizontal_dx2 * mult_y);
        horizontal_y2 = grid->perimeter.y1 + (horizontal_dy2 * mult_y);

        for (grid_x = 0; grid_x < grid->dimension_x; grid_x++) {
            /* vertical line */
            grid_pos_x = (float)grid_x + 0.5f;
            mult_x = grid_pos_x / (float)grid->dimension_x;
            vertical_x1 = grid->perimeter.x0 + (vertical_dx1 * mult_x);
            vertical_y1 = grid->perimeter.y0 + (vertical_dy1 * mult_x);
            vertical_x2 = grid->perimeter.x3 + (vertical_dx2 * mult_x);
            vertical_y2 = grid->perimeter.y3 + (vertical_dy2 * mult_x);
            intersection(horizontal_x1, horizontal_y1,
                         horizontal_x2, horizontal_y2,
                         vertical_x1, vertical_y1,
                         vertical_x2, vertical_y2,
                         &xi, &yi);
            if (xi != PARALLEL_LINES) {
                if (((int)xi >= 0) && ((int)yi > 0) &&
                        ((int)xi < image_width) && ((int)yi < image_height)) {
                    if (sampling_pattern == SAMPLING_PATTERN_SOLID) {
                        hits = cell_sample_solid(mono_img,
                                                 image_width, image_height,
                                                 (int)xi, (int)yi, sampling_radius,
                                                 &samples, nullptr, false, false);
                    }
                    else {
                        hits = cell_sample_ring(mono_img,
                                                image_width, image_height,
                                                (int)xi, (int)yi, sampling_radius,
                                                &samples, nullptr, false, false);
                    }
                    if (hits > occupancy_threshold) {
                        grid->occupancy[grid_x][grid_y] = true;
                    }
                    if ((hits > 0) && (hits <= damage_threshold)) {
                        grid->damage[grid_y*grid->dimension_x + grid_x] = 1;
                    }
                }
            }
        }
    }
    orient_grid(grid);
    complete_fixed_pattern(grid);
}

/**
 * \brief returns the percent of occupied cells in the grid
 * \return percent of occupied cells
 */
unsigned char get_grid_occupancy_percent(const struct grid_2d * grid)
{
    int grid_x, grid_y, hits=0;

    for (grid_y = 0; grid_y < grid->dimension_y; grid_y++) {
        for (grid_x = 0; grid_x < grid->dimension_x; grid_x++) {
            if (grid->occupancy[grid_x][grid_y]) hits++;
        }
    }
    return (unsigned char)(hits * 100 / (grid->dimension_x * grid->dimension_y));
}

/**
 * \brief frees memory for a grid object
 * \param grid grid object
 */
void free_grid(struct grid_2d * grid)
{
    int x;

    /* free the grid cells */
    for (x = 0; x < grid->dimension_x; x++) {
        free(grid->occupancy[x]);
        free(grid->occupancy_buffer[x]);
        free(grid->codeword_pattern[x]);
    }
    free(grid->occupancy);
    free(grid->occupancy_buffer);
    free(grid->original_damage);
    free(grid->damage);
    free(grid->damage_buffer);
    free(grid->erasures);
    free(grid->codeword);
    free(grid->codeword_pattern);
    free(grid->corrected_codewords);
    free(grid->data_bytes);
    free(grid->m_Pp);
    free(grid->m_index_of);
    free(grid->m_Gg);
    free(grid->m_taltab);
    free(grid->m_tal1tab);
    free(grid->m_alpha_to);
    free(grid->data);
    free(grid->lambda);
    free(grid->s);
    free(grid->b);
    free(grid->t);
    free(grid->omega);
    free(grid->root);
    free(grid->reg);
    free(grid->loc);
}

/**
 * \brief shows the grid occupancy, including any detected cell damage
 * \param grid grid object
 */
void show_grid(const struct grid_2d * grid)
{
    int n, x, y;

    printf("\n");
    for (y = 0; y < grid->dimension_y; y++) {
        n = y*grid->dimension_x;
        for (x = 0; x < grid->dimension_x; x++) {
            if (grid->damage[n+x] > 0) {
                printf("x");
            }
            else {
                if (!grid->occupancy[x][y]) {
                    printf(" ");
                }
                else {
                    printf("o");
                }
            }
        }
        printf("\n");
    }
    printf("\n");
}

/**
 * \brief shows the detected grid as an image
 * \param grid grid object
 * \param image_data image array to be shown
 * \param image_width width of the image
 * \param image_height height of the image
 * \param image_bitsperpixel Number of bits per pixel
 * \param sampling_radius the radius of pixels to sample for each grid cell
 * \param sampling_pattern solid or ring sampling
 */
void show_grid_image(struct grid_2d * grid,
                     unsigned char image_data[],
                     const int image_width, const int image_height,
                     const int image_bitsperpixel,
                     const int sampling_radius, const int sampling_pattern)
{
    int image_bytesperpixel = image_bitsperpixel/8;
    const int cross_radius = sampling_radius;
    int grid_x, grid_y, r, g, b, n;
    float grid_pos_x, grid_pos_y, xi=0, yi=0;
    float cell_width = get_cell_width(grid);
    int cell_radius = (int)(cell_width/3);

    /* show the vertical part of the "L" shape, L1 */
    if (!grid->mirrored) {
        draw_line(image_data, image_width, image_height,
                  image_bitsperpixel,
                  (int)grid->perimeter.x0, (int)grid->perimeter.y0,
                  (int)grid->perimeter.x3, (int)grid->perimeter.y3,
                  1,
                  0, 255, 0);
    }
    else {
        draw_line(image_data, image_width, image_height,
                  image_bitsperpixel,
                  (int)grid->perimeter.x1, (int)grid->perimeter.y1,
                  (int)grid->perimeter.x2, (int)grid->perimeter.y2,
                  1,
                  0, 255, 0);
    }

    /* show the horizontal part of the "L" shape, L2 */
    if (!grid->flipped) {
        draw_line(image_data, image_width, image_height,
                  image_bitsperpixel,
                  (int)grid->perimeter.x3, (int)grid->perimeter.y3,
                  (int)grid->perimeter.x2, (int)grid->perimeter.y2,
                  1,
                  0, 255, 0);
    }
    else {
        draw_line(image_data, image_width, image_height,
                  image_bitsperpixel,
                  (int)grid->perimeter.x0, (int)grid->perimeter.y0,
                  (int)grid->perimeter.x1, (int)grid->perimeter.y1,
                  1,
                  0, 255, 0);
    }

    float horizontal_dx1 = grid->perimeter.x3 - grid->perimeter.x0;
    float horizontal_dy1 = grid->perimeter.y3 - grid->perimeter.y0;
    float horizontal_dx2 = grid->perimeter.x2 - grid->perimeter.x1;
    float horizontal_dy2 = grid->perimeter.y2 - grid->perimeter.y1;

    float vertical_dx1 = grid->perimeter.x1 - grid->perimeter.x0;
    float vertical_dy1 = grid->perimeter.y1 - grid->perimeter.y0;
    float vertical_dx2 = grid->perimeter.x2 - grid->perimeter.x3;
    float vertical_dy2 = grid->perimeter.y2 - grid->perimeter.y3;

    for (grid_y = -1; grid_y <= grid->dimension_y; grid_y++) {
        /* horizontal line */
        grid_pos_y = (float)grid_y + 0.5f;
        float mult_y = grid_pos_y / (float)grid->dimension_y;
        float horizontal_x1 =
            grid->perimeter.x0 + (horizontal_dx1 * mult_y);
        float horizontal_y1 =
            grid->perimeter.y0 + (horizontal_dy1 * mult_y);
        float horizontal_x2 =
            grid->perimeter.x1 + (horizontal_dx2 * mult_y);
        float horizontal_y2 =
            grid->perimeter.y1 + (horizontal_dy2 * mult_y);

        for (grid_x = -1; grid_x <= grid->dimension_x; grid_x++) {
            /* vertical line */
            grid_pos_x = (float)grid_x + 0.5f;
            float mult_x = grid_pos_x / (float)grid->dimension_x;
            float vertical_x1 =
                grid->perimeter.x0 + (vertical_dx1 * mult_x);
            float vertical_y1 =
                grid->perimeter.y0 + (vertical_dy1 * mult_x);
            float vertical_x2 =
                grid->perimeter.x3 + (vertical_dx2 * mult_x);
            float vertical_y2 =
                grid->perimeter.y3 + (vertical_dy2 * mult_x);
            intersection(horizontal_x1, horizontal_y1,
                         horizontal_x2, horizontal_y2,
                         vertical_x1, vertical_y1,
                         vertical_x2, vertical_y2,
                         &xi, &yi);
            if (xi != PARALLEL_LINES) {
                /* dot */
                if (((int)yi >= 0) && ((int)yi < image_height) &&
                        ((int)xi >= 0) && ((int)xi < image_width)) {
                    n = (((int)yi * image_width) + (int)xi) * image_bytesperpixel;
                    if ((grid_x > -1) && (grid_x < grid->dimension_x) &&
                            (grid_y > -1) && (grid_y < grid->dimension_y)) {
                        if (grid->original_damage[grid_y*grid->dimension_x + grid_x] == 0) {
                            /* valid cell */
                            r = (int)image_data[n+2] - 30;
                            g = (int)image_data[n+1] + 30;
                            b = (int)image_data[n] - 30;
                        }
                        else {
                            /* damaged cell */
                            r = (int)image_data[n+1] + 30;
                            g = (int)image_data[n+2] - 30;
                            b = (int)image_data[n] - 30;
                        }
                    }
                    else {
                        /* quiet zone */
                        r = (int)image_data[n+1] - 30;
                        g = (int)image_data[n+2] - 30;
                        b = (int)image_data[n] + 30;
                    }
                    if (r < 0) r = 0;
                    if (r > 255) r = 255;
                    if (g < 0) g = 0;
                    if (g > 255) g = 255;
                    if (b < 0) b = 0;
                    if (b > 255) b = 255;
                    draw_dot(image_data, image_width, image_height,
                             image_bitsperpixel,
                             (int)xi, (int)yi, cell_radius, r, g, b);
                }

                if ((cross_radius > 0) &&
                        ((grid_x > -1) && (grid_x < grid->dimension_x) &&
                         (grid_y > -1) && (grid_y < grid->dimension_y))) {
                    if (sampling_pattern == SAMPLING_PATTERN_SOLID) {
                        /* solid sampling */
                        draw_line(image_data, image_width, image_height,
                                  image_bitsperpixel,
                                  (int)xi-cross_radius, (int)yi,
                                  (int)xi+cross_radius, (int)yi,
                                  1, 0, 255, 0);
                        draw_line(image_data, image_width, image_height,
                                  image_bitsperpixel,
                                  (int)xi, (int)yi-cross_radius,
                                  (int)xi, (int)yi+cross_radius,
                                  1, 0, 255, 0);
                    }
                    else {
                        /* ring sampling */
                        draw_line(image_data, image_width, image_height,
                                  image_bitsperpixel,
                                  (int)xi-cross_radius, (int)yi-cross_radius,
                                  (int)xi+cross_radius, (int)yi-cross_radius,
                                  1, 0, 255, 0);
                        draw_line(image_data, image_width, image_height,
                                  image_bitsperpixel,
                                  (int)xi-cross_radius, (int)yi+cross_radius,
                                  (int)xi+cross_radius, (int)yi+cross_radius,
                                  1, 0, 255, 0);
                        draw_line(image_data, image_width, image_height,
                                  image_bitsperpixel,
                                  (int)xi-cross_radius, (int)yi-cross_radius,
                                  (int)xi-cross_radius, (int)yi+cross_radius,
                                  1, 0, 255, 0);
                        draw_line(image_data, image_width, image_height,
                                  image_bitsperpixel,
                                  (int)xi+cross_radius, (int)yi-cross_radius,
                                  (int)xi+cross_radius, (int)yi+cross_radius,
                                  1, 0, 255, 0);
                    }
                }
            }
        }
    }
}
