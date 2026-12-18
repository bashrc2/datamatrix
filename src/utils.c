/*********************************************************************
 * Software License Agreement (GPLv3)
 *
 *  Utility functions
 *  Copyright (c) 2025, Bob Mottram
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
 * \brief safe memory allocation
 * \param n number of bytes to allocate
 * \returns void pointer to allocated memory
 */
inline void * safemalloc(const size_t n)
{
    void * ptr = malloc(n);
    if (!ptr) {
        fprintf(stderr, "Malloc(%zu) failed\n", n);
        exit(1);
    }
    return ptr;
}

/**
 * \brief a safe version of strcat which avoids buffer overrun
 * \param result the string to be added to
 * \param text the string to be added
 * \return zero on success
 */
int decode_strcat(char * result, const char * text)
{
    if (strlen(result) + strlen(text) + sizeof(char) >= (size_t)MAX_DECODE_LENGTH)
        return -1;
    strcat(result, text);
    return 0;
}

/**
 * \brief add a single character to a string
 * \param result the string to be added to
 * \param chr the character to be added
 * \return zero on success
 */
int decode_strcat_char(char * result, const char chr)
{
    size_t length = strlen(result);
    if (length + (2 * sizeof(char)) >= (size_t)MAX_DECODE_LENGTH)
        return -1;
    result[length++] = chr;
    result[length] = 0;
    return 0;
}

/**
 * \brief simplified implementation of gnu99's getline
 * \param line to be returned
 * \param fp file pointer
 * \return 0 if a line has been read or -1 if at the end of file
 */
int getline2(char line[], FILE * fp)
{
    int i = 0;
    char c = '.';

    line[0] = 0;

    if (fp == nullptr) {
        return -1;
    }

    while (c != '\n') {
        if (i >= MAX_DECODE_LENGTH - 1) {
            /* avoid buffer overrun */
            line[i] = 0;
            break;
        }
        c = (char)getc(fp);
        if (c == EOF) {
            line[i] = 0;
            break;
        }
        line[i] = c;
        i++;
    }

    if (i > 0) {
        line[i] = 0;
    }
    if (c == EOF) return -1;
    return 0;
}

/**
 * \brief returns 0 if the given text starts with the given match
 * \param text The string to be checked
 * \param match The match to check for at the start of the text
 * \return true if matched, false otherwise
 */
bool starts_with(char * text, const char * match)
{
    int i, match_len = (int)strlen(match);
    int text_len = (int)strlen(text);
    if (match_len > text_len) return -1;
    for (i = 0; i < match_len; i++) {
        if (text[i] != match[i]) return false;
    }
    return true;
}

/**
 * \brief returns 0 if the given text ends with the given match
 * \param text The string to be checked
 * \param match The match to check for at the end of the text
 * \return true if matched, false otherwise
 */
bool ends_with(char * text, const char * match)
{
    int i, j=0, match_len = (int)strlen(match);
    int text_len = (int)strlen(text);
    if (match_len > text_len) return -1;
    for (i = match_len; i > 0; i--, j++) {
        if (text[text_len - i] != match[j]) return false;
    }
    return true;
}

/**
 * \brief is the given character a lower case letter?
 * \param ch character
 * \return true if the character is a lower case letter, false otherwise
 */
bool is_letter_lower(const char ch)
{
    if ((ch >= 'a') && (ch <= 'z')) return true;
    return false;
}

/**
 * \brief is the given character an upper case letter?
 * \param ch character
 * \return true if the character is an upper case letter, false otherwise
 */
bool is_letter_upper(const char ch)
{
    if ((ch >= 'A') && (ch <= 'Z')) return true;
    return false;
}
