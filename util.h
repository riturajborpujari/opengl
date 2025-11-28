#ifndef __UTIL_H__
#define __UTIL_H__

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"

char *util_read_file(const char *filepath);

#endif	// __UTIL_H__

#ifdef UTIL_IMPLEMENTATION

char *util_read_file(const char *filepath)
{
	FILE *file		= fopen(filepath, "rb");
	if (!file) {
		return NULL;
	}
	char buf[1025]	= {0};
	size_t n		= 0;
	size_t length   = 0;
	char *contents  = 0;

	while(1) {
		n = fread(buf, 1, 1024, file);
		if (n == 0) {
			break;
		}
		buf[n] = 0;

		contents = realloc(contents, length + n);
		strcpy(contents + length, buf);
		length += n;
	}
	contents[length] = 0;

	return contents;
}

#endif //	UTIL_IMPLEMENTATION
