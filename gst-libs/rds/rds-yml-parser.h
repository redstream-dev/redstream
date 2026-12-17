/* Redstream: sets element properties from groups of an app's YAML config (counterpart of DeepStream's
 * nvds_yml_parser.h; names from NVIDIA's public API reference, behaviour observed on DeepStream 8.0). In the separate
 * library libgstrds-yml-parser-1.0 (pkg-config redstream-yml-parser-1.0).
 * SPDX-License-Identifier: LGPL-2.1-or-later */
#ifndef RDS_YML_PARSER_H
#define RDS_YML_PARSER_H

#include <gst/gst.h>
#include <rds/rds-prelude.h>

G_BEGIN_DECLS

typedef enum
{
  RDS_YAML_PARSER_SUCCESS,      /* the group's properties were set, or the file has no such group */
  RDS_YAML_PARSER_DISABLED,     /* the group has "enable: 0"; nothing was set */
  RDS_YAML_PARSER_ERROR         /* unreadable file, wrong element, or a value the property doesn't take */
} RdsYamlParserStatus;

typedef enum
{
  RDS_GIE_PLUGIN_INFER = 0,     /* rdsinfer (nvinfer) */
  RDS_GIE_PLUGIN_INFER_SERVER   /* nvinferserver: no Redstream counterpart */
} RdsGieType;

typedef struct
{
  guint codec_type;             /* 1 H.264, 2 H.265 */
  gboolean enable;
} RdsYamlCodecStatus;

/* Every rds_parse_<element> function reads @group of the YAML file @cfg_file_path (a mapping of property names to
 * values) and sets those properties on @element, which must be made by the matching factory (else ERROR):
 *
 * - each key that names a writable property of the element is set, in file order; a value it can't take is an
 *   ERROR (properties set before it stay set). Other keys are skipped with a warning on stderr.
 * - "enable: 0" (or false) in the group: DISABLED, nothing is set. Not for rds_parse_streammux, whose "enable" is an
 *   unknown key as on DeepStream 8.0.
 * - no such group: SUCCESS, nothing set. An unreadable or malformed file: ERROR.
 */
RDS_API RdsYamlParserStatus rds_parse_file_source (GstElement * element, gchar * cfg_file_path, const char *group);       /* filesrc */
RDS_API RdsYamlParserStatus rds_parse_uridecodebin (GstElement * element, gchar * cfg_file_path, const char *group);      /* uridecodebin */
RDS_API RdsYamlParserStatus rds_parse_rtsp_source (GstElement * element, gchar * cfg_file_path, const char *group);       /* rtspsrc */
RDS_API RdsYamlParserStatus rds_parse_v4l2src (GstElement * element, gchar * cfg_file_path, const char *group);   /* v4l2src */
RDS_API RdsYamlParserStatus rds_parse_multifilesrc (GstElement * element, gchar * cfg_file_path, const char *group);      /* multifilesrc */
RDS_API RdsYamlParserStatus rds_parse_alsasrc (GstElement * element, gchar * cfg_file_path, const char *group);   /* alsasrc */
RDS_API RdsYamlParserStatus rds_parse_streammux (GstElement * element, gchar * cfg_file_path, const char *group); /* rdsstreammux */
RDS_API RdsYamlParserStatus rds_parse_tracker (GstElement * element, gchar * cfg_file_path, const char *group);   /* rdstracker */
RDS_API RdsYamlParserStatus rds_parse_osd (GstElement * element, gchar * cfg_file_path, const char *group);       /* rdsosd */
RDS_API RdsYamlParserStatus rds_parse_tiler (GstElement * element, gchar * cfg_file_path, const char *group);     /* rdsmultistreamtiler */
RDS_API RdsYamlParserStatus rds_parse_egl_sink (GstElement * element, gchar * cfg_file_path, const char *group);  /* rdsvideosink */
RDS_API RdsYamlParserStatus rds_parse_3d_sink (GstElement * element, gchar * cfg_file_path, const char *group);   /* rdsvideosink */
RDS_API RdsYamlParserStatus rds_parse_file_sink (GstElement * element, gchar * cfg_file_path, const char *group); /* filesink */
RDS_API RdsYamlParserStatus rds_parse_fake_sink (GstElement * element, gchar * cfg_file_path, const char *group); /* fakesink */
RDS_API RdsYamlParserStatus rds_parse_h264enc (GstElement * element, gchar * cfg_file_path, const char *group);   /* rdsh264enc */
RDS_API RdsYamlParserStatus rds_parse_h265enc (GstElement * element, gchar * cfg_file_path, const char *group);   /* rdsh265enc */

/* rdsinfer. A relative config-file-path or model-engine-file is taken relative to the YAML file's directory, as on
 * DeepStream 8.0. The group must have config-file-path (else ERROR); its plugin-type key is skipped (see
 * rds_parse_gie_type). */
RDS_API RdsYamlParserStatus rds_parse_gie (GstElement * element, gchar * cfg_file_path, const char *group);

/* Appends the URIs of the group's "list" key (separated by ';', or a YAML sequence; empty items dropped) to
 * *src_list as g_strdup'ed strings (free with g_list_free_full (list, g_free)). No group or no "list": SUCCESS, the
 * list untouched. Other keys are skipped with a warning. */
RDS_API RdsYamlParserStatus rds_parse_source_list (GList ** src_list, gchar * cfg_file_path, const char *group);

/* The group's plugin-type: 0 RDS_GIE_PLUGIN_INFER, 1 RDS_GIE_PLUGIN_INFER_SERVER, into *gie_type. No group or no
 * plugin-type: SUCCESS, *gie_type untouched. Another value: ERROR, *gie_type untouched. */
RDS_API RdsYamlParserStatus rds_parse_gie_type (RdsGieType * gie_type, gchar * cfg_file_path, const char *group);

/* The group's codec (codec_type) and enable keys into *codec_status, 0 for a missing key (a missing group too).
 * DISABLED when enable is 0, with codec_type still filled. Other keys are ignored. */
RDS_API RdsYamlParserStatus rds_parse_codec_status (gchar * cfg_file_path, const char *group,
    RdsYamlCodecStatus * codec_status);

G_END_DECLS

#endif /* RDS_YML_PARSER_H */
