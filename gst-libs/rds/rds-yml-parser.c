/* Redstream: element properties from an app's YAML config (see rds-yml-parser.h).
 * SPDX-License-Identifier: LGPL-2.1-or-later */
#include "rds-yml-parser.h"
#include "rds-keyfile-yaml.h"

#include <string.h>

/* What one rds_parse_<element> function accepts and does. */
typedef struct
{
  const gchar *func;
  const gchar *factory;         /* the element must be made by this factory */
  gboolean has_enable;          /* "enable: 0" disables the group (all but the mux, DeepStream 8.0 behaviour) */
  gboolean gie;                 /* rdsinfer: relative paths, config-file-path required, plugin-type skipped */
} ElementSpec;

/* Reads @path; NULL (with a message) if it can't be read or parsed. */
static GKeyFile *
load (const gchar * func, const gchar * path)
{
  GError *err = NULL;
  GKeyFile *kf;

  if (!path) {
    g_printerr ("%s: no config file\n", func);
    return NULL;
  }
  kf = rds_keyfile_from_yaml (path, &err);
  if (!kf) {
    g_printerr ("%s: %s\n", func, err->message);
    g_error_free (err);
  }
  return kf;
}

/* A YAML boolean or integer: 0/false/no/off is FALSE, another integer or true/yes/on is TRUE. */
static gboolean
parse_flag (const gchar * s, gboolean * out)
{
  static const gchar *const no[] = { "false", "False", "FALSE", "no", "No", "NO", "off", "Off", "OFF", NULL };
  static const gchar *const yes[] = { "true", "True", "TRUE", "yes", "Yes", "YES", "on", "On", "ON", NULL };
  gint64 v;

  if (g_strv_contains (no, s) || g_strv_contains (yes, s)) {
    *out = g_strv_contains (yes, s);
    return TRUE;
  }
  if (!g_ascii_string_to_signed (s, 10, G_MININT64, G_MAXINT64, &v, NULL))
    return FALSE;
  *out = v != 0;
  return TRUE;
}

/* Checks the group's enable key: TRUE if the group applies, *status set otherwise. */
static gboolean
group_enabled (GKeyFile * kf, const ElementSpec * spec, const gchar * group, RdsYamlParserStatus * status)
{
  gchar *s = g_key_file_get_string (kf, group, "enable", NULL);
  gboolean on = TRUE;

  if (s && !parse_flag (s, &on)) {
    g_printerr ("%s: group \"%s\": enable: \"%s\" is not a boolean\n", spec->func, group, s);
    *status = RDS_YAML_PARSER_ERROR;
    on = FALSE;
  } else if (!on) {
    g_printerr ("%s: group \"%s\" is not enabled (enable: 0); its properties are not set\n", spec->func, group);
    *status = RDS_YAML_PARSER_DISABLED;
  }
  g_free (s);
  return on;
}

/* A relative path of rdsinfer's, taken from the directory of the YAML file (DeepStream 8.0 behaviour). */
static gchar *
resolve_path (const gchar * cfg_file_path, const gchar * value)
{
  gchar *abs_cfg, *dir, *out;

  if (value[0] == '\0' || g_path_is_absolute (value))
    return g_strdup (value);
  abs_cfg = g_canonicalize_filename (cfg_file_path, NULL);
  dir = g_path_get_dirname (abs_cfg);
  out = g_canonicalize_filename (value, dir);
  g_free (dir);
  g_free (abs_cfg);
  return out;
}

/* Sets one property from its YAML string; FALSE (with a message) if the property can't take it. */
static gboolean
set_property (const ElementSpec * spec, GstElement * element, GParamSpec * pspec, const gchar * group,
    const gchar * value)
{
  GValue v = G_VALUE_INIT;
  gboolean ok;

  g_value_init (&v, pspec->value_type);
  if (pspec->value_type == G_TYPE_STRING) {
    g_value_set_string (&v, value);
    ok = TRUE;
  } else if (pspec->value_type == G_TYPE_BOOLEAN) {
    gboolean b = FALSE;

    ok = parse_flag (value, &b);
    g_value_set_boolean (&v, b);
  } else {
    ok = value[0] != '\0' && gst_value_deserialize_with_pspec (&v, value, pspec);
  }
  if (ok && g_param_value_validate (pspec, &v)) /* out of range: validate clamped it */
    ok = FALSE;
  if (ok)
    g_object_set_property (G_OBJECT (element), pspec->name, &v);
  else
    g_printerr ("%s: group \"%s\": %s: \"%s\" is not a valid %s\n", spec->func, group, pspec->name, value,
        g_type_name (pspec->value_type));
  g_value_unset (&v);
  return ok;
}

static RdsYamlParserStatus
parse_element (const ElementSpec * spec, GstElement * element, const gchar * cfg_file_path, const gchar * group)
{
  GstElementFactory *factory;
  RdsYamlParserStatus status = RDS_YAML_PARSER_SUCCESS;
  GKeyFile *kf;
  gchar **keys;

  g_return_val_if_fail (GST_IS_ELEMENT (element), RDS_YAML_PARSER_ERROR);
  g_return_val_if_fail (group != NULL, RDS_YAML_PARSER_ERROR);

  factory = gst_element_get_factory (element);
  if (!factory || strcmp (gst_plugin_feature_get_name (GST_PLUGIN_FEATURE (factory)), spec->factory) != 0) {
    g_printerr ("%s: element %s is not a %s\n", spec->func, GST_ELEMENT_NAME (element), spec->factory);
    return RDS_YAML_PARSER_ERROR;
  }
  if (!(kf = load (spec->func, cfg_file_path)))
    return RDS_YAML_PARSER_ERROR;
  if (!g_key_file_has_group (kf, group))
    goto done;
  if (spec->has_enable && !group_enabled (kf, spec, group, &status))
    goto done;
  if (spec->gie && !g_key_file_has_key (kf, group, "config-file-path", NULL)) {
    g_printerr ("%s: group \"%s\" has no config-file-path\n", spec->func, group);
    status = RDS_YAML_PARSER_ERROR;
    goto done;
  }

  keys = g_key_file_get_keys (kf, group, NULL, NULL);
  for (gchar ** k = keys; *k && status == RDS_YAML_PARSER_SUCCESS; k++) {
    GParamSpec *pspec;
    gchar *value;

    if ((spec->has_enable && strcmp (*k, "enable") == 0) || (spec->gie && strcmp (*k, "plugin-type") == 0))
      continue;
    pspec = g_object_class_find_property (G_OBJECT_GET_CLASS (element), *k);
    if (!pspec || !(pspec->flags & G_PARAM_WRITABLE) || (pspec->flags & G_PARAM_CONSTRUCT_ONLY)) {
      g_printerr ("%s: group \"%s\": %s has no property %s; skipped\n", spec->func, group, spec->factory, *k);
      continue;
    }
    value = g_key_file_get_string (kf, group, *k, NULL);
    if (spec->gie && (strcmp (*k, "config-file-path") == 0 || strcmp (*k, "model-engine-file") == 0)) {
      gchar *abs = resolve_path (cfg_file_path, value);

      g_free (value);
      value = abs;
    }
    if (!set_property (spec, element, pspec, group, value))
      status = RDS_YAML_PARSER_ERROR;
    g_free (value);
  }
  g_strfreev (keys);

done:
  g_key_file_free (kf);
  return status;
}

#define PARSE_FUNC(name, factory_name, enable, is_gie) \
  RdsYamlParserStatus \
  rds_parse_##name (GstElement * element, gchar * cfg_file_path, const char *group) \
  { \
    static const ElementSpec spec = { "rds_parse_" #name, factory_name, enable, is_gie }; \
    return parse_element (&spec, element, cfg_file_path, group); \
  }

PARSE_FUNC (file_source, "filesrc", TRUE, FALSE)
PARSE_FUNC (uridecodebin, "uridecodebin", TRUE, FALSE)
PARSE_FUNC (rtsp_source, "rtspsrc", TRUE, FALSE)
PARSE_FUNC (v4l2src, "v4l2src", TRUE, FALSE)
PARSE_FUNC (multifilesrc, "multifilesrc", TRUE, FALSE)
PARSE_FUNC (alsasrc, "alsasrc", TRUE, FALSE)
PARSE_FUNC (streammux, "rdsstreammux", FALSE, FALSE)
PARSE_FUNC (tracker, "rdstracker", TRUE, FALSE)
PARSE_FUNC (osd, "rdsosd", TRUE, FALSE)
PARSE_FUNC (tiler, "rdsmultistreamtiler", TRUE, FALSE)
PARSE_FUNC (egl_sink, "rdsvideosink", TRUE, FALSE)
PARSE_FUNC (3d_sink, "rdsvideosink", TRUE, FALSE)
PARSE_FUNC (file_sink, "filesink", TRUE, FALSE)
PARSE_FUNC (fake_sink, "fakesink", TRUE, FALSE)
PARSE_FUNC (h264enc, "rdsh264enc", TRUE, FALSE)
PARSE_FUNC (h265enc, "rdsh265enc", TRUE, FALSE)
PARSE_FUNC (gie, "rdsinfer", TRUE, TRUE)

RdsYamlParserStatus
rds_parse_source_list (GList ** src_list, gchar * cfg_file_path, const char *group)
{
  GKeyFile *kf;
  gchar **keys;

  g_return_val_if_fail (src_list != NULL && group != NULL, RDS_YAML_PARSER_ERROR);

  if (!(kf = load ("rds_parse_source_list", cfg_file_path)))
    return RDS_YAML_PARSER_ERROR;
  keys = g_key_file_get_keys (kf, group, NULL, NULL);
  for (gchar ** k = keys; k && *k; k++) {
    gchar *value, **uris;

    if (strcmp (*k, "list") != 0) {
      g_printerr ("rds_parse_source_list: group \"%s\": unknown key %s; skipped\n", group, *k);
      continue;
    }
    value = g_key_file_get_string (kf, group, *k, NULL);
    uris = g_strsplit (value, ";", -1);
    for (gchar ** u = uris; *u; u++)
      if (**u)
        *src_list = g_list_append (*src_list, g_strdup (*u));
    g_strfreev (uris);
    g_free (value);
  }
  g_strfreev (keys);
  g_key_file_free (kf);
  return RDS_YAML_PARSER_SUCCESS;
}

/* The group's @key as an unsigned integer into *out; FALSE (with a message) if it isn't one. A missing key or group
 * leaves *out and returns TRUE. */
static gboolean
get_uint_key (GKeyFile * kf, const gchar * func, const gchar * group, const gchar * key, guint64 * out)
{
  gchar *s = g_key_file_get_string (kf, group, key, NULL);
  gboolean ok = TRUE;

  if (s && !g_ascii_string_to_unsigned (s, 10, 0, G_MAXUINT, out, NULL)) {
    g_printerr ("%s: group \"%s\": %s: \"%s\" is not an unsigned integer\n", func, group, key, s);
    ok = FALSE;
  }
  g_free (s);
  return ok;
}

RdsYamlParserStatus
rds_parse_gie_type (RdsGieType * gie_type, gchar * cfg_file_path, const char *group)
{
  static const gchar func[] = "rds_parse_gie_type";
  RdsYamlParserStatus status = RDS_YAML_PARSER_SUCCESS;
  guint64 v = G_MAXUINT64;
  GKeyFile *kf;

  g_return_val_if_fail (gie_type != NULL && group != NULL, RDS_YAML_PARSER_ERROR);

  if (!(kf = load (func, cfg_file_path)))
    return RDS_YAML_PARSER_ERROR;
  if (!get_uint_key (kf, func, group, "plugin-type", &v)) {
    status = RDS_YAML_PARSER_ERROR;
  } else if (v == RDS_GIE_PLUGIN_INFER || v == RDS_GIE_PLUGIN_INFER_SERVER) {
    *gie_type = (RdsGieType) v;
  } else if (v != G_MAXUINT64) {
    g_printerr ("%s: group \"%s\": plugin-type %" G_GUINT64_FORMAT " is neither 0 (nvinfer) nor 1 (nvinferserver)\n",
        func, group, v);
    status = RDS_YAML_PARSER_ERROR;
  }
  g_key_file_free (kf);
  return status;
}

RdsYamlParserStatus
rds_parse_codec_status (gchar * cfg_file_path, const char *group, RdsYamlCodecStatus * codec_status)
{
  static const gchar func[] = "rds_parse_codec_status";
  RdsYamlParserStatus status = RDS_YAML_PARSER_SUCCESS;
  guint64 codec = 0;
  gboolean enable = FALSE;
  gchar *s;
  GKeyFile *kf;

  g_return_val_if_fail (codec_status != NULL && group != NULL, RDS_YAML_PARSER_ERROR);

  if (!(kf = load (func, cfg_file_path)))
    return RDS_YAML_PARSER_ERROR;
  if (!get_uint_key (kf, func, group, "codec", &codec))
    status = RDS_YAML_PARSER_ERROR;
  s = g_key_file_get_string (kf, group, "enable", NULL);
  if (s && !parse_flag (s, &enable)) {
    g_printerr ("%s: group \"%s\": enable: \"%s\" is not a boolean\n", func, group, s);
    status = RDS_YAML_PARSER_ERROR;
  }
  codec_status->codec_type = codec;
  codec_status->enable = enable;
  if (status == RDS_YAML_PARSER_SUCCESS && s && !enable)
    status = RDS_YAML_PARSER_DISABLED;
  g_free (s);
  g_key_file_free (kf);
  return status;
}
