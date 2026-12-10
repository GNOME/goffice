#ifndef GO_RYU_H__
#define GO_RYU_H__

#include <goffice/goffice-features.h>
#include <glib.h>

G_BEGIN_DECLS

/* ------------------------------------------------------------------------- */

int go_ryu_d2s_buffered_n (double d, gboolean ties_away, char *dst);
#ifdef GOFFICE_WITH_LONG_DOUBLE
int go_ryu_ld2s_buffered_n (long double d, gboolean ties_away, char *dst);
#endif

/* ------------------------------------------------------------------------- */

G_END_DECLS

#endif
