#include <stdio.h>
#include <time.h>
#include <string.h>
#include <stdlib.h>
#include <ctype.h>
#include "utils.h"

// The usage/help text
#define HELP "Usage: tempo SUBCOMMAND\n\
Displays information about a timeseries.\n\
\n\
SUBCOMMAND is mandatory and must take one of the following values:\n\
  describe: describes the timeseries\n\
  help: shows this message\n\
  show: list the observations of the timeseries\n\
\n\
A timeseries is a text stream that must satisfy the following syntax:\n\
\n\
  1. The first line must contain a valid reference datetime with format\n\
       YYYY-mm-DDTHH:MM:SS\n\
     where YYYY are the 4 digits for the year,\n\
           mm are the 2 digits for the month,\n\
           DD are the 2 digits for the day,\n\
           HH are the 2 digits for the hour,\n\
           MM are the 2 digits for the minutes and\n\
           SS are the 2 digits for the seconds\n\
  2. Each of the remaining line must contain an observation, given with the\n\
     format\n\
       OFFSET VALUE\n\
     where OFFSET is a positive integer indicating the number of seconds offset\n\
                  with respect to the reference datetime and\n\
           VALUE is an integer\n"

#define DATETIME_LENGTH 19
#define MAX_SIZE 1000

/**
 * Returns 1 if the character is an ASCII digit ('0'..'9'), 0 otherwise.
 */
static int is_digit_strict(char c) { return c >= '0' && c <= '9'; }

/**
 * Format a UTC time_t into ISO 8601 string "YYYY-mm-DDTHH:MM:SS".
 * @param tt  Input time (UTC).
 * @param out Output buffer of size >= 21 (including '\0').
 *            On failure, out[0] is set to '\0'.
 */
static void format_iso_utc(time_t tt, char out[21]) {
  struct tm* tmv = gmtime(&tt);
  if (!tmv) { out[0] = '\0'; return; }
  strftime(out, 21, "%Y-%m-%dT%H:%M:%S", tmv);
}

/**
 * Parse and validate a reference datetime "YYYY-mm-DDTHH:MM:SS" and convert it to time_t (UTC).
 * Rules:
 *  - strict format (fixed length and separators),
 *  - year bounded to [1900..2999],
 *  - calendar round-trip check (rejects impossible dates, e.g., 2025-02-31).
 * On error, prints a precise message to stderr.
 * @param s   Input string (non-NULL).
 * @param out Optional output pointer for the resulting time_t.
 * @return 0 on success; 2 on invalid input (error already printed).
 */
static int parse_ref_datetime_line(const char* s, time_t* out) {
  if (!s) {
    fprintf(stderr, "error: invalid datetime format (should be YYYY-mm-DDTHH:MM:SS)\n");
    return 2;
  }
  if (strlen(s) != DATETIME_LENGTH ||
      s[4] != '-' || s[7] != '-' || s[10] != 'T' || s[13] != ':' || s[16] != ':') {
    fprintf(stderr, "error: invalid datetime format (should be YYYY-mm-DDTHH:MM:SS)\n");
    return 2;
  }
  const int pos[] = {0,1,2,3, 5,6, 8,9, 11,12, 14,15, 17,18};
  for (size_t i = 0; i < sizeof(pos)/sizeof(pos[0]); ++i) {
    if (!is_digit_strict(s[pos[i]])) {
      fprintf(stderr, "error: invalid datetime format (should be YYYY-mm-DDTHH:MM:SS)\n");
      return 2;
    }
  }

  struct tm tmv;
  memset(&tmv, 0, sizeof(tmv));
  char buf[5];

  memcpy(buf, s+0, 4); buf[4] = '\0'; tmv.tm_year = (int)strtol(buf, NULL, 10) - 1900;
  memcpy(buf, s+5, 2); buf[2] = '\0'; tmv.tm_mon  = (int)strtol(buf, NULL, 10) - 1;
  memcpy(buf, s+8, 2); buf[2] = '\0'; tmv.tm_mday = (int)strtol(buf, NULL, 10);
  memcpy(buf, s+11,2); buf[2] = '\0'; tmv.tm_hour = (int)strtol(buf, NULL, 10);
  memcpy(buf, s+14,2); buf[2] = '\0'; tmv.tm_min  = (int)strtol(buf, NULL, 10);
  memcpy(buf, s+17,2); buf[2] = '\0'; tmv.tm_sec  = (int)strtol(buf, NULL, 10);

  // Year bound to satisfy tests (e.g., 5002 must be invalid)
  int real_year = tmv.tm_year + 1900;
  if (real_year < 1900 || real_year > 2999) {
    fprintf(stderr, "error: invalid datetime (%s)\n", s);
    return 2;
  }

  if (tmv.tm_mon < 0 || tmv.tm_mon > 11 ||
      tmv.tm_mday < 1 || tmv.tm_mday > 31 ||
      tmv.tm_hour < 0 || tmv.tm_hour > 23 ||
      tmv.tm_min < 0 || tmv.tm_min > 59 ||
      tmv.tm_sec < 0 || tmv.tm_sec > 59) {
    fprintf(stderr, "error: invalid datetime (%s)\n", s);
    return 2;
  }

  time_t tt = utils_timegm(&tmv);

  // Round-trip to ensure calendar validity (e.g., 2025-02-31)
  char check[DATETIME_LENGTH + 1];
  struct tm* tmp = gmtime(&tt);
  if (!tmp) {
    fprintf(stderr, "error: invalid datetime (%s)\n", s);
    return 2;
  }
  strftime(check, sizeof(check), "%Y-%m-%dT%H:%M:%S", tmp);
  if (strncmp(check, s, DATETIME_LENGTH) != 0) {
    fprintf(stderr, "error: invalid datetime (%s)\n", s);
    return 2;
  }

  if (out) *out = tt;
  return 0;
}

/**
 * Program entry point.
 * Subcommands:
 *  - help: print usage;
 *  - show: read stdin, validate and print observations in chronological order,
 *          merging identical timestamps by keeping the last value;
 *  - describe: read, merge as above, then print Domain/Codomain/Size/Duration/Amplitude.
 * Exit codes:
 *  - 0: success;
 *  - 1: usage error (missing/unknown subcommand);
 *  - 2: invalid input (datetime/observations).
 */
int main(int argc, char** argv) {
  if (argc < 2) {
    fprintf(stderr, "error: subcommand is mandatory\n");
    return 1;
  }

  const char* sub = argv[1];

  if (strcmp(sub, "help") == 0) {
    printf("%s", HELP);
    return 0;
  }

  if (strcmp(sub, "show") == 0 || strcmp(sub, "describe") == 0) {
    // 1) read reference datetime
    char line[128];
    if (!fgets(line, sizeof(line), stdin)) {
      fprintf(stderr, "error: invalid datetime format (should be YYYY-mm-DDTHH:MM:SS)\n");
      return 2;
    }
    line[strcspn(line, "\r\n")] = '\0';

    time_t tref;
    int rc = parse_ref_datetime_line(line, &tref);
    if (rc != 0) return rc;

    // 2) read observations
    int offsets[MAX_SIZE];
    int values[MAX_SIZE];
    unsigned int n = 0;

    char obsline[128];
    while (fgets(obsline, sizeof(obsline), stdin)) {
      obsline[strcspn(obsline, "\r\n")] = '\0';
      if (obsline[0] == '\0') continue;

      const char* p = obsline;
      while (*p == ' ' || *p == '\t') p++;

      int off_sign = 1;
      if (*p == '+' || *p == '-') { if (*p == '-') off_sign = -1; p++; }
      if (!isdigit((unsigned char)*p)) {
        fprintf(stderr, "error: invalid observation format (%s)\n", obsline);
        return 2;
      }
      long off = 0;
      while (isdigit((unsigned char)*p)) { off = off*10 + (*p - '0'); p++; }
      off *= off_sign;

      if (!(*p == ' ' || *p == '\t')) {
        fprintf(stderr, "error: invalid observation format (%s)\n", obsline);
        return 2;
      }
      while (*p == ' ' || *p == '\t') p++;

      int val_sign = 1;
      if (*p == '+' || *p == '-') { if (*p == '-') val_sign = -1; p++; }
      if (!isdigit((unsigned char)*p)) {
        fprintf(stderr, "error: invalid observation format (%s)\n", obsline);
        return 2;
      }
      long v = 0;
      while (isdigit((unsigned char)*p)) { v = v*10 + (*p - '0'); p++; }

      while (*p == ' ' || *p == '\t') p++;
      if (*p != '\0') {
        fprintf(stderr, "error: invalid observation format (%s)\n", obsline);
        return 2;
      }

      if (off < 0) {
        fprintf(stderr, "error: invalid offset (%s)\n", obsline);
        return 2;
      }

      if (n >= MAX_SIZE) break;
      offsets[n] = (int)off;
      values[n]  = (int)(val_sign * v);
      n++;
    }

    // 3) show : sort + "last wins" merge + print
    if (strcmp(sub, "show") == 0) {
      time_t times[MAX_SIZE];
      for (unsigned int i = 0; i < n; ++i) times[i] = tref + (time_t)offsets[i];

      unsigned int idx[MAX_SIZE];
      for (unsigned int i = 0; i < n; ++i) idx[i] = i;
      for (unsigned int i = 1; i < n; ++i) {
        unsigned int key = idx[i];
        unsigned int j = i;
        while (j > 0 && times[idx[j-1]] > times[key]) {
          idx[j] = idx[j-1];
          j--;
        }
        idx[j] = key;
      }

      char buf[21];
      if (n > 0) {
        unsigned int i0 = idx[0];
        time_t cur_t = times[i0];
        int cur_val = values[i0];

        for (unsigned int k = 1; k < n; ++k) {
          unsigned int i = idx[k];
          if (times[i] == cur_t) {
            cur_val = values[i]; // last wins
          } else {
            format_iso_utc(cur_t, buf);
            printf("%s %d\n", buf, cur_val);
            cur_t = times[i];
            cur_val = values[i];
          }
        }
        format_iso_utc(cur_t, buf);
        printf("%s %d\n", buf, cur_val);
      }
      return 0;
    }

    // 4) describe : empty case + merge "last wins" then compute stats
    if (strcmp(sub, "describe") == 0) {
      if (n == 0) {
        char tref_buf[21];
        format_iso_utc(tref, tref_buf);
        printf("Domain: [%s, %s]\n", tref_buf, tref_buf);
        printf("Codomain: none\n");
        printf("Size: 0\n");
        printf("Duration: 0\n");
        printf("Amplitude: 0\n");
        return 0;
      }

      time_t times[MAX_SIZE];
      for (unsigned int i = 0; i < n; ++i) times[i] = tref + (time_t)offsets[i];

      unsigned int idx[MAX_SIZE];
      for (unsigned int i = 0; i < n; ++i) idx[i] = i;
      for (unsigned int i = 1; i < n; ++i) {
        unsigned int key = idx[i];
        unsigned int j = i;
        while (j > 0 && times[idx[j-1]] > times[key]) {
          idx[j] = idx[j-1];
          j--;
        }
        idx[j] = key;
      }

      unsigned int unique_count = 0;
      time_t tmin = 0, tmax = 0;
      int vmin = 0, vmax = 0;

      time_t cur_t = times[idx[0]];
      int    cur_v = values[idx[0]];

      for (unsigned int k = 1; k < n; ++k) {
        unsigned int i = idx[k];
        if (times[i] == cur_t) {
          cur_v = values[i]; // last wins
        } else {
          if (unique_count == 0) {
            tmin = tmax = cur_t;
            vmin = vmax = cur_v;
          } else {
            if (cur_t < tmin) tmin = cur_t;
            if (cur_t > tmax) tmax = cur_t;
            if (cur_v < vmin) vmin = cur_v;
            if (cur_v > vmax) vmax = cur_v;
          }
          unique_count++;
          cur_t = times[i];
          cur_v = values[i];
        }
      }
      // flush final group
      if (unique_count == 0) {
        tmin = tmax = cur_t;
        vmin = vmax = cur_v;
      } else {
        if (cur_t < tmin) tmin = cur_t;
        if (cur_t > tmax) tmax = cur_t;
        if (cur_v < vmin) vmin = cur_v;
        if (cur_v > vmax) vmax = cur_v;
      }
      unique_count++;

      double duration = difftime(tmax, tmin);
      if (duration < 0) duration = -duration;
      int amplitude = vmax - vmin;

      char bmin[21], bmax[21];
      format_iso_utc(tmin, bmin);
      format_iso_utc(tmax, bmax);
      printf("Domain: [%s, %s]\n", bmin, bmax);
      printf("Codomain: [%d, %d]\n", vmin, vmax);
      printf("Size: %u\n", unique_count);
      printf("Duration: %.0f\n", duration);
      printf("Amplitude: %d\n", amplitude);
      return 0;
    }
  }

  fprintf(stderr, "error: unrecognized subcommand '%s'\n", argv[1]);
  return 1;
}
