
/*
 * A simple program to make it possible to print the XGGI version and
 * date info as defined in xggiVersion.h and xggiDate.h very early in the
 * build process.
 */

#include <stdio.h>
#include "xggiVersion.h"
#include "xggiDate.h"

int main(void)
{
#ifdef XGGI_VERSION_MAJOR
	printf(" version %d.%d.%d", XGGI_VERSION_MAJOR, XGGI_VERSION_MINOR,
		XGGI_VERSION_PATCH);
	if (XGGI_VERSION_SNAP != 0) {
		printf(".%d", XGGI_VERSION_SNAP);
	}
#ifdef XGGI_DATE
	printf(" (%s)", XGGI_DATE);
#endif
#endif
	return 0;
}

