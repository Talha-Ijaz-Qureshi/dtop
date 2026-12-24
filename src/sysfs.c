/*
 * Dynamic Top | dtop
 * Copyright (c) 2026 - Talha "tal" Ijaz
 * Licensed under the GNU General Public License v3.0. See LICENSE file in the project root.
 * https://github.com/Talha-Ijaz-Qureshi/dtop
 */

#define _POSIX_C_SOURCE 200809L

#include <stdbool.h>
#include <stdio.h>

#include "sysfs.h"
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

bool readText(const char *path, char *out, size_t sz) {
    FILE *f = fopen(path, "r");
    if (!f) {
        out[0] = '\0';
        return false;
    }
    bool ok = fgets(out, (int)sz, f) != NULL;
    fclose(f);
    if (!ok) {
        out[0] = '\0';
        return false;
    }
    out[strcspn(out, "\r\n")] = '\0';
    return true;
}

void readTextOr(const char *path, char *out, size_t sz, const char *fallback) {
    if (!readText(path, out, sz) || out[0] == '\0')
        snprintf(out, sz, "%s", fallback);
}

bool readInt(const char *path, long long *out) {
    char buf[64], *end = NULL;
    if (!readText(path, buf, sizeof(buf)))
        return false;
    errno = 0;
    long long v = strtoll(buf, &end, 10);
    if (errno != 0 || end == buf)
        return false;
    *out = v;
    return true;
}

void readLinkName(const char *linkPath, char *out, size_t sz, const char *fallback) {
    char buf[256];
    ssize_t n = readlink(linkPath, buf, sizeof(buf)-1);
    if (n <= 0) {
        snprintf(out, sz, "%s", fallback);
        return;
    }
    buf[n] = '\0';
    const char *slash = strrchr(buf, '/');
    snprintf(out, sz, "%s", slash ? slash + 1 : buf);
}
