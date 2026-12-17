/* Redstream source-compatibility header for applications written against DeepStream.
 * Provides element factory remapping, plus surface, transform, metadata and event aliases (NvBufSurface*,
 * NvBufSurfTransform*, NvDs*, NvOSD_*, gst_nvevent_*, and the NvDsInfer* types) over the Redstream API; see
 * docs/compat-matrix.md for what is covered. The custom bbox parser ABI (nvdsinfer_custom_impl.h:
 * NvDsInferParseCustomFunc, CHECK_CUSTOM_PARSE_FUNC_PROTOTYPE, the unprefixed FLOAT, ...) is not here but in
 * rds/rds_compat_infer.h (C++), which parsers include in its place. The analytics metas (NvDsAnalyticsFrameMeta,
 * NvDsAnalyticsObjInfo) are named here by struct tag; their C++ fields come with rds/rds-analytics-meta.h, the
 * replacement for nvds_analytics_meta.h (library redstream-analytics-1.0).
 *
 *   #ifdef USE_REDSTREAM
 *   #include <rds/rds_compat.h>
 *   #else
 *   #include "gstnvdsmeta.h"
 *   #endif
 *
 * Define RDS_COMPAT_NO_MACROS before including to keep the GStreamer functions unredirected
 * and call the rds_compat_* functions explicitly instead. The DeepStream aliases stay available.
 * SPDX-License-Identifier: LGPL-2.1-or-later */
#ifndef RDS_COMPAT_H
#define RDS_COMPAT_H

/* DeepStream's metadata, surface and OSD headers include <stdbool.h>, and DeepStream C apps use bool and true
 * without including it themselves. */
#include <stdbool.h>
#include <gst/gst.h>
#include <rds/rds-compat-remap.h>
#include <rds/rds.h>
#include <rds/rds-compat-aliases.h>

#ifndef RDS_COMPAT_NO_MACROS
/* Object-like macros with identical signatures, so taking the function's address keeps working. */
#define gst_element_factory_make rds_compat_element_factory_make
#define gst_parse_launch rds_compat_parse_launch
#endif

#endif /* RDS_COMPAT_H */
