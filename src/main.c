/*********************************************************************
 * Software License Agreement (GPLv3)
 *
 *  Datamatrix reader and verifier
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

#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <time.h>
#include <unistd.h>

#include "datamatrix.h"

int main(int argc, char* argv[])
{
    int i;
    unsigned char * image_data = nullptr;
    unsigned char * resized_image_data = nullptr;
    unsigned int image_width=0;
    unsigned int image_height=0;
    int image_width_int=0;
    int image_height_int=0;
    int resized_image_width=800;
    int resized_image_height=0;
    int resized_thresholded_width = 150;
    unsigned int image_bitsperpixel=0;
    int image_bitsperpixel_int=0;
    bool debug = false;
    bool csv = false;
    bool show_coords = false;
    bool json = false;
    bool yaml = false;
    bool decode_json = false;
    bool decode_yaml = false;
    int minimum_grid_dimension = MIN_GRID_DIMENSION;
    int maximum_grid_dimension = MAX_GRID_DIMENSION;
    int test_ml_threshold = 0;
    int test_erode = 0;
    int test_dilate = 0;
    int test_frequency = 0;
    bool verify = false;
    bool raw_decode = false;
    bool histogram_module_centres = false;
    int loop_incr = 2;
    int sampling_radius = 1;
    int min_segment_length = 40;
    char gs1_url[MAX_DECODE_LENGTH];
    char filename[MAX_DECODE_LENGTH];
    char decode_from_text[MAX_DECODE_STRING_LENGTH];
    char output_filename[MAX_DECODE_LENGTH];
    char grid_filename[MAX_DECODE_LENGTH];
    char histogram_filename[MAX_DECODE_LENGTH];
    char cell_shape_filename[MAX_DECODE_LENGTH];
    char report_template[MAX_DECODE_LENGTH];
    char report_filename[MAX_DECODE_LENGTH];
    char logo_filename[MAX_DECODE_LENGTH];
    char address_line1[MAX_DECODE_LENGTH];
    char address_line2[MAX_DECODE_LENGTH];
    char address_line3[MAX_DECODE_LENGTH];
    char phone[MAX_DECODE_LENGTH];
    char email[MAX_DECODE_LENGTH];
    char website[MAX_DECODE_LENGTH];
    char footer[MAX_DECODE_LENGTH];
    float aperture = 0;
    int light_nm = 670;
    int light_angle_degrees = 90;
    int darklight_sampling_step = 1;
    int max_high_pixels_percent = 13;
    int segment_join_radius = 6;
    int min_peripheral_edges = 100;

    /* only looks for squares or rectangles */
    bool is_square = false;
    bool is_rectangle = false;

    /* encoding parameters */
    char encode_text[MAX_DECODE_LENGTH];
    char encode_description[MAX_DECODE_LENGTH];
    int encode_scale = 1;
    int encode_image_width = 512;
    float coords_offset_x = 0;
    float coords_offset_y = 0;
    bool dot_char_specified = false;
    bool empty_char_specified = false;
    char dot_char[4];
    char empty_char[4];
    bool square_modules = false;
    unsigned char description_position = DESCRIPTION_BELOW;
    int character_width = 20;
    int line_spacing = 6;
    bool hibc_encoding = false;
    bool gs1_encoding = false;
    int unit_of_measure = -1;

    /* no filename specified */
    filename[0] = 0;

    /* string used for decoding a datamatrix represented as text */
    decode_from_text[0] = 0;

    /* handle piped input */
    if (!isatty(fileno(stdin))) {
        char * pipe = (char*)safemalloc((size_t)65536);
        i = 0;
        while(-1 != (pipe[i++] = (char)getchar()));
        int pipe_len = (int)strlen(pipe);
        /* potential filename? */
        if (strstr(pipe, ".png") != nullptr) {
            /* remove spurious endings */
            while ((pipe_len > 4) &&
                    (!is_letter_lower(pipe[pipe_len-1]))) {
                pipe[--pipe_len] = 0;
            }
            if (pipe_len > 4) {
                /* does the file extension look correct? */
                if (pipe_len < MAX_DECODE_LENGTH) {
                    if (ends_with(pipe, ".png")) {
                        for (i = 0; i <= pipe_len; i++) {
                            filename[i] = pipe[i];
                        }
                    }
                }
            }
        }
        else if (pipe_len < MAX_DECODE_STRING_LENGTH) {
            /* assume that this is a datamatrix represented as text */
            for (i = 0; i <= pipe_len; i++) {
                decode_from_text[i] = pipe[i];
            }
        }
        free(pipe);
    }

    /* representations for dot and space for encoded datamatrix */
    sprintf(&dot_char[0], "●");
    sprintf(&empty_char[0], " ");

    /* no verification report filename specified */
    report_filename[0] = 0;

    /* logo which appears on verification report */
    logo_filename[0] = 0;

    /* footer text on verification report */
    footer[0] = 0;

    /* text to be encoded as a datamatrix */
    encode_text[0] = 0;

    /* description shown beneath encoded datamatrix */
    encode_description[0] = 0;

    /* contact details to appear on verification report */
    address_line1[0] = 0;
    address_line2[0] = 0;
    address_line3[0] = 0;
    phone[0] = 0;
    email[0] = 0;
    website[0] = 0;
    decode_strcat(&website[0], "https://gitlab.com/bashrc2/datamatrix");

    /* default verification report template */
    report_template[0] = 0;
    decode_strcat(&report_template[0], "report_template.tex");

    /* no output or grid image by default */
    output_filename[0] = 0;
    grid_filename[0] = 0;
    histogram_filename[0] = 0;
    cell_shape_filename[0] = 0;

    /* no GS1 digital link specified */
    gs1_url[0] = 0;

    for (i = 1; i < argc; i += loop_incr) {
        loop_incr = 2;
        /* use -/option or --/option to comment out an option */
        if (strlen(argv[i]) > 2) {
            if (starts_with(argv[i], "-/") ||
                    starts_with(argv[i], "--/")) {
                /* is this a flag option? */
                if ((strcmp(argv[i],"--/squaremodules")==0) ||
                        (strcmp(argv[i],"--/raw")==0) ||
                        (strcmp(argv[i],"--/csv")==0) ||
                        (strcmp(argv[i],"--/coords")==0) ||
                        (strcmp(argv[i],"--/json")==0) ||
                        (strcmp(argv[i],"--/decodejson")==0) ||
                        (strcmp(argv[i],"--/djson")==0) ||
                        (strcmp(argv[i],"--/yaml")==0) ||
                        (strcmp(argv[i],"--/yml")==0) ||
                        (strcmp(argv[i],"--/decodeyaml")==0) ||
                        (strcmp(argv[i],"--/dyaml")==0) ||
                        (strcmp(argv[i],"--/debug")==0) ||
                        (strcmp(argv[i],"--/square")==0) ||
                        (strcmp(argv[i],"--/squaredim")==0) ||
                        (strcmp(argv[i],"--/rectangle")==0) ||
                        (strcmp(argv[i],"--/rectangular")==0) ||
                        (strcmp(argv[i],"-/h")==0) ||
                        (strcmp(argv[i],"--/help")==0) ||
                        (strcmp(argv[i],"--/histcentres")==0) ||
                        (strcmp(argv[i],"--/histcenters")==0) ||
                        (strcmp(argv[i],"--/modulecentres")==0) ||
                        (strcmp(argv[i],"--/modulecenters")==0) ||
                        (strcmp(argv[i],"--/verify")==0) ||
                        (strcmp(argv[i],"--/quality")==0) ||
                        (strcmp(argv[i],"--/verification")==0) ||
                        (strcmp(argv[i],"--/tests")==0)) {
                    loop_incr = 1;
                }
                continue;
            }
        }
        if ((strcmp(argv[i],"--version")==0) ||
                (strcmp(argv[i],"-v")==0)) {
            printf("%s\n", DATAMATRIX_VERSION_STRING);
            return 0;
        }
        if ((strcmp(argv[i],"-f")==0) ||
                (strcmp(argv[i],"--filename")==0)) {
            filename[0] = 0;
            decode_strcat(&filename[0], argv[i+1]);
        }
        if ((strcmp(argv[i],"--txt")==0) ||
                (strcmp(argv[i],"--fromstring")==0) ||
                (strcmp(argv[i],"--fromtext")==0)) {
            decode_from_text[0] = 0;
            if ((int)strlen(argv[i+1]) >= MAX_DECODE_STRING_LENGTH) {
                printf("String too long\n");
                return -1;
            }
            strcpy(&decode_from_text[0], argv[i+1]);
        }
        if ((strcmp(argv[i],"-r")==0) ||
                (strcmp(argv[i],"--report")==0)) {
            report_filename[0] = 0;
            decode_strcat(&report_filename[0], argv[i+1]);
            verify = true;
            histogram_module_centres = 0;
        }
        if ((strcmp(argv[i],"-l")==0) ||
                (strcmp(argv[i],"--logo")==0)) {
            logo_filename[0] = 0;
            decode_strcat(&logo_filename[0], argv[i+1]);
        }
        if ((strcmp(argv[i],"-t")==0) ||
                (strcmp(argv[i],"--template")==0)) {
            report_template[0] = 0;
            decode_strcat(&report_template[0], argv[i+1]);
        }
        if (strcmp(argv[i],"--footer")==0) {
            footer[0] = 0;
            decode_strcat(&footer[0], argv[i+1]);
        }
        if (strcmp(argv[i],"--address1")==0) {
            address_line1[0] = 0;
            decode_strcat(&address_line1[0], argv[i+1]);
        }
        if (strcmp(argv[i],"--address2")==0) {
            address_line2[0] = 0;
            decode_strcat(&address_line2[0], argv[i+1]);
        }
        if (strcmp(argv[i],"--address3")==0) {
            address_line3[0] = 0;
            decode_strcat(&address_line3[0], argv[i+1]);
        }
        if ((strcmp(argv[i],"--phone")==0) ||
                (strcmp(argv[i],"--tel")==0)) {
            phone[0] = 0;
            decode_strcat(&phone[0], argv[i+1]);
        }
        if ((strcmp(argv[i],"--encode")==0) ||
                (strcmp(argv[i],"-e")==0)) {
            decode_strcat(&encode_text[0], argv[i+1]);
        }

        if ((strcmp(argv[i],"--position")==0) ||
                (strcmp(argv[i],"--pos")==0)) {
            if ((strcmp(argv[i+1], "below")==0) ||
                    (strcmp(argv[i+1], "bottom")==0) ||
                    (strcmp(argv[i+1], "down")==0)) {
                description_position = DESCRIPTION_BELOW;
            }
            if ((strcmp(argv[i+1], "above")==0) ||
                    (strcmp(argv[i+1], "top")==0) ||
                    (strcmp(argv[i+1], "up")==0)) {
                description_position = DESCRIPTION_ABOVE;
            }
            if ((strcmp(argv[i+1], "right")==0) ||
                    (strcmp(argv[i+1], "r")==0)) {
                description_position = DESCRIPTION_RIGHT;
            }
            if ((strcmp(argv[i+1], "left")==0) ||
                    (strcmp(argv[i+1], "l")==0)) {
                description_position = DESCRIPTION_LEFT;
            }
        }
        if ((strcmp(argv[i],"--sscc")==0) ||
                (strcmp(argv[i],"--SSCC")==0)) {
            if (!hibc_encoding) {
                if (!gs1_encode(0, argv[i+1], encode_text,
                                &encode_description[0])) return -1;
                gs1_encoding = true;
            }
        }
        if ((strcmp(argv[i],"--gtin")==0) ||
                (strcmp(argv[i],"--GTIN")==0)) {
            if (!hibc_encoding) {
                if (!gs1_encode(1, argv[i+1], encode_text,
                                &encode_description[0])) return -1;
                gs1_encoding = true;
            }
        }
        if ((strcmp(argv[i],"--content")==0) ||
                (strcmp(argv[i],"--CONTENT")==0)) {
            if (!hibc_encoding) {
                if (!gs1_encode(2, argv[i+1], encode_text,
                                &encode_description[0])) return -1;
                gs1_encoding = true;
            }
        }
        if ((strcmp(argv[i],"--mtogtin")==0) ||
                (strcmp(argv[i],"--MTOGTIN")==0)) {
            if (!hibc_encoding) {
                if (!gs1_encode(3, argv[i+1], encode_text,
                                &encode_description[0])) return -1;
                gs1_encoding = true;
            }
        }
        if ((strcmp(argv[i],"--batch")==0) ||
                (strcmp(argv[i],"--BATCH")==0) ||
                (strcmp(argv[i],"--lot")==0) ||
                (strcmp(argv[i],"--LOT")==0)) {
            if (!hibc_encoding) {
                if (!gs1_encode(10, argv[i+1], encode_text,
                                &encode_description[0])) return -1;
                gs1_encoding = true;
            }
            else {
                if (hibc_encode("LOT NUMBER", argv[i+1],
                                encode_text) != 0) return -1;
            }
        }
        if ((strcmp(argv[i],"--proddate")==0) ||
                (strcmp(argv[i],"--mandate")==0) ||
                (strcmp(argv[i],"--PRODDATE")==0)) {
            if (!hibc_encoding) {
                if (!gs1_encode(11, argv[i+1], encode_text,
                                &encode_description[0])) return -1;
                gs1_encoding = true;
            }
            else {
                if (hibc_encode("MANUFACTURE DATE", argv[i+1],
                                encode_text) != 0) return -1;
            }
        }
        if ((strcmp(argv[i],"--duedate")==0) ||
                (strcmp(argv[i],"--DUEDATE")==0)) {
            if (!hibc_encoding) {
                if (!gs1_encode(12, argv[i+1], encode_text,
                                &encode_description[0])) return -1;
                gs1_encoding = true;
            }
        }
        if ((strcmp(argv[i],"--packdate")==0) ||
                (strcmp(argv[i],"--PACKDATE")==0)) {
            if (!hibc_encoding) {
                if (!gs1_encode(13, argv[i+1], encode_text,
                                &encode_description[0])) return -1;
                gs1_encoding = true;
            }
        }
        if ((strcmp(argv[i],"--bestbefore")==0) ||
                (strcmp(argv[i],"--bestby")==0) ||
                (strcmp(argv[i],"--BESTBEFORE")==0) ||
                (strcmp(argv[i],"--BESTBY")==0)) {
            if (!hibc_encoding) {
                if (!gs1_encode(15, argv[i+1], encode_text,
                                &encode_description[0])) return -1;
                gs1_encoding = true;
            }
        }
        if ((strcmp(argv[i],"--sellby")==0) ||
                (strcmp(argv[i],"--SELLBY")==0)) {
            if (!hibc_encoding) {
                if (!gs1_encode(16, argv[i+1], encode_text,
                                &encode_description[0])) return -1;
                gs1_encoding = true;
            }
        }
        if ((strcmp(argv[i],"--useby")==0) ||
                (strcmp(argv[i],"--USEBY")==0)) {
            if (!hibc_encoding) {
                if (!gs1_encode(17, argv[i+1], encode_text,
                                &encode_description[0])) return -1;
                gs1_encoding = true;
            }
        }
        if ((strcmp(argv[i],"--variant")==0) ||
                (strcmp(argv[i],"--VARIANT")==0)) {
            if (!hibc_encoding) {
                if (!gs1_encode(20, argv[i+1], encode_text,
                                &encode_description[0])) return -1;
                gs1_encoding = true;
            }
        }
        if ((strcmp(argv[i],"--serial")==0) ||
                (strcmp(argv[i],"--SERIAL")==0)) {
            if (!hibc_encoding) {
                if (!gs1_encode(21, argv[i+1], encode_text,
                                &encode_description[0])) return -1;
                gs1_encoding = true;
            }
            else {
                if (hibc_encode("SUPPLIER SERIAL NUMBER", argv[i+1],
                                encode_text) != 0) return -1;
            }
        }
        if ((strcmp(argv[i],"--custpartno")==0) ||
                (strcmp(argv[i],"--CUSTPARTNO")==0)) {
            if (!hibc_encoding) {
                if (!gs1_encode(241, argv[i+1], encode_text,
                                &encode_description[0])) return -1;
                gs1_encoding = true;
            }
        }
        if ((strcmp(argv[i],"--mtovariant")==0) ||
                (strcmp(argv[i],"--MTOVARIANT")==0)) {
            if (!hibc_encoding) {
                if (!gs1_encode(242, argv[i+1], encode_text,
                                &encode_description[0])) return -1;
                gs1_encoding = true;
            }
        }
        if ((strcmp(argv[i],"--gdti")==0) ||
                (strcmp(argv[i],"--GDTI")==0)) {
            if (!hibc_encoding) {
                if (!gs1_encode(253, argv[i+1], encode_text,
                                &encode_description[0])) return -1;
                gs1_encoding = true;
            }
        }
        if ((strcmp(argv[i],"--gln")==0) ||
                (strcmp(argv[i],"--GLN")==0)) {
            if (!hibc_encoding) {
                if (!gs1_encode(254, argv[i+1], encode_text,
                                &encode_description[0])) return -1;
                gs1_encoding = true;
            }
        }
        if ((strcmp(argv[i],"--gcn")==0) ||
                (strcmp(argv[i],"--GCN")==0)) {
            if (!hibc_encoding) {
                if (!gs1_encode(255, argv[i+1], encode_text,
                                &encode_description[0])) return -1;
                gs1_encoding = true;
            }
        }
        if ((strcmp(argv[i],"--orderno")==0) ||
                (strcmp(argv[i],"--ORDERNO")==0)) {
            if (!hibc_encoding) {
                if (!gs1_encode(400, argv[i+1], encode_text,
                                &encode_description[0])) return -1;
                gs1_encoding = true;
            }
        }
        if ((strcmp(argv[i],"--labeler")==0) ||
                (strcmp(argv[i],"--labelerid")==0)) {
            if (!gs1_encoding) {
                if (hibc_encode("LABELER ID", argv[i+1],
                                encode_text) != 0) return -1;
                hibc_encoding = true;
            }
        }
        if ((strcmp(argv[i],"--prodid")==0) ||
                (strcmp(argv[i],"--pcn")==0) ||
                (strcmp(argv[i],"--catalog")==0) ||
                (strcmp(argv[i],"--productid")==0)) {
            if (!gs1_encoding) {
                if (hibc_encode("PRODUCT ID", argv[i+1],
                                encode_text) != 0) return -1;
                hibc_encoding = true;
            }
        }
        if ((strcmp(argv[i],"--unit")==0) ||
                (strcmp(argv[i],"--uom")==0)) {
            if (!gs1_encoding) {
                if (hibc_encode("UNIT OF MEASURE", argv[i+1],
                                encode_text) != 0) return -1;
                unit_of_measure = atoi(argv[i+1]);
                hibc_encoding = true;
            }
        }
        if ((strcmp(argv[i],"--expiryjulian")==0) ||
                (strcmp(argv[i],"--expjul")==0)) {
            if (!gs1_encoding) {
                if (hibc_encode("EXPIRY JULIAN", argv[i+1],
                                encode_text) != 0) return -1;
                hibc_encoding = true;
            }
        }
        if ((strcmp(argv[i],"--expiry")==0) ||
                (strcmp(argv[i],"--exp")==0)) {
            if (!gs1_encoding) {
                if (hibc_encode("EXPIRY", argv[i+1],
                                encode_text) != 0) return -1;
                hibc_encoding = true;
            }
        }
        if ((strcmp(argv[i],"--expiryhour")==0) ||
                (strcmp(argv[i],"--exphr")==0)) {
            if (!gs1_encoding) {
                if (hibc_encode("EXPIRY HOUR", argv[i+1],
                                encode_text) != 0) return -1;
                hibc_encoding = true;
            }
        }
        if ((strcmp(argv[i],"--expiryjulianhour")==0) ||
                (strcmp(argv[i],"--expjulhr")==0)) {
            if (!gs1_encoding) {
                if (hibc_encode("EXPIRY JULIAN HOUR", argv[i+1],
                                encode_text) != 0) return -1;
                hibc_encoding = true;
            }
        }
        if (strcmp(argv[i],"--expiration")==0) {
            if (!gs1_encoding) {
                if (hibc_encode("EXPIRATION DATE", argv[i+1],
                                encode_text) != 0) return -1;
                hibc_encoding = true;
            }
        }
        if ((strcmp(argv[i],"--quantity")==0) ||
                (strcmp(argv[i],"--qty")==0)) {
            if (!gs1_encoding) {
                if (unit_of_measure != 9) {
                    printf("QUANTITY may only be specified when UNIT OF MEASURE is 9\n");
                    return -1;
                }
                if (hibc_encode("QUANTITY", argv[i+1],
                                encode_text) != 0) return -1;
                hibc_encoding = true;
            }
        }
        if ((strcmp(argv[i],"--gsin")==0) ||
                (strcmp(argv[i],"--GSIN")==0)) {
            if (!hibc_encoding) {
                if (!gs1_encode(402, argv[i+1], encode_text,
                                &encode_description[0])) return -1;
                gs1_encoding = true;
            }
        }
        if ((strcmp(argv[i],"--shipto")==0) ||
                (strcmp(argv[i],"--SHIPTO")==0)) {
            if (!hibc_encoding) {
                if (!gs1_encode(410, argv[i+1], encode_text,
                                &encode_description[0])) return -1;
                gs1_encoding = true;
            }
        }
        if ((strcmp(argv[i],"--billto")==0) ||
                (strcmp(argv[i],"--BILLTO")==0)) {
            if (!hibc_encoding) {
                if (!gs1_encode(411, argv[i+1], encode_text,
                                &encode_description[0])) return -1;
                gs1_encoding = true;
            }
        }
        if ((strcmp(argv[i],"--origin")==0) ||
                (strcmp(argv[i],"--ORIGIN")==0)) {
            if (!hibc_encoding) {
                if (!gs1_encode(422, argv[i+1], encode_text,
                                &encode_description[0])) return -1;
                gs1_encoding = true;
            }
        }
        if (strcmp(argv[i],"--dot")==0) {
            if ((int)strlen(argv[i+1]) <= 3) {
                sprintf(&dot_char[0], "%s", argv[i+1]);
                dot_char_specified = true;
            }
        }
        if ((strcmp(argv[i],"--empty")==0) ||
                (strcmp(argv[i],"--void")==0) ||
                (strcmp(argv[i],"--space")==0)) {
            if ((int)strlen(argv[i+1]) <= 3) {
                sprintf(&empty_char[0], "%s", argv[i+1]);
                empty_char_specified = true;
            }
        }
        if (strcmp(argv[i],"--scale")==0) {
            encode_scale = atoi(argv[i+1]);
            if (encode_scale < 1) encode_scale = 1;
            if (encode_scale > 10) encode_scale = 10;
        }
        if (strcmp(argv[i],"--email")==0) {
            email[0] = 0;
            decode_strcat(&email[0], argv[i+1]);
        }
        if ((strcmp(argv[i],"--website")==0) ||
                (strcmp(argv[i],"--web")==0)) {
            website[0] = 0;
            decode_strcat(&website[0], argv[i+1]);
        }
        if ((strcmp(argv[i],"--seglink")==0) ||
                (strcmp(argv[i],"--segjoin")==0)) {
            segment_join_radius = atoi(argv[i+1]);
            if ((segment_join_radius < 2) || (segment_join_radius > 20)) {
                segment_join_radius = 6;
            }
        }
        if (strcmp(argv[i],"--charwidth")==0) {
            character_width = atoi(argv[i+1]);
            if (character_width < 5) character_width = 5;
            if (character_width > 1000) character_width = 1000;
        }
        if (strcmp(argv[i],"--linespacing")==0) {
            line_spacing = atoi(argv[i+1]);
            if (line_spacing < 5) line_spacing = 5;
            if (line_spacing > 1000) line_spacing = 1000;
        }
        if (strcmp(argv[i],"--aperture")==0) {
            aperture = (float)atof(argv[i+1]);
        }
        if (strcmp(argv[i],"--light")==0) {
            light_nm = atoi(argv[i+1]);
        }
        if (strcmp(argv[i],"--angle")==0) {
            light_angle_degrees = atoi(argv[i+1]);
        }
        if ((strcmp(argv[i],"--freq")==0) ||
                (strcmp(argv[i],"--frequency")==0)) {
            test_frequency = atoi(argv[i+1]);
        }
        if ((strcmp(argv[i],"--erode")==0) ||
                (strcmp(argv[i],"--erosion")==0)) {
            test_erode = atoi(argv[i+1]);
        }
        if ((strcmp(argv[i],"--dilate")==0) ||
                (strcmp(argv[i],"--dilation")==0)) {
            test_dilate = atoi(argv[i+1]);
        }
        if ((strcmp(argv[i],"--ml")==0) ||
                (strcmp(argv[i],"--meanlight")==0)) {
            test_ml_threshold = atoi(argv[i+1]);
        }
        if ((strcmp(argv[i],"--dl")==0) ||
                (strcmp(argv[i],"--darklight")==0)) {
            darklight_sampling_step = atoi(argv[i+1]);
            if (darklight_sampling_step < 1) darklight_sampling_step = 1;
            if (darklight_sampling_step > 10) darklight_sampling_step = 10;
        }
        if (strcmp(argv[i],"--maxhigh")==0) {
            max_high_pixels_percent = atoi(argv[i+1]);
            if (max_high_pixels_percent < 6) max_high_pixels_percent = 6;
            if (max_high_pixels_percent > 90) max_high_pixels_percent = 90;
        }
        if ((strcmp(argv[i],"--sample")==0) ||
                (strcmp(argv[i],"--samplingradius")==0) ||
                (strcmp(argv[i],"--sampleradius")==0)) {
            sampling_radius = atoi(argv[i+1]);
        }
        if ((strcmp(argv[i],"--minsegmentlength")==0) ||
                (strcmp(argv[i],"--minsegment")==0)) {
            min_segment_length = atoi(argv[i+1]);
        }
        if ((strcmp(argv[i],"--minedges")==0) ||
                (strcmp(argv[i],"--minperipheral")==0)) {
            min_peripheral_edges = atoi(argv[i+1]);
        }
        if ((strcmp(argv[i],"-o")==0) ||
                (strcmp(argv[i],"--output")==0)) {
            decode_strcat(&output_filename[0], argv[i+1]);
        }
        if ((strcmp(argv[i],"--hist")==0) ||
                (strcmp(argv[i],"--histogram")==0)) {
            verify = true;
            decode_strcat(&histogram_filename[0], argv[i+1]);
        }
        if ((strcmp(argv[i],"--shape")==0) ||
                (strcmp(argv[i],"--cellshape")==0)) {
            verify = true;
            decode_strcat(&cell_shape_filename[0], argv[i+1]);
        }
        if ((strcmp(argv[i],"-g")==0) ||
                (strcmp(argv[i],"--grid")==0)) {
            decode_strcat(&grid_filename[0], argv[i+1]);
        }
        if ((strcmp(argv[i],"--url")==0) ||
                (strcmp(argv[i],"--resolver")==0) ||
                (strcmp(argv[i],"--gs1link")==0) ||
                (strcmp(argv[i],"--link")==0)) {
            decode_strcat(&gs1_url[0], argv[i+1]);
        }
        if (strcmp(argv[i],"--mingrid")==0) {
            minimum_grid_dimension = atoi(argv[i+1]);
            if (minimum_grid_dimension < MIN_GRID_DIMENSION) {
                minimum_grid_dimension = MIN_GRID_DIMENSION;
            }
        }
        if (strcmp(argv[i],"--maxgrid")==0) {
            maximum_grid_dimension = atoi(argv[i+1]);
            if (maximum_grid_dimension > MAX_GRID_DIMENSION) {
                maximum_grid_dimension = MAX_GRID_DIMENSION;
            }
        }
        if (strcmp(argv[i],"--resizewidth")==0) {
            resized_image_width = atoi(argv[i+1]);
        }
        if (strcmp(argv[i],"--resizeheight")==0) {
            resized_image_height = atoi(argv[i+1]);
        }
        if ((strcmp(argv[i],"--width")==0) ||
                ((strcmp(argv[i],"-w")==0))) {
            encode_image_width = atoi(argv[i+1]);
            if (encode_image_width < 16) encode_image_width = 16;
            if (encode_image_width > 2000) encode_image_width = 2000;
        }
        if ((strcmp(argv[i],"--thresholdedwidth")==0) ||
                (strcmp(argv[i],"--binwidth")==0)) {
            resized_thresholded_width = atoi(argv[i+1]);
        }
        if (strcmp(argv[i],"--squaremodules")==0) {
            square_modules = true;
            loop_incr = 1;
        }
        if (strcmp(argv[i],"--raw")==0) {
            raw_decode = true;
            loop_incr = 1;
        }
        if (strcmp(argv[i],"--csv")==0) {
            verify = true;
            csv = true;
            json = false;
            yaml = false;
            loop_incr = 1;
        }
        if (strcmp(argv[i],"--coords")==0) {
            show_coords = true;
            loop_incr = 1;
        }
        if (strcmp(argv[i],"--offsetx")==0) {
            coords_offset_x = (float)atof(argv[i+1]);
        }
        if (strcmp(argv[i],"--offsety")==0) {
            coords_offset_y = (float)atof(argv[i+1]);
        }
        if (strcmp(argv[i],"--json")==0) {
            verify = true;
            csv = false;
            json = true;
            yaml = false;
            loop_incr = 1;
        }
        if ((strcmp(argv[i],"--decodejson")==0) ||
                (strcmp(argv[i],"--djson")==0)) {
            decode_json = true;
            decode_yaml = false;
            loop_incr = 1;
        }
        if ((strcmp(argv[i],"--yaml")==0) ||
                (strcmp(argv[i],"--yml")==0)) {
            verify = true;
            csv = false;
            json = false;
            yaml = false;
            loop_incr = 1;
        }
        if ((strcmp(argv[i],"--decodeyaml")==0) ||
                (strcmp(argv[i],"--dyaml")==0)) {
            decode_json = false;
            decode_yaml = true;
            loop_incr = 1;
        }
        if (strcmp(argv[i],"--debug")==0) {
            debug = true;
            loop_incr = 1;
        }
        if ((strcmp(argv[i],"--square")==0) ||
                (strcmp(argv[i],"--squaredim")==0)) {
            is_square = true;
            loop_incr = 1;
        }
        if ((strcmp(argv[i],"--rectangle")==0) ||
                (strcmp(argv[i],"--rectangular")==0)) {
            is_rectangle = true;
            loop_incr = 1;
        }
        if ((strcmp(argv[i],"-h")==0) ||
                (strcmp(argv[i],"--help")==0)) {
            show_help();
            return 0;
        }
        if ((strcmp(argv[i],"--histcentres")==0) ||
                (strcmp(argv[i],"--histcenters")==0) ||
                (strcmp(argv[i],"--modulecentres")==0) ||
                (strcmp(argv[i],"--modulecenters")==0)) {
            histogram_module_centres = true;
            loop_incr = 1;
        }
        if ((strcmp(argv[i],"--verify")==0) ||
                (strcmp(argv[i],"--quality")==0) ||
                (strcmp(argv[i],"--verification")==0)) {
            verify = true;
            loop_incr = 1;
        }
        if (strcmp(argv[i],"--tests")==0) {
            run_all_tests();
            return 0;
        }
    }

    /* add HIBC check character */
    if ((hibc_encoding != 0) && (encode_text[0] != 0)) {
        char hibc_check = hibc_check_character(encode_text);
        decode_strcat_char(encode_text, hibc_check);

        /* create the display version for use within images */
        encode_description[0] = 0;
        decode_strcat_char(encode_description, '*');
        decode_strcat(encode_description, encode_text);
        decode_strcat(encode_description, "*\n");
    }

    if (decode_from_text[0] != 0) {
        if ((dot_char_specified) || (empty_char_specified)) {
            return decode_datamatrix_from_text(&decode_from_text[0],
                                               &gs1_url[0],
                                               &dot_char[0], &empty_char[0],
                                               debug);
        }
        return decode_datamatrix_from_text(&decode_from_text[0],
                                           &gs1_url[0],
                                           "", "", debug);
    }

    if (encode_text[0] != 0) {
        if ((square_modules) && (!dot_char_specified)) {
            /* show with square modules */
            sprintf(&dot_char[0], "█");
        }
        if (encode_datamatrix_to_text_or_image(&encode_text[0],
                                               &encode_description[0],
                                               description_position,
                                               character_width,
                                               line_spacing,
                                               encode_scale,
                                               is_square,
                                               csv,
                                               show_coords,
                                               coords_offset_x,
                                               coords_offset_y,
                                               &output_filename[0],
                                               encode_image_width,
                                               &dot_char[0],
                                               &empty_char[0],
                                               square_modules,
                                               debug) == 0) {
            return 0;
        }
        return -1;
    }

    /* was a file specified */
    if ((int)strlen(&filename[0]) == 0) {
        printf("No image file specified\n");
        return 0;
    }

    /* if a verification report is requested then ensure that an output image
       is produced */
    if (report_filename[0] != 0) {
        if (output_filename[0] == 0) {
            decode_strcat(&output_filename[0], "report.png");
        }
        if (histogram_filename[0] == 0) {
            decode_strcat(&histogram_filename[0], "report_histogram.png");
        }
    }

    image_data = read_png_file(&filename[0], &image_width, &image_height,
                               &image_bitsperpixel);
    if (image_data == nullptr) {
        printf("Couldn't load image %s\n", &filename[0]);
        return 0;
    }
    if ((image_width == 0) || (image_height==0)) {
        printf("Couldn't load image size %dx%d\n", image_width, image_height);
        return 0;
    }
    if (image_bitsperpixel == 0) {
        printf("Couldn't load image depth\n");
        return 0;
    }
    image_width_int = UINT_TO_INT(image_width);
    image_height_int = UINT_TO_INT(image_height);
    image_bitsperpixel_int = UINT_TO_INT(image_bitsperpixel);

    if (debug) {
        printf("Image: %s\n", &filename[0]);
        printf("Resolution: %dx%d\n", image_width_int, image_height_int);
        printf("Depth: %d\n", image_bitsperpixel_int);
    }

    if (resized_image_width > 0) {
        if (resized_image_height == 0) {
            resized_image_height =
                image_height_int * resized_image_width / image_width_int;
        }
        /* create an array to store the enlarged image */
        resized_image_data =
            (unsigned char*)safemalloc((size_t)(resized_image_width *
                                                resized_image_height *
                                                image_bitsperpixel_int/8));
        if (resized_image_data == nullptr) return -653;
        /* resize the image */
        if (resize_image(image_data, image_width_int, image_height_int,
                         image_bitsperpixel_int,
                         resized_image_data,
                         resized_image_width, resized_image_height) != 0) {
            printf("Failed to resize\n");
            return -724;
        }
        /* resized image becomes the output */
        free(image_data);
        image_data = resized_image_data;
        image_width_int = resized_image_width;
        image_height_int = resized_image_height;
        resized_image_data = nullptr;

        if (debug) {
            if (write_png_file("debug_01_resize.png",
                               image_width_int, image_height_int,
                               24, image_data)) {
                printf("Resized resolution: %dx%d\n",
                       image_width_int, image_height_int);
            }
        }
    }


    char * decode_result =
        (char*)safemalloc((size_t)MAX_DECODE_LENGTH * sizeof(char));
    read_datamatrix(image_data, image_width_int, image_height_int,
                    image_bitsperpixel_int, debug,
                    &output_filename[0],
                    &grid_filename[0],
                    test_ml_threshold,
                    test_erode,
                    test_dilate,
                    test_frequency,
                    verify, csv, json, yaml,
                    minimum_grid_dimension,
                    maximum_grid_dimension,
                    &gs1_url[0], raw_decode,
                    histogram_module_centres,
                    &histogram_filename[0],
                    resized_thresholded_width,
                    sampling_radius,
                    min_segment_length,
                    aperture, light_nm, light_angle_degrees,
                    is_square, is_rectangle,
                    cell_shape_filename,
                    &report_template[0],
                    &report_filename[0],
                    &logo_filename[0],
                    &address_line1[0],
                    &address_line2[0],
                    &address_line3[0],
                    &phone[0],
                    &email[0],
                    &website[0],
                    &footer[0],
                    darklight_sampling_step,
                    max_high_pixels_percent,
                    segment_join_radius,
                    min_peripheral_edges,
                    decode_result);
    if ((int)strlen(decode_result) > 0) {
        if (!verify) {
            if ((!decode_json) && (!decode_yaml)) {
                printf("%s\n", decode_result);
            }
            else if (decode_json) {
                decode_as_json(decode_result);
            }
            else if (decode_yaml) {
                decode_as_yaml(decode_result);
            }
        }
        else {
            if ((!csv) && (!json) && (!yaml)) {
                printf("Decode: PASS (%s)\n", decode_result);
            }
            else if (csv) {
                printf("\"PASS\", \"%s\",\n", decode_result);
            }
            else if (json) {
                printf("  \"decode\": { \"grade\": \"PASS\", \"text\": \"%s\" }\n",
                       decode_result);
                printf("}\n");
            }
            else if (yaml) {
                printf("\n# Result\n");
                printf("decode:\n- grade: PASS\n  text: %s\n", decode_result);
                printf("---\n");
            }
        }
    }

    free(decode_result);
    free(image_data);
    return 0;
}
