#ifndef XGGI_VERSION_CURRENT

#define XGGI_VERSION_MAJOR	1
#define XGGI_VERSION_MINOR	7
#define XGGI_VERSION_PATCH	0
#define XGGI_VERSION_SNAP	0

/* This has five arguments for compatibilty reasons */
#define XGGI_VERSION_NUMERIC(major,minor,patch,snap,dummy) \
	(((major) * 10000000) + ((minor) * 100000) + ((patch) * 1000) + snap)

#define XGGI_GET_MAJOR_VERSION(vers)	((vers) / 10000000)
#define XGGI_GET_MINOR_VERSION(vers)	(((vers) % 10000000) / 100000)
#define XGGI_GET_PATCH_VERSION(vers)	(((vers) % 100000) / 1000)
#define XGGI_GET_SNAP_VERSION(vers)	((vers) % 1000)

/* Define these for compatibility.  They'll be removed at some point. */
#define XGGI_VERSION_SUBMINOR	XGGI_VERSION_PATCH
#define XGGI_VERSION_BETA	0
#define XGGI_VERSION_ALPHA	XGGI_VERSION_SNAP

#define XGGI_VERSION_CURRENT					\
   XGGI_VERSION_NUMERIC(XGGI_VERSION_MAJOR,			\
			XGGI_VERSION_MINOR,			\
			XGGI_VERSION_PATCH,			\
			XGGI_VERSION_SNAP,			\
			0)

#endif
