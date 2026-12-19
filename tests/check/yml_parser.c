/* Redstream: rds_parse_* (rds-yml-parser.h), the app-level YAML config helpers, on YAML files written by the test.
 * SPDX-License-Identifier: LGPL-2.1-or-later */
#include <glib/gstdio.h>
#include <gst/gst.h>
#include <rds/rds-yml-parser.h>
/* the nvds_yml_parser.h names, checked in test_compat_aliases */
#include <rds/rds_compat.h>

static gchar *tmp_dir;

/* Writes @text to a new file in the test's directory and returns its path. */
static gchar *
write_yaml (const gchar * name, const gchar * text)
{
  gchar *path = g_build_filename (tmp_dir, name, NULL);

  g_assert_true (g_file_set_contents (path, text, -1, NULL));
  return path;
}

static GstElement *
make (const gchar * factory)
{
  GstElement *e = gst_element_factory_make (factory, NULL);

  g_assert_nonnull (e);
  return gst_object_ref_sink (e);
}

static guint
get_uint (GstElement * e, const gchar * prop)
{
  guint v;

  g_object_get (e, prop, &v, NULL);
  return v;
}

static gboolean
get_bool (GstElement * e, const gchar * prop)
{
  gboolean v;

  g_object_get (e, prop, &v, NULL);
  return v;
}

static void
test_streammux (void)
{
  gchar *f = write_yaml ("mux.yml",
      "streammux:\n  batch-size: 4\n  width: 1920\n  height: 1080\n  batched-push-timeout: 40000\n"
      "  live-source: 1\n  no-such-property: 3\n"
      "mux-enable:\n  enable: 0\n  batch-size: 3\n"
      "mux-bad:\n  width: 640\n  batch-size: abc\n");
  GstElement *mux = make ("rdsstreammux");

  /* An unknown key is skipped; the rest are set. */
  g_assert_cmpint (rds_parse_streammux (mux, f, "streammux"), ==, RDS_YAML_PARSER_SUCCESS);
  g_assert_cmpuint (get_uint (mux, "batch-size"), ==, 4);
  g_assert_cmpuint (get_uint (mux, "width"), ==, 1920);
  g_assert_cmpuint (get_uint (mux, "height"), ==, 1080);
  g_assert_true (get_bool (mux, "live-source"));

  /* The mux has no enable key (DeepStream 8.0): it's skipped and the group still applies. */
  g_assert_cmpint (rds_parse_streammux (mux, f, "mux-enable"), ==, RDS_YAML_PARSER_SUCCESS);
  g_assert_cmpuint (get_uint (mux, "batch-size"), ==, 3);

  /* A value the property can't take: ERROR, keys before it stay set. */
  g_assert_cmpint (rds_parse_streammux (mux, f, "mux-bad"), ==, RDS_YAML_PARSER_ERROR);
  g_assert_cmpuint (get_uint (mux, "width"), ==, 640);
  g_assert_cmpuint (get_uint (mux, "batch-size"), ==, 3);

  /* No such group: nothing set. */
  g_assert_cmpint (rds_parse_streammux (mux, f, "no-such-group"), ==, RDS_YAML_PARSER_SUCCESS);
  g_assert_cmpuint (get_uint (mux, "width"), ==, 640);

  gst_object_unref (mux);
  g_free (f);
}

static void
test_wrong_element (void)
{
  gchar *f = write_yaml ("wrong.yml", "streammux:\n  batch-size: 4\nsink:\n  async: 0\n");
  GstElement *sink = make ("fakesink");
  GstElement *mux = make ("rdsstreammux");

  g_assert_cmpint (rds_parse_streammux (sink, f, "streammux"), ==, RDS_YAML_PARSER_ERROR);
  g_assert_cmpint (rds_parse_file_sink (sink, f, "sink"), ==, RDS_YAML_PARSER_ERROR);
  g_assert_true (get_bool (sink, "async"));
  g_assert_cmpint (rds_parse_fake_sink (mux, f, "sink"), ==, RDS_YAML_PARSER_ERROR);
  /* The display sink functions take rdsvideosink, what nveglglessink and nv3dsink map to. */
  g_assert_cmpint (rds_parse_egl_sink (sink, f, "sink"), ==, RDS_YAML_PARSER_ERROR);

  gst_object_unref (sink);
  gst_object_unref (mux);
  g_free (f);
}

static void
test_enable (void)
{
  gchar *f = write_yaml ("enable.yml",
      "off:\n  enable: 0\n  async: 0\n"
      "off-bool:\n  enable: false\n  async: 0\n"
      "on:\n  enable: 1\n  async: 0\n  qos: true\n"
      "bad:\n  enable: maybe\n  async: 0\n");
  GstElement *sink = make ("fakesink");
  GstElement *vsink = make ("rdsvideosink");

  g_assert_cmpint (rds_parse_fake_sink (sink, f, "off"), ==, RDS_YAML_PARSER_DISABLED);
  g_assert_true (get_bool (sink, "async"));
  g_assert_cmpint (rds_parse_fake_sink (sink, f, "off-bool"), ==, RDS_YAML_PARSER_DISABLED);
  g_assert_true (get_bool (sink, "async"));
  g_assert_cmpint (rds_parse_fake_sink (sink, f, "bad"), ==, RDS_YAML_PARSER_ERROR);
  g_assert_true (get_bool (sink, "async"));
  g_assert_cmpint (rds_parse_fake_sink (sink, f, "on"), ==, RDS_YAML_PARSER_SUCCESS);
  g_assert_false (get_bool (sink, "async"));
  g_assert_true (get_bool (sink, "qos"));

  g_assert_cmpint (rds_parse_egl_sink (vsink, f, "off"), ==, RDS_YAML_PARSER_DISABLED);
  g_assert_cmpint (rds_parse_3d_sink (vsink, f, "on"), ==, RDS_YAML_PARSER_SUCCESS);
  g_assert_false (get_bool (vsink, "async"));

  gst_object_unref (sink);
  gst_object_unref (vsink);
  g_free (f);
}

static void
test_values (void)
{
  gchar *f = write_yaml ("values.yml",
      "sink:\n  location: out.mp4\n  sync: no\n"
      "fake:\n  state-error: ready-to-paused\n");
  GstElement *sink = make ("filesink");
  GstElement *fake = make ("fakesink");
  gchar *loc;
  gint state_error;

  /* Strings stay as written (only rdsinfer's paths are resolved); booleans in any YAML spelling. */
  g_assert_cmpint (rds_parse_file_sink (sink, f, "sink"), ==, RDS_YAML_PARSER_SUCCESS);
  g_object_get (sink, "location", &loc, NULL);
  g_assert_cmpstr (loc, ==, "out.mp4");
  g_free (loc);
  g_assert_false (get_bool (sink, "sync"));

  /* Enums by nick (or name, or number). */
  g_assert_cmpint (rds_parse_fake_sink (fake, f, "fake"), ==, RDS_YAML_PARSER_SUCCESS);
  g_object_get (fake, "state-error", &state_error, NULL);
  g_assert_cmpint (state_error, ==, 2);

  gst_object_unref (sink);
  gst_object_unref (fake);
  g_free (f);
}

static void
test_bad_file (void)
{
  gchar *missing = g_build_filename (tmp_dir, "missing.yml", NULL);
  gchar *broken = write_yaml ("broken.yml", "sink: [\n");
  GstElement *sink = make ("fakesink");
  GList *list = NULL;
  RdsGieType type = RDS_GIE_PLUGIN_INFER_SERVER;
  RdsYamlCodecStatus codec = { 7, TRUE };

  /* DeepStream 8.0 aborts on these (an uncaught exception); ours is an ERROR. */
  g_assert_cmpint (rds_parse_fake_sink (sink, missing, "sink"), ==, RDS_YAML_PARSER_ERROR);
  g_assert_cmpint (rds_parse_fake_sink (sink, broken, "sink"), ==, RDS_YAML_PARSER_ERROR);
  g_assert_cmpint (rds_parse_source_list (&list, missing, "source-list"), ==, RDS_YAML_PARSER_ERROR);
  g_assert_null (list);
  g_assert_cmpint (rds_parse_gie_type (&type, missing, "primary-gie"), ==, RDS_YAML_PARSER_ERROR);
  g_assert_cmpint (type, ==, RDS_GIE_PLUGIN_INFER_SERVER);
  g_assert_cmpint (rds_parse_codec_status (missing, "encoder", &codec), ==, RDS_YAML_PARSER_ERROR);

  gst_object_unref (sink);
  g_free (missing);
  g_free (broken);
}

static void
check_list (GList * list, const gchar * const *expected)
{
  guint i = 0;

  for (GList * l = list; l; l = l->next, i++)
    g_assert_cmpstr (l->data, ==, expected[i]);
  g_assert_null (expected[i]);
}

static void
test_source_list (void)
{
  gchar *f = write_yaml ("sources.yml",
      "source-list:\n  list: file:///a.mp4;file:///b.mp4;\n  extra: 5\n"
      "source-seq:\n  list:\n    - rtsp://cam/1\n    - file:///c.mp4\n"
      "no-list:\n  foo: bar\n");
  GList *list = NULL;

  g_assert_cmpint (rds_parse_source_list (&list, f, "source-list"), ==, RDS_YAML_PARSER_SUCCESS);
  check_list (list, (const gchar *[]) { "file:///a.mp4", "file:///b.mp4", NULL });
  /* Appends to what the list holds. */
  g_assert_cmpint (rds_parse_source_list (&list, f, "source-seq"), ==, RDS_YAML_PARSER_SUCCESS);
  check_list (list, (const gchar *[]) { "file:///a.mp4", "file:///b.mp4", "rtsp://cam/1", "file:///c.mp4",
          NULL });
  g_list_free_full (list, g_free);

  list = NULL;
  g_assert_cmpint (rds_parse_source_list (&list, f, "no-list"), ==, RDS_YAML_PARSER_SUCCESS);
  g_assert_cmpint (rds_parse_source_list (&list, f, "no-such-group"), ==, RDS_YAML_PARSER_SUCCESS);
  g_assert_null (list);
  g_free (f);
}

static void
test_gie_type (void)
{
  gchar *f = write_yaml ("gietype.yml",
      "infer:\n  plugin-type: 0\n  config-file-path: a.txt\n"
      "server:\n  plugin-type: 1\n"
      "other:\n  plugin-type: 2\n"
      "word:\n  plugin-type: nvinfer\n"
      "none:\n  batch-size: 1\n");
  RdsGieType type = (RdsGieType) 7;

  g_assert_cmpint (rds_parse_gie_type (&type, f, "none"), ==, RDS_YAML_PARSER_SUCCESS);
  g_assert_cmpint (type, ==, 7);
  g_assert_cmpint (rds_parse_gie_type (&type, f, "no-such-group"), ==, RDS_YAML_PARSER_SUCCESS);
  g_assert_cmpint (type, ==, 7);
  g_assert_cmpint (rds_parse_gie_type (&type, f, "other"), ==, RDS_YAML_PARSER_ERROR);
  g_assert_cmpint (type, ==, 7);
  g_assert_cmpint (rds_parse_gie_type (&type, f, "word"), ==, RDS_YAML_PARSER_ERROR);
  g_assert_cmpint (type, ==, 7);
  g_assert_cmpint (rds_parse_gie_type (&type, f, "server"), ==, RDS_YAML_PARSER_SUCCESS);
  g_assert_cmpint (type, ==, RDS_GIE_PLUGIN_INFER_SERVER);
  g_assert_cmpint (rds_parse_gie_type (&type, f, "infer"), ==, RDS_YAML_PARSER_SUCCESS);
  g_assert_cmpint (type, ==, RDS_GIE_PLUGIN_INFER);
  g_free (f);
}

static void
test_codec_status (void)
{
  gchar *f = write_yaml ("codec.yml",
      "encoder:\n  codec: 1\n  enable: 1\n  bitrate: 2000000\n"
      "encoder-off:\n  codec: 2\n  enable: 0\n");
  RdsYamlCodecStatus cs = { 77, 77 };

  g_assert_cmpint (rds_parse_codec_status (f, "encoder", &cs), ==, RDS_YAML_PARSER_SUCCESS);
  g_assert_cmpuint (cs.codec_type, ==, 1);
  g_assert_true (cs.enable);
  g_assert_cmpint (rds_parse_codec_status (f, "encoder-off", &cs), ==, RDS_YAML_PARSER_DISABLED);
  g_assert_cmpuint (cs.codec_type, ==, 2);
  g_assert_false (cs.enable);
  g_assert_cmpint (rds_parse_codec_status (f, "no-such-group", &cs), ==, RDS_YAML_PARSER_SUCCESS);
  g_assert_cmpuint (cs.codec_type, ==, 0);
  g_assert_false (cs.enable);
  g_free (f);
}

static gchar *
get_string (GstElement * e, const gchar * prop)
{
  gchar *v;

  g_object_get (e, prop, &v, NULL);
  return v;
}

static void
test_gie (void)
{
  gchar *sub, *f, *s, *expect;
  GstElement *infer;
  GstElementFactory *factory = gst_element_factory_find ("rdsinfer");

  if (!factory) {
    g_test_skip ("rdsinfer is not built");
    return;
  }
  gst_object_unref (factory);
  sub = g_build_filename (tmp_dir, "cfg", NULL);
  g_assert_cmpint (g_mkdir (sub, 0755), ==, 0);
  f = g_build_filename (sub, "gie.yml", NULL);
  g_assert_true (g_file_set_contents (f,
          "primary-gie:\n  plugin-type: 0\n  config-file-path: models/pgie.txt\n  batch-size: 2\n"
          "  model-engine-file: ../m.engine\n"
          "absolute:\n  config-file-path: /abs/pgie.txt\n"
          "no-config:\n  batch-size: 2\n"
          "off:\n  enable: 0\n  config-file-path: x.txt\n", -1, NULL));
  infer = make ("rdsinfer");

  /* Relative paths are taken from the YAML file's directory; plugin-type is not a property and is skipped. */
  g_assert_cmpint (rds_parse_gie (infer, f, "primary-gie"), ==, RDS_YAML_PARSER_SUCCESS);
  s = get_string (infer, "config-file-path");
  expect = g_build_filename (sub, "models", "pgie.txt", NULL);
  g_assert_cmpstr (s, ==, expect);
  g_free (s);
  g_free (expect);
  s = get_string (infer, "model-engine-file");
  expect = g_build_filename (tmp_dir, "m.engine", NULL);
  g_assert_cmpstr (s, ==, expect);
  g_free (s);
  g_free (expect);
  g_assert_cmpuint (get_uint (infer, "batch-size"), ==, 2);

  g_assert_cmpint (rds_parse_gie (infer, f, "absolute"), ==, RDS_YAML_PARSER_SUCCESS);
  s = get_string (infer, "config-file-path");
  g_assert_cmpstr (s, ==, "/abs/pgie.txt");
  g_free (s);

  g_assert_cmpint (rds_parse_gie (infer, f, "no-config"), ==, RDS_YAML_PARSER_ERROR);
  g_assert_cmpint (rds_parse_gie (infer, f, "off"), ==, RDS_YAML_PARSER_DISABLED);

  gst_object_unref (infer);
  g_free (f);
  g_free (sub);
}

/* Every nvds_yml_parser.h alias in the compat header names the Redstream function, type or constant. */
static void
test_compat_aliases (void)
{
  const gpointer nv[] = {
    (gpointer) nvds_parse_file_source, (gpointer) nvds_parse_uridecodebin, (gpointer) nvds_parse_rtsp_source,
    (gpointer) nvds_parse_v4l2src, (gpointer) nvds_parse_multifilesrc, (gpointer) nvds_parse_alsasrc,
    (gpointer) nvds_parse_streammux, (gpointer) nvds_parse_tracker, (gpointer) nvds_parse_osd,
    (gpointer) nvds_parse_tiler, (gpointer) nvds_parse_gie, (gpointer) nvds_parse_egl_sink,
    (gpointer) nvds_parse_3d_sink, (gpointer) nvds_parse_file_sink, (gpointer) nvds_parse_fake_sink,
    (gpointer) nvds_parse_nvv4l2h264enc, (gpointer) nvds_parse_nvv4l2h265enc, (gpointer) nvds_parse_source_list,
    (gpointer) nvds_parse_gie_type, (gpointer) nvds_parse_codec_status,
  };
  const gpointer rds[] = {
    (gpointer) rds_parse_file_source, (gpointer) rds_parse_uridecodebin, (gpointer) rds_parse_rtsp_source,
    (gpointer) rds_parse_v4l2src, (gpointer) rds_parse_multifilesrc, (gpointer) rds_parse_alsasrc,
    (gpointer) rds_parse_streammux, (gpointer) rds_parse_tracker, (gpointer) rds_parse_osd,
    (gpointer) rds_parse_tiler, (gpointer) rds_parse_gie, (gpointer) rds_parse_egl_sink,
    (gpointer) rds_parse_3d_sink, (gpointer) rds_parse_file_sink, (gpointer) rds_parse_fake_sink,
    (gpointer) rds_parse_h264enc, (gpointer) rds_parse_h265enc, (gpointer) rds_parse_source_list,
    (gpointer) rds_parse_gie_type, (gpointer) rds_parse_codec_status,
  };
  NvDsYamlParserStatus st[] = { NVDS_YAML_PARSER_SUCCESS, NVDS_YAML_PARSER_DISABLED, NVDS_YAML_PARSER_ERROR };
  NvDsGieType gt[] = { NVDS_GIE_PLUGIN_INFER, NVDS_GIE_PLUGIN_INFER_SERVER };
  NvDsYamlCodecStatus cs = { 1, TRUE };
  RdsYamlCodecStatus *rcs = &cs;

  G_STATIC_ASSERT (G_N_ELEMENTS (nv) == G_N_ELEMENTS (rds));
  for (guint i = 0; i < G_N_ELEMENTS (nv); i++)
    g_assert_true (nv[i] == rds[i]);
  g_assert_cmpint (st[0], ==, RDS_YAML_PARSER_SUCCESS);
  g_assert_cmpint (st[1], ==, RDS_YAML_PARSER_DISABLED);
  g_assert_cmpint (st[2], ==, RDS_YAML_PARSER_ERROR);
  g_assert_cmpint (gt[0], ==, RDS_GIE_PLUGIN_INFER);
  g_assert_cmpint (gt[1], ==, RDS_GIE_PLUGIN_INFER_SERVER);
  g_assert_cmpuint (rcs->codec_type, ==, 1);
}

/* Removes the files the tests wrote (one directory level, plus cfg/). */
static void
remove_tree (const gchar * dir)
{
  GDir *d = g_dir_open (dir, 0, NULL);
  const gchar *name;

  while (d && (name = g_dir_read_name (d))) {
    gchar *p = g_build_filename (dir, name, NULL);

    if (g_file_test (p, G_FILE_TEST_IS_DIR))
      remove_tree (p);
    else
      g_remove (p);
    g_free (p);
  }
  if (d)
    g_dir_close (d);
  g_rmdir (dir);
}

int
main (int argc, char **argv)
{
  int ret;

  gst_init (&argc, &argv);
  g_test_init (&argc, &argv, NULL);
  tmp_dir = g_dir_make_tmp ("rds-yml-XXXXXX", NULL);
  g_assert_nonnull (tmp_dir);

  g_test_add_func ("/yml-parser/streammux", test_streammux);
  g_test_add_func ("/yml-parser/wrong-element", test_wrong_element);
  g_test_add_func ("/yml-parser/enable", test_enable);
  g_test_add_func ("/yml-parser/values", test_values);
  g_test_add_func ("/yml-parser/bad-file", test_bad_file);
  g_test_add_func ("/yml-parser/source-list", test_source_list);
  g_test_add_func ("/yml-parser/gie-type", test_gie_type);
  g_test_add_func ("/yml-parser/codec-status", test_codec_status);
  g_test_add_func ("/yml-parser/gie", test_gie);
  g_test_add_func ("/yml-parser/compat-aliases", test_compat_aliases);
  ret = g_test_run ();

  remove_tree (tmp_dir);
  g_free (tmp_dir);
  gst_deinit ();
  return ret;
}
